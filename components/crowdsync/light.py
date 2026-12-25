import esphome.codegen as cg
from esphome.components import light
from esphome.components.light.effects import register_effect, validate_effects
import esphome.config_validation as cv
from esphome.const import (
    CONF_DEFAULT_TRANSITION_LENGTH,
    CONF_EFFECT,
    CONF_EFFECTS,
    CONF_GAMMA_CORRECT,
    CONF_NAME,
    CONF_OUTPUT_ID,
)

from . import CONF_CROWDSYNC_ID, CrowdSyncHub, crowdsync_ns

DEPENDENCIES = ["crowdsync"]

CONF_GROUPS = "groups"

CrowdSyncLight = crowdsync_ns.class_("CrowdSyncLight", light.LightOutput)
CrowdSyncEffect = crowdsync_ns.class_("CrowdSyncEffect", light.LightEffect)

# Effects 14 (hold) and 15 (power saving) are left out: neither is a look, and 15 makes a
# wristband ignore most commands.
EFFECTS = {
    "blink_6hz": (1, "Blink 6 Hz"),
    "blink_10hz": (2, "Blink 10 Hz"),
    "blink_14hz": (3, "Blink 14 Hz"),
    "blink_20hz": (4, "Blink 20 Hz"),
    "blink_25hz": (5, "Blink 25 Hz"),
    "random_flash": (6, "Random flash"),
    "random_flash_fast": (7, "Frequent flash"),
    "random_fade_out": (8, "Random fade out"),
    "random_fade_out_fast": (9, "Frequent fade out"),
    "random_fade_in": (10, "Random fade in"),
    "random_fade_in_fast": (11, "Frequent fade in"),
    "random_off_on": (12, "Random off/on"),
    "random_off_on_fast": (13, "Frequent off/on"),
}


# Not added to light's RGB_EFFECTS, so other lights reject it: the effect casts its output to CrowdSyncLight
@register_effect(
    "crowdsync",
    CrowdSyncEffect,
    "CrowdSync",
    {cv.Required(CONF_EFFECT): cv.one_of(*EFFECTS, lower=True)},
)
async def crowdsync_effect_to_code(config, effect_id):
    return cg.new_Pvariable(
        effect_id, config[CONF_NAME], EFFECTS[config[CONF_EFFECT]][0]
    )


def _default_effects():
    return [
        {"crowdsync": {CONF_NAME: name, CONF_EFFECT: key}}
        for key, (_, name) in EFFECTS.items()
    ]


def _unique_groups(value):
    if len(set(value)) != len(value):
        raise cv.Invalid("Each group can only be listed once")
    return value


CONFIG_SCHEMA = light.RGB_LIGHT_SCHEMA.extend(
    {
        cv.GenerateID(CONF_OUTPUT_ID): cv.declare_id(CrowdSyncLight),
        cv.GenerateID(CONF_CROWDSYNC_ID): cv.use_id(CrowdSyncHub),
        cv.Optional(CONF_GROUPS, default=list(range(1, 11))): cv.All(
            cv.ensure_list(cv.int_range(min=1, max=10)),
            cv.Length(min=1),
            _unique_groups,
        ),
        cv.Optional(CONF_EFFECTS, default=_default_effects): validate_effects(
            ["crowdsync", "lambda", "automation"]
        ),
        cv.Optional(CONF_GAMMA_CORRECT, default=2.0): cv.positive_float,
        # About 12 updates a second and 16 levels are too coarse for a smooth transition
        cv.Optional(
            CONF_DEFAULT_TRANSITION_LENGTH, default="0s"
        ): cv.positive_time_period_milliseconds,
    }
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_OUTPUT_ID])
    parent = await cg.get_variable(config[CONF_CROWDSYNC_ID])
    cg.add(var.set_parent(parent))
    cg.add(var.set_group_mask(sum(1 << (group - 1) for group in config[CONF_GROUPS])))
    await light.register_light(var, config)
