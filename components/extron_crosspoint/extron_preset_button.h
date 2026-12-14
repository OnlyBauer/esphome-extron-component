#pragma once
#include "esphome/components/button/button.h"
#include "extron_crosspoint.h"

namespace esphome {
namespace extron_crosspoint {

class ExtronPresetButton : public button::Button {
 public:
  void set_parent(ExtronCrossPoint *parent) { parent_ = parent; }
  void set_preset(const std::string &preset) { preset_ = preset; }
  void set_global_preset(uint8_t preset) { global_preset_ = preset; is_global_ = true; }

 protected:
  void press_action() override {
    if (parent_ == nullptr)
      return;
    if (is_global_)
      parent_->recall_global_preset(global_preset_);
    else
      parent_->apply_preset(preset_);
  }

  ExtronCrossPoint *parent_{nullptr};
  std::string preset_;
  uint8_t global_preset_{0};
  bool is_global_{false};
};

}  // namespace extron_crosspoint
}  // namespace esphome
