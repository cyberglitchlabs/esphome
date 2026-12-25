# CrowdSync Wristbands

## Description

Controls CrowdSync LED concert wristbands (board `#LED_RF 23A033V7_2`) from Home Assistant, with an ESP32 dev board and a 433 MHz CC1101 radio module. The wristbands need no changes.

**Status:** the config compiles and the radio packets match the [CrowdSync_RF](https://github.com/jamesw343/CrowdSync_RF) reference code. It has not been confirmed on real wristbands yet.

## Features

* One color light with brightness for all wristbands, or a light per group.
* 13 effects that run on the wristbands themselves.
* "Identify Groups" button that shows which group each wristband belongs to.
* The ESP32's BOOT button steps through red, green, blue, white and off, without Home Assistant.

## Configuration

### Usage

Include the base package in your device configuration. It also pulls in the `crowdsync` component from this repository, so there is nothing to copy:

```yaml
packages:
  device:
    url: https://github.com/cyberglitchlabs/esphome
    files: [packages/crowdsync_base.yaml]
    ref: main
```

See [crowdsync_example.yaml](../examples/crowdsync_example.yaml) for a full device config.

### Substitutions

| Name | Default | |
| :--- | :--- | :--- |
| `crowdsync_clk_pin` | `GPIO18` | SCK |
| `crowdsync_mosi_pin` | `GPIO23` | MOSI |
| `crowdsync_miso_pin` | `GPIO19` | MISO (GDO1) |
| `crowdsync_cs_pin` | `GPIO22` | CSN |
| `crowdsync_gdo0_pin` | `GPIO4` | GDO0, carries the signal |
| `crowdsync_output_power` | `10` | transmit power in dBm, -30 to 11 |
| `crowdsync_keep_awake` | `false` | `true` makes the wristbands react at once, but transmits all the time and uses more of their battery |
| `crowdsync_source` | `github://cyberglitchlabs/esphome@main` | where the component comes from |
| `crowdsync_refresh` | `1d` | how often ESPHome checks that source for changes |

### Trying a branch

The package and the component are fetched separately, so set both to the same branch. `0s` picks up new commits on every install:

```yaml
substitutions:
  crowdsync_source: "github://cyberglitchlabs/esphome@my-branch"
  crowdsync_refresh: 0s

packages:
  device:
    url: https://github.com/cyberglitchlabs/esphome
    files: [packages/crowdsync_base.yaml]
    ref: my-branch
    refresh: 0s
```

### Groups

Every wristband belongs to one of ten fixed groups, probably the number on its housing. Press **Identify Groups** to see which:

| Group | Color | Group | Color |
| :--- | :--- | :--- | :--- |
| 1 | red | 6 | magenta |
| 2 | green | 7 | white |
| 3 | blue | 8 | red, blinking slowly |
| 4 | yellow | 9 | green, blinking slowly |
| 5 | cyan | 10 | blue, blinking slowly |

It stops after a minute, or when you change a light. To give a group its own light, add one to your device config:

```yaml
light:
  - platform: crowdsync
    name: "Wristbands Group 6"
    groups: [6]
```

If two lights share a group, the last one changed wins.

### Effects

**Flashing lights:** the Blink effects run at 6 to 25 flashes a second, which can trigger seizures in people with photosensitive epilepsy. To leave effects out, list only the ones you want:

```yaml
light:
  - id: !extend wristbands
    effects:
      - crowdsync:
          name: "Twinkle"
          effect: random_fade_out
```

Names: `blink_6hz`, `blink_10hz`, `blink_14hz`, `blink_20hz`, `blink_25hz`, `random_flash`, `random_fade_out`, `random_fade_in`, `random_off_on`. The random ones also have a `_fast` version that triggers more often.

## Hardware Notes

* **Chip**: ESP32 (ESP32-WROOM-32 dev board).
* **Radio**: CC1101 module, 433 MHz version. Attach its antenna before powering it.
* **Power**: 3.3 V only. The 5 V pin (VIN) can destroy the module.

| CC1101 | ESP32 |
| :--- | :--- |
| GND | GND |
| VCC / 3.3V | 3V3 |
| GDO0 | GPIO4 |
| CSN | GPIO22 |
| SCK | GPIO18 |
| MOSI | GPIO23 |
| MISO / GDO1 (misprinted GOD1 on some modules) | GPIO19 |
| GDO2 | not connected |

433.92 MHz rules on power and transmit time differ by country. Lower `crowdsync_output_power` if you only need one room.

### Timing

An idle wristband only listens briefly every 1.3 s, so the first command takes about 1.5 s to reach them all. While the light is on, the ESP32 sends a refresh every second. After you turn it off, it goes quiet in about 14 s.

### Troubleshooting

1. The log should show a `CC1101:` section with a Chip ID. `Failed to verify CC1101` means a wiring or power problem.
2. If there is a Chip ID but no wristband lights up, check the GDO0 wire, which the Chip ID check doesn't cover. Then hold a wristband within a metre and press BOOT.
3. Briefly pressing a wristband's test contact should step through its built-in colors. If it doesn't, its battery is flat.

## Credit

The protocol was worked out by James Wang in [CrowdSync_RF](https://github.com/jamesw343/CrowdSync_RF) (MIT).
