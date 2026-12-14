#include "extron_crosspoint.h"
#include "extron_crosspoint_select.h"

#include <cstdio>
#include <cstdlib>

#include "esphome/core/log.h"

namespace esphome {
namespace extron_crosspoint {

static const char *const TAG = "extron_crosspoint";

void ExtronCrossPoint::setup() {
  ESP_LOGI(TAG, "CrossPoint 300 model=%s inputs=%u outputs=%u audio=%s",
           model_.c_str(), input_count_, output_count_, has_audio_ ? "yes" : "no");
  request_full_status();
  last_sync_ms_ = millis();
}

void ExtronCrossPoint::dump_config() {
  ESP_LOGCONFIG(TAG, "Extron CrossPoint 300:");
  ESP_LOGCONFIG(TAG, "  Model: %s", model_.c_str());
  ESP_LOGCONFIG(TAG, "  Inputs: %u", input_count_);
  ESP_LOGCONFIG(TAG, "  Outputs: %u", output_count_);
  ESP_LOGCONFIG(TAG, "  Audio: %s", has_audio_ ? "yes" : "no");
  ESP_LOGCONFIG(TAG, "  Query timeout: %u ms", response_timeout_ms_);
}

void ExtronCrossPoint::loop() {
  while (available()) {
    uint8_t c;
    if (!read_byte(&c))
      break;
    if (c == '\r' || c == '\n') {
      if (!rx_buffer_.empty()) {
        process_line_(rx_buffer_);
        rx_buffer_.clear();
      }
    } else if (rx_buffer_.size() < 160) {
      rx_buffer_ += static_cast<char>(c);
    } else {
      ESP_LOGW(TAG, "RX line exceeded 160 bytes; discarded");
      rx_buffer_.clear();
    }
  }

  if (query_in_flight_ &&
      static_cast<uint32_t>(millis() - query_sent_ms_) >= response_timeout_ms_) {
    ESP_LOGW(TAG, "Query timeout for output %u (%s)",
             current_query_.output,
             current_query_.signal == SignalType::VIDEO ? "video" : "audio");
    finish_query_();
  }

  service_query_queue_();

  if (static_cast<uint32_t>(millis() - last_sync_ms_) >= update_interval_ms_) {
    request_full_status();
    last_sync_ms_ = millis();
  }
}

void ExtronCrossPoint::send_command_(const std::string &command) {
  write_str(command.c_str());
  flush();
  ESP_LOGD(TAG, "TX: %s", command.c_str());
}

void ExtronCrossPoint::register_select(ExtronCrossPointSelect *entity,
                                       uint8_t output, SignalType signal) {
  if (output == 0 || output > output_count_)
    return;
  if (signal == SignalType::AUDIO && !has_audio_)
    return;
  auto &entities = signal == SignalType::VIDEO
                      ? video_entities_[output] : audio_entities_[output];
  entities.push_back(entity);
}

void ExtronCrossPoint::route(uint8_t input, uint8_t output, SignalType signal) {
  if (output == 0 || output > output_count_ || input > input_count_) {
    ESP_LOGW(TAG, "Invalid route: input=%u output=%u", input, output);
    return;
  }
  if (signal == SignalType::AUDIO && !has_audio_) {
    ESP_LOGW(TAG, "Audio route requested on HV-only model");
    return;
  }
  char command[20];
  snprintf(command, sizeof(command), "%u*%u%c\r",
           input, output, signal == SignalType::VIDEO ? '%' : '$');
  send_command_(command);
}

void ExtronCrossPoint::route_all(uint8_t input, uint8_t output) {
  if (output == 0 || output > output_count_ || input > input_count_)
    return;
  char command[20];
  snprintf(command, sizeof(command), "%u*%u!\r", input, output);
  send_command_(command);
}

void ExtronCrossPoint::enqueue_query_(uint8_t output, SignalType signal) {
  query_queue_.push_back(Query{output, signal});
}

void ExtronCrossPoint::request_full_status() {
  query_queue_.clear();
  for (uint8_t output = 1; output <= output_count_; output++) {
    enqueue_query_(output, SignalType::VIDEO);
    if (has_audio_)
      enqueue_query_(output, SignalType::AUDIO);
  }
  service_query_queue_();
}

void ExtronCrossPoint::service_query_queue_() {
  if (query_in_flight_ || query_queue_.empty())
    return;
  send_next_query_();
}

void ExtronCrossPoint::send_next_query_() {
  if (query_queue_.empty())
    return;
  current_query_ = query_queue_.front();
  query_queue_.pop_front();

  char command[8];
  snprintf(command, sizeof(command), "%u%c\r", current_query_.output,
           current_query_.signal == SignalType::VIDEO ? '%' : '$');
  query_in_flight_ = true;
  query_sent_ms_ = millis();
  send_command_(command);
}

void ExtronCrossPoint::finish_query_() {
  query_in_flight_ = false;
  service_query_queue_();
}

uint8_t ExtronCrossPoint::get_route(uint8_t output, SignalType signal) const {
  if (output == 0 || output > output_count_)
    return 0;
  return signal == SignalType::VIDEO ? video_routes_[output] : audio_routes_[output];
}

void ExtronCrossPoint::publish_route_(uint8_t output, uint8_t input,
                                      SignalType signal) {
  if (output == 0 || output > output_count_ || input > input_count_)
    return;

  uint8_t &stored = signal == SignalType::VIDEO
                        ? video_routes_[output] : audio_routes_[output];
  stored = input;

  auto &entities = signal == SignalType::VIDEO
                       ? video_entities_[output] : audio_entities_[output];
  for (auto *entity : entities) {
    if (entity != nullptr)
      entity->publish_input(input);
  }

  ESP_LOGI(TAG, "%s output %u <- input %u",
           signal == SignalType::VIDEO ? "Video" : "Audio", output, input);
}

void ExtronCrossPoint::parse_tie_feedback_(const std::string &line) {
  // Documented feedback examples: Out03•In01•All, Out04•In10•RGB,
  // Out05•In07•Vid, Out14•In12•Aud. The separator is a space.
  if (line.rfind("Out", 0) != 0)
    return;

  unsigned output = 0;
  if (sscanf(line.c_str(), "Out%u", &output) != 1)
    return;

  const auto in_pos = line.find("In");
  if (in_pos == std::string::npos)
    return;
  unsigned input = static_cast<unsigned>(atoi(line.c_str() + in_pos + 2));
  if (output == 0 || output > output_count_ || input > input_count_)
    return;

  if (line.find("All") != std::string::npos) {
    publish_route_(output, input, SignalType::VIDEO);
    if (has_audio_)
      publish_route_(output, input, SignalType::AUDIO);
  } else if (line.find("Vid") != std::string::npos ||
             line.find("RGB") != std::string::npos) {
    publish_route_(output, input, SignalType::VIDEO);
  } else if (line.find("Aud") != std::string::npos && has_audio_) {
    publish_route_(output, input, SignalType::AUDIO);
  }
}

void ExtronCrossPoint::process_line_(const std::string &line) {
  ESP_LOGD(TAG, "RX: %s", line.c_str());

  if (line.size() == 3 && line[0] == 'E' &&
      line[1] >= '0' && line[1] <= '9' &&
      line[2] >= '0' && line[2] <= '9') {
    ESP_LOGW(TAG, "Extron SIS error: %s", line.c_str());
    if (query_in_flight_)
      finish_query_();
    return;
  }

  // Numeric query response: input number (0 means no tie).
  char *end = nullptr;
  long input = strtol(line.c_str(), &end, 10);
  if (end != line.c_str() && *end == '\0' &&
      input >= 0 && input <= input_count_ && query_in_flight_) {
    publish_route_(current_query_.output, static_cast<uint8_t>(input),
                   current_query_.signal);
    finish_query_();
    return;
  }

  // Tie acknowledgements are unsolicited-style verbose responses.
  parse_tie_feedback_(line);
}

void ExtronCrossPoint::add_preset(const std::string &name) {
  presets_.push_back(Preset{name, {}});
}

void ExtronCrossPoint::add_preset_route(const std::string &name, uint8_t output,
                                        uint8_t video, uint8_t audio) {
  for (auto &preset : presets_) {
    if (preset.name == name) {
      preset.routes.push_back(PresetRoute{output, video, audio});
      return;
    }
  }
  ESP_LOGW(TAG, "Preset '%s' was not declared", name.c_str());
}

void ExtronCrossPoint::apply_preset(const std::string &name) {
  for (const auto &preset : presets_) {
    if (preset.name != name)
      continue;
    ESP_LOGI(TAG, "Applying ESPHome preset '%s'", name.c_str());
    for (const auto &route : preset.routes) {
      if (route.output == 0 || route.output > output_count_)
        continue;
      if (route.video != 255 && route.audio != 255 && has_audio_ &&
          route.video == route.audio) {
        route_all(route.video, route.output);
      } else {
        if (route.video != 255)
          this->route(route.video, route.output, SignalType::VIDEO);
        if (route.audio != 255 && has_audio_)
          this->route(route.audio, route.output, SignalType::AUDIO);
      }
    }
    request_full_status();
    return;
  }
  ESP_LOGW(TAG, "Unknown preset '%s'", name.c_str());
}

void ExtronCrossPoint::recall_global_preset(uint8_t preset) {
  // CrossPoint 300 documentation lists global presets 1..12 or 1..16
  // depending on model. The exact capacity is hardware-dependent.
  if (preset == 0 || preset > 16) {
    ESP_LOGW(TAG, "Global preset must be between 1 and 16");
    return;
  }
  char command[8];
  snprintf(command, sizeof(command), "%u.\r", preset);
  send_command_(command);
  request_full_status();
}

}  // namespace extron_crosspoint
}  // namespace esphome
