#pragma once

#include <deque>
#include <string>
#include <vector>

#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace extron_crosspoint {

enum class SignalType : uint8_t { VIDEO = 0, AUDIO = 1 };

class ExtronCrossPointSelect;

struct PresetRoute {
  uint8_t output;
  uint8_t video;  // 255 = omitted
  uint8_t audio;  // 255 = omitted
};

struct Preset {
  std::string name;
  std::vector<PresetRoute> routes;
};

struct Query {
  uint8_t output;
  SignalType signal;
};

class ExtronCrossPoint : public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;

  void set_model(const std::string &model) { model_ = model; }
  void set_input_count(uint8_t value) { input_count_ = value; }
  void set_output_count(uint8_t value) { output_count_ = value; }
  void set_has_audio(bool value) { has_audio_ = value; }
  void set_update_interval(uint32_t value) { update_interval_ms_ = value; }
  void set_response_timeout(uint32_t value) { response_timeout_ms_ = value; }

  uint8_t input_count() const { return input_count_; }
  uint8_t output_count() const { return output_count_; }
  bool has_audio() const { return has_audio_; }

  void register_select(ExtronCrossPointSelect *entity, uint8_t output,
                       SignalType signal);
  void route(uint8_t input, uint8_t output, SignalType signal);
  void route_all(uint8_t input, uint8_t output);
  void request_full_status();
  uint8_t get_route(uint8_t output, SignalType signal) const;
  void apply_preset(const std::string &name);
  void recall_global_preset(uint8_t preset);

  void add_preset(const std::string &name);
  void add_preset_route(const std::string &name, uint8_t output,
                        uint8_t video, uint8_t audio);

 protected:
  void send_command_(const std::string &command);
  void process_line_(const std::string &line);
  void publish_route_(uint8_t output, uint8_t input, SignalType signal);
  void enqueue_query_(uint8_t output, SignalType signal);
  void service_query_queue_();
  void send_next_query_();
  void finish_query_();
  void parse_tie_feedback_(const std::string &line);

  std::string model_;
  uint8_t input_count_{8};
  uint8_t output_count_{4};
  bool has_audio_{true};
  uint32_t update_interval_ms_{30000};
  uint32_t response_timeout_ms_{500};
  uint32_t last_sync_ms_{0};
  uint32_t query_sent_ms_{0};

  uint8_t video_routes_[17]{};
  uint8_t audio_routes_[17]{};
  std::string rx_buffer_;

  std::deque<Query> query_queue_;
  bool query_in_flight_{false};
  Query current_query_{0, SignalType::VIDEO};

  std::vector<ExtronCrossPointSelect *> video_entities_[17];
  std::vector<ExtronCrossPointSelect *> audio_entities_[17];
  std::vector<Preset> presets_;
};

}  // namespace extron_crosspoint
}  // namespace esphome
