#pragma once

#include "crowdsync.h"

#include "esphome/components/light/light_effect.h"
#include "esphome/components/light/light_output.h"
#include "esphome/components/light/light_state.h"

namespace esphome::crowdsync {

class CrowdSyncLight : public light::LightOutput {
 public:
  void set_parent(CrowdSyncHub *parent) { this->parent_ = parent; }
  /// Bit 0 is group 1.
  void set_group_mask(uint16_t mask) { this->group_mask_ = mask; }

  light::LightTraits get_traits() override;
  void write_state(light::LightState *state) override;
  void set_effect(uint8_t effect);

 protected:
  void push_();

  CrowdSyncHub *parent_{nullptr};
  uint16_t group_mask_{0};
  GroupState state_;
};

/// An effect that runs on the wristband itself.
class CrowdSyncEffect : public light::LightEffect {
 public:
  CrowdSyncEffect(const char *name, uint8_t effect) : light::LightEffect(name), effect_(effect) {}
  void start() override { this->output_()->set_effect(this->effect_); }
  void stop() override { this->output_()->set_effect(0); }
  void apply() override {}

 protected:
  // light.py only offers this effect on crowdsync lights
  CrowdSyncLight *output_() { return static_cast<CrowdSyncLight *>(this->state_->get_output()); }

  uint8_t effect_;
};

}  // namespace esphome::crowdsync
