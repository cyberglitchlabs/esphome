#pragma once

#include "crowdsync_engine.h"

#include "esphome/components/remote_base/remote_base.h"
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"

namespace esphome::crowdsync {

class CrowdSyncHub : public Component {
 public:
  void set_transmitter(remote_base::RemoteTransmitterBase *transmitter) { this->transmitter_ = transmitter; }
  void set_burst(uint32_t ms) { this->engine_.set_burst_ms(ms); }
  void set_keepalive(uint32_t ms) { this->engine_.set_keepalive_ms(ms); }
  void set_off_hold(uint32_t ms) { this->engine_.set_off_hold_ms(ms); }
  void set_frame_gap(uint32_t ms) { this->engine_.set_frame_gap_ms(ms); }
  void set_keep_awake(bool keep_awake) { this->engine_.set_keep_awake(keep_awake); }

  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::LATE; }

  /// Set one group (1-10). effect and the colors are 0-15. Returns false when there was nothing new to send.
  bool set_group(uint8_t group, uint8_t effect, uint8_t red, uint8_t green, uint8_t blue);
  /// Show a different color on every group for a minute, or until a light changes.
  void identify();

 protected:
  void send_(const Engine::Frame &frame);

  remote_base::RemoteTransmitterBase *transmitter_{nullptr};
  Engine engine_;
  HighFrequencyLoopRequester high_freq_;
};

}  // namespace esphome::crowdsync
