#include "extron_crosspoint_select.h"
#include "esphome/core/log.h"

namespace esphome {
namespace extron_crosspoint {

static const char *const TAG = "extron_select";

void ExtronCrossPointSelect::setup() {
  if (parent_ == nullptr)
    return;
  parent_->register_select(this, output_, signal_);
  // Do not publish a guessed/default state. The first successful query
  // or tie-feedback message supplies the initial state.
}

void ExtronCrossPointSelect::publish_input(uint8_t input) {
  std::string option = input == 0
      ? "Input 0 (Disconnected)"
      : "Input " + std::to_string(input);
  publish_state(option);
}

void ExtronCrossPointSelect::control(const std::string &value) {
  if (parent_ == nullptr)
    return;

  uint8_t input = 255;
  if (value == "Input 0 (Disconnected)") {
    input = 0;
  } else if (value.rfind("Input ", 0) == 0) {
    const int parsed = atoi(value.c_str() + 6);
    if (parsed >= 1 && parsed <= parent_->input_count())
      input = static_cast<uint8_t>(parsed);
  }

  if (input == 255) {
    ESP_LOGW(TAG, "Invalid input option '%s'", value.c_str());
    return;
  }

  parent_->route(input, output_, signal_);
}

}  // namespace extron_crosspoint
}  // namespace esphome
