#include "crowdsync_light.h"

#include <algorithm>
#include <cmath>

#include "esphome/core/log.h"

namespace esphome::crowdsync {

static const char *const TAG = "crowdsync.light";

light::LightTraits CrowdSyncLight::get_traits() {
  auto traits = light::LightTraits();
  traits.set_supported_color_modes({light::ColorMode::RGB});
  return traits;
}

void CrowdSyncLight::write_state(light::LightState *state) {
  float red, green, blue;
  state->current_values_as_rgb(&red, &green, &blue);
  GroupState next{this->state_.effect, static_cast<uint8_t>(lroundf(red * 15.0f)),
                  static_cast<uint8_t>(lroundf(green * 15.0f)), static_cast<uint8_t>(lroundf(blue * 15.0f))};
  // The wristbands only have 16 levels; a dimmed light that is on must not round down to off
  const float peak = std::max({red, green, blue});
  if (next.is_black() && peak > 0.0f) {
    next.red = red == peak;
    next.green = green == peak;
    next.blue = blue == peak;
  }
  this->state_ = next;
  this->push_();
}

void CrowdSyncLight::set_effect(uint8_t effect) {
  this->state_.effect = effect;
  this->push_();
}

void CrowdSyncLight::push_() {
  GroupState out = this->state_;
  if (out.is_black())
    out.effect = 0;  // steady black is the reliable "off", and keeps the receiver on
  bool changed = false;
  for (uint8_t i = 0; i < GROUP_COUNT; i++) {
    if (this->group_mask_ & (1 << i))
      changed |= this->parent_->set_group(i + 1, out.effect, out.red, out.green, out.blue);
  }
  // A transition calls this on every loop, mostly without a new color level
  if (changed)
    ESP_LOGD(TAG, "Sending effect %u, color %u/%u/%u", out.effect, out.red, out.green, out.blue);
}

}  // namespace esphome::crowdsync
