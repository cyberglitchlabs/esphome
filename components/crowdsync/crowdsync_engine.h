#pragma once
// CrowdSync packet encoding and transmit scheduling. No ESPHome dependencies, so it can be tested on a PC.
// Protocol: https://github.com/jamesw343/CrowdSync_RF/blob/main/OPERATION.md (MIT, (c) 2026 James Wang)

#include <array>
#include <cstddef>
#include <cstdint>

namespace esphome::crowdsync {

static constexpr size_t GROUP_COUNT = 10;
static constexpr size_t PACKET_BYTES = 22;
static constexpr size_t PREAMBLE_PULSES = 32;
static constexpr size_t MAX_INTERVALS = 2 * PREAMBLE_PULSES + 4 + PACKET_BYTES * 8 * 2 + 2;

struct GroupState {
  uint8_t effect{0};  // 0-15
  uint8_t red{0};     // 0-15
  uint8_t green{0};   // 0-15
  uint8_t blue{0};    // 0-15

  bool is_black() const { return this->red == 0 && this->green == 0 && this->blue == 0; }
  bool operator==(const GroupState &o) const {
    return this->effect == o.effect && this->red == o.red && this->green == o.green && this->blue == o.blue;
  }
  bool operator!=(const GroupState &o) const { return !(*this == o); }
};

using Groups = std::array<GroupState, GROUP_COUNT>;
using Packet = std::array<uint8_t, PACKET_BYTES>;

inline Packet build_packet(const Groups &groups) {
  Packet packet{};
  for (size_t i = 0; i < GROUP_COUNT; i++) {
    const GroupState &g = groups[i];
    packet[2 * i] = (g.effect << 4) | (g.red & 0x0F);
    packet[2 * i + 1] = (g.green << 4) | (g.blue & 0x0F);
    packet[20] ^= packet[2 * i] ^ packet[2 * i + 1];
  }
  return packet;
}

/// Calls item(mark_us, space_us) for every carrier-on/carrier-off pair of one packet.
template<typename F> void encode_packet(const Packet &packet, bool preamble, F &&item) {
  if (preamble) {
    for (size_t i = 0; i < PREAMBLE_PULSES; i++)
      item(120, 320);
  }
  item(120, 600);   // makes the decoder drop any partial packet
  item(120, 1600);  // sync
  for (uint8_t byte : packet) {
    for (uint8_t mask = 0x80; mask != 0; mask >>= 1) {
      if (byte & mask) {
        item(320, 120);
      } else {
        item(120, 320);
      }
    }
  }
  item(120, 2400);  // the closing pulse ends the last bit
}

/// Decides when to send, and what. An idle wristband only listens for about 179 ms every 1.28 s, so each
/// change is sent back to back for a few seconds, then refreshed before the wristband's 6 s timeout.
class Engine {
 public:
  struct Frame {
    Packet packet;
    bool preamble;
  };

  static constexpr uint32_t FRAME_MS = 84;           // 82.40 ms on air
  static constexpr uint32_t PREAMBLE_FRAME_MS = 98;  // 96.48 ms on air
  static constexpr uint32_t PREAMBLE_AFTER_MS = 50;  // silence after which the preamble helps
  static constexpr uint32_t IDENTIFY_MS = 60000;

  void set_burst_ms(uint32_t v) { this->burst_ms_ = v; }
  void set_keepalive_ms(uint32_t v) { this->keepalive_ms_ = v; }
  void set_off_hold_ms(uint32_t v) { this->off_hold_ms_ = v; }
  /// Pause between frames, for chips that cannot run Wi-Fi while they send.
  void set_frame_gap_ms(uint32_t v) { this->frame_gap_ms_ = v; }
  void set_keep_awake(bool v) { this->keep_awake_ = v; }

  const Groups &groups() const { return this->groups_; }

  /// Returns false when nothing has to be sent: the same state is already on its way. Repeating a state after its
  /// burst sends it again, for wristbands that missed it.
  bool set_group(size_t index, const GroupState &state) {
    if (index >= GROUP_COUNT)
      return false;
    if (this->groups_[index] == state && !this->identify_ && (this->dirty_ || this->bursting_))
      return false;
    this->groups_[index] = state;
    this->dirty_ = true;
    this->identify_ = false;
    return true;
  }

  /// Give every group its own look, to find out which group a wristband belongs to.
  void identify(uint32_t now) {
    this->identify_ = true;
    this->identify_start_ = now;
  }
  bool is_identifying() const { return this->identify_; }

  /// True while frames are sent back to back.
  bool is_bursting(uint32_t now) const {
    return this->dirty_ || this->identify_ || (this->started_ && now - this->changed_at_ < this->burst_ms_);
  }

  /// Returns true and fills frame when a frame has to be sent now.
  bool poll(uint32_t now, Frame &frame) {
    if (this->sent_any_ && now - this->last_start_ < this->last_length_ + this->frame_gap_ms_)
      return false;  // still on the air, or in the gap after it

    if (this->identify_ && now - this->identify_start_ >= IDENTIFY_MS) {
      this->identify_ = false;
      this->dirty_ = true;
    }
    if (this->dirty_) {
      this->dirty_ = false;
      this->started_ = true;
      this->changed_at_ = now;
    }

    this->bursting_ = this->is_bursting(now);
    if (!this->bursting_) {
      if (!this->started_)
        return false;
      bool hold = this->keep_awake_ || !this->all_black_();
      if (!hold) {
        if (now - this->changed_at_ >= this->burst_ms_ + this->off_hold_ms_) {
          this->started_ = false;  // everything is off and stays off, so stop transmitting
          return false;
        }
      }
      if (now - this->last_start_ < this->keepalive_ms_)
        return false;
    }

    frame.preamble = !this->sent_any_ || now - this->last_start_ - this->last_length_ >= PREAMBLE_AFTER_MS;
    frame.packet = build_packet(this->identify_ ? identify_groups(now - this->identify_start_) : this->groups_);
    this->sent_any_ = true;
    this->last_start_ = now;
    this->last_length_ = frame.preamble ? PREAMBLE_FRAME_MS : FRAME_MS;
    return true;
  }

  /// Groups 1-7 are steady; 8-10 switch slowly (1 s on, 1 s off).
  static Groups identify_groups(uint32_t elapsed) {
    const uint8_t on = (elapsed / 1000) % 2 == 0 ? 15 : 0;
    return {{
        {0, 15, 0, 0},    // 1 red
        {0, 0, 15, 0},    // 2 green
        {0, 0, 0, 15},    // 3 blue
        {0, 15, 15, 0},   // 4 yellow
        {0, 0, 15, 15},   // 5 cyan
        {0, 15, 0, 15},   // 6 magenta
        {0, 15, 15, 15},  // 7 white
        {0, on, 0, 0},    // 8 red, slow blink
        {0, 0, on, 0},    // 9 green, slow blink
        {0, 0, 0, on},    // 10 blue, slow blink
    }};
  }

 protected:
  bool all_black_() const {
    for (const auto &g : this->groups_) {
      if (!g.is_black())
        return false;
    }
    return true;
  }

  Groups groups_{};
  uint32_t burst_ms_{3500};
  uint32_t keepalive_ms_{1000};
  uint32_t off_hold_ms_{10000};
  uint32_t frame_gap_ms_{0};
  uint32_t changed_at_{0};
  uint32_t last_start_{0};
  uint32_t last_length_{0};
  uint32_t identify_start_{0};
  bool keep_awake_{false};
  bool dirty_{false};
  bool bursting_{false};  // as of the last poll()
  bool started_{false};
  bool sent_any_{false};
  bool identify_{false};
};

}  // namespace esphome::crowdsync
