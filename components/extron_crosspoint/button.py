import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import button
from . import extron_ns, ExtronCrossPoint

CONF_CROSSPOINT_ID = "crosspoint_id"
CONF_PRESET = "preset"
CONF_GLOBAL_PRESET = "global_preset"

ExtronPresetButton = extron_ns.class_(
    "ExtronPresetButton", button.Button
)

CONFIG_SCHEMA = button.button_schema(ExtronPresetButton).extend({
    cv.GenerateID(CONF_CROSSPOINT_ID): cv.use_id(ExtronCrossPoint),
    cv.Exclusive(CONF_PRESET, "preset_type"): cv.string,
    cv.Exclusive(CONF_GLOBAL_PRESET, "preset_type"): cv.int_range(min=1, max=16),
})

async def to_code(config):
    var = await button.new_button(config)
    parent = await cg.get_variable(config[CONF_CROSSPOINT_ID])
    cg.add(var.set_parent(parent))
    if CONF_PRESET in config:
        cg.add(var.set_preset(config[CONF_PRESET]))
    else:
        cg.add(var.set_global_preset(config[CONF_GLOBAL_PRESET]))
