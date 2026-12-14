#pragma once
#include "esphome/components/select/select.h"
#include "extron_crosspoint.h"

namespace esphome {
namespace extron_crosspoint {

class ExtronCrossPointSelect : public select::Select {
 public:
  void set_parent(ExtronCrossPoint *parent) { parent_ = parent; }
  void set_output(uint8_t output) { output_ = output; }
  void set_signal(SignalType signal) { signal_ = signal; }
  void publish_input(uint8_t input);

 protected:
  void setup() override;
  void control(const std::string &value) override;

  ExtronCrossPoint *parent_{nullptr};
  uint8_t output_{1};
  SignalType signal_{SignalType::VIDEO};
};

}  // namespace extron_crosspoint
}  // namespace esphome
