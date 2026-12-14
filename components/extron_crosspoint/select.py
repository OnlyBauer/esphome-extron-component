import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import select
from esphome.const import CONF_ID
from . import extron_ns, ExtronCrossPoint, MODELS

CONF_CROSSPOINT_ID = "crosspoint_id"
CONF_OUTPUT = "output"
CONF_SIGNAL = "signal"
CONF_INPUTS = "input_count"

ExtronCrossPointSelect = extron_ns.class_(
    "ExtronCrossPointSelect", select.Select
)

def validate_select(config):
    if config[CONF_INPUTS] < 1 or config[CONF_INPUTS] > 16:
        raise cv.Invalid("input_count must be between 1 and 16")
    return config

CONFIG_SCHEMA = cv.All(select.select_schema(ExtronCrossPointSelect).extend({
    cv.GenerateID(CONF_CROSSPOINT_ID): cv.use_id(ExtronCrossPoint),
    cv.Required(CONF_OUTPUT): cv.int_range(min=1, max=16),
    cv.Optional(CONF_SIGNAL, default="video"): cv.one_of("video", "audio"),
    cv.Required(CONF_INPUTS): cv.int_range(min=1, max=16),
}), validate_select)

async def to_code(config):
    options = ["Input 0 (Disconnected)"] + [
        f"Input {i}" for i in range(1, config[CONF_INPUTS] + 1)
    ]
    var = await select.new_select(config, options=options)
    parent = await cg.get_variable(config[CONF_CROSSPOINT_ID])
    cg.add(var.set_parent(parent))
    cg.add(var.set_output(config[CONF_OUTPUT]))
    signal = cg.RawExpression(
        "esphome::extron_crosspoint::SignalType::" +
        ("VIDEO" if config[CONF_SIGNAL] == "video" else "AUDIO")
    )
    cg.add(var.set_signal(signal))
    # Select entities are not Components and have no setup() lifecycle hook.
    # Register them with the parent during code generation instead.
    cg.add(parent.register_select(var, config[CONF_OUTPUT], signal))
