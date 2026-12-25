import esphome.codegen as cg
from esphome.components import remote_base
import esphome.config_validation as cv
from esphome.const import CONF_ID

DEPENDENCIES = ["remote_transmitter"]
MULTI_CONF = True

CONF_CROWDSYNC_ID = "crowdsync_id"
CONF_TRANSMITTER_ID = "transmitter_id"
CONF_BURST = "burst"
CONF_FRAME_GAP = "frame_gap"
CONF_KEEPALIVE = "keepalive"
CONF_OFF_HOLD = "off_hold"
CONF_KEEP_AWAKE = "keep_awake"

crowdsync_ns = cg.esphome_ns.namespace("crowdsync")
CrowdSyncHub = crowdsync_ns.class_("CrowdSyncHub", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(CrowdSyncHub),
        cv.GenerateID(CONF_TRANSMITTER_ID): cv.use_id(
            remote_base.RemoteTransmitterBase
        ),
        # How long each change is repeated back to back
        cv.SplitDefault(
            CONF_BURST,
            esp32="3500ms",
            esp32_c2="10s",
            esp32_c61="10s",
            esp8266="10s",
            rp2="10s",
            bk72xx="10s",
            rtl87xx="10s",
            ln882x="10s",
        ): cv.positive_time_period_milliseconds,
        # Without RMT hardware (ESP32-C2 and C61 lack it too), interrupts are off while a frame is sent. The pause
        # lets Wi-Fi run, and the longer burst makes up for the frames lost to it.
        cv.SplitDefault(
            CONF_FRAME_GAP,
            esp32="0ms",
            esp32_c2="40ms",
            esp32_c61="40ms",
            esp8266="40ms",
            rp2="40ms",
            bk72xx="40ms",
            rtl87xx="40ms",
            ln882x="40ms",
        ): cv.positive_time_period_milliseconds,
        # The wristbands time out after about 6 s without a packet
        cv.Optional(CONF_KEEPALIVE, default="1s"): cv.All(
            cv.positive_time_period_milliseconds,
            cv.Range(
                min=cv.TimePeriod(milliseconds=100), max=cv.TimePeriod(seconds=5)
            ),
        ),
        # How long "off" is refreshed before the transmitter goes quiet
        cv.Optional(
            CONF_OFF_HOLD, default="10s"
        ): cv.positive_time_period_milliseconds,
        # Never go quiet, so the wristbands react at once
        cv.Optional(CONF_KEEP_AWAKE, default=False): cv.boolean,
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    transmitter = await cg.get_variable(config[CONF_TRANSMITTER_ID])
    cg.add(var.set_transmitter(transmitter))
    cg.add(var.set_burst(config[CONF_BURST]))
    cg.add(var.set_frame_gap(config[CONF_FRAME_GAP]))
    cg.add(var.set_keepalive(config[CONF_KEEPALIVE]))
    cg.add(var.set_off_hold(config[CONF_OFF_HOLD]))
    cg.add(var.set_keep_awake(config[CONF_KEEP_AWAKE]))
