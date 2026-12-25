#include "crowdsync.h"

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::crowdsync {

static const char *const TAG = "crowdsync";

void CrowdSyncHub::loop() {
  const uint32_t now = millis();
  Engine::Frame frame;
  if (this->engine_.poll(now, frame))
    this->send_(frame);

  // Keep the gaps between back-to-back frames short, so a whole frame fits a wristband's listening window
  if (this->engine_.is_bursting(now)) {
    this->high_freq_.start();
  } else {
    this->high_freq_.stop();
  }
}

void CrowdSyncHub::send_(const Engine::Frame &frame) {
  auto call = this->transmitter_->transmit();
  auto *data = call.get_data();
  data->set_carrier_frequency(0);
  data->reserve(MAX_INTERVALS);
  encode_packet(frame.packet, frame.preamble, [data](uint32_t mark, uint32_t space) { data->item(mark, space); });
  call.perform();
}

bool CrowdSyncHub::set_group(uint8_t group, uint8_t effect, uint8_t red, uint8_t green, uint8_t blue) {
  if (group < 1 || group > GROUP_COUNT || effect > 15 || red > 15 || green > 15 || blue > 15) {
    ESP_LOGW(TAG, "Ignoring invalid values for group %u", group);
    return false;
  }
  if (!this->engine_.set_group(group - 1, GroupState{effect, red, green, blue}))
    return false;
  ESP_LOGV(TAG, "Group %u: effect %u, color %u/%u/%u", group, effect, red, green, blue);
  return true;
}

void CrowdSyncHub::identify() {
  ESP_LOGI(TAG, "Identify: 1 red, 2 green, 3 blue, 4 yellow, 5 cyan, 6 magenta, 7 white, "
                "8 red blinking, 9 green blinking, 10 blue blinking");
  this->engine_.identify(millis());
}

void CrowdSyncHub::dump_config() { ESP_LOGCONFIG(TAG, "CrowdSync wristband controller"); }

}  // namespace esphome::crowdsync
