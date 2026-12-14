import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import CONF_ID

DEPENDENCIES = ["uart"]
AUTO_LOAD = ["select", "button"]

CONF_MODEL = "model"
CONF_UPDATE_INTERVAL = "update_interval"
CONF_RESPONSE_TIMEOUT = "response_timeout"
CONF_PRESETS = "presets"
CONF_PRESET_NAME = "name"
CONF_ROUTES = "routes"
CONF_OUTPUT = "output"
CONF_VIDEO = "video"
CONF_AUDIO = "audio"

MODELS = {
    "crosspoint_300_84_hv":   (8, 4, False),
    "crosspoint_300_84_hva":  (8, 4, True),
    "crosspoint_300_88_hv":   (8, 8, False),
    "crosspoint_300_88_hva":  (8, 8, True),
    "crosspoint_300_816_hv":  (8, 16, False),
    "crosspoint_300_816_hva": (8, 16, True),
    "crosspoint_300_124_hv":  (12, 4, False),
    "crosspoint_300_124_hva": (12, 4, True),
    "crosspoint_300_128_hv":  (12, 8, False),
    "crosspoint_300_128_hva": (12, 8, True),
    "crosspoint_300_168_hv":  (16, 8, False),
    "crosspoint_300_168_hva": (16, 8, True),
    "crosspoint_300_1616_hv":  (16, 16, False),
    "crosspoint_300_1616_hva": (16, 16, True),
}

extron_ns = cg.esphome_ns.namespace("extron_crosspoint")
ExtronCrossPoint = extron_ns.class_(
    "ExtronCrossPoint", cg.Component, uart.UARTDevice
)
SignalType = extron_ns.enum("SignalType")
PresetRoute = extron_ns.struct("PresetRoute")

def validate_preset_route(config):
    if CONF_VIDEO not in config and CONF_AUDIO not in config:
        raise cv.Invalid("Each preset route must define video, audio, or both")
    return config

ROUTE_SCHEMA = cv.All(cv.Schema({
    cv.Required(CONF_OUTPUT): cv.int_range(min=1, max=16),
    cv.Optional(CONF_VIDEO): cv.int_range(min=0, max=16),
    cv.Optional(CONF_AUDIO): cv.int_range(min=0, max=16),
}), validate_preset_route)

PRESET_SCHEMA = cv.Schema({
    cv.Required(CONF_PRESET_NAME): cv.string,
    cv.Required(CONF_ROUTES): cv.ensure_list(ROUTE_SCHEMA),
})

def validate_model_config(config):
    inputs, outputs, has_audio = MODELS[config[CONF_MODEL]]
    for preset in config.get(CONF_PRESETS, []):
        for route in preset[CONF_ROUTES]:
            if route[CONF_OUTPUT] > outputs:
                raise cv.Invalid(
                    f"Preset '{preset[CONF_PRESET_NAME]}' output "
                    f"{route[CONF_OUTPUT]} exceeds model output count {outputs}"
                )
            for key in (CONF_VIDEO, CONF_AUDIO):
                if key in route and route[key] > inputs:
                    raise cv.Invalid(
                        f"Preset '{preset[CONF_PRESET_NAME]}' {key} input "
                        f"{route[key]} exceeds model input count {inputs}"
                    )
            if not has_audio and CONF_AUDIO in route:
                raise cv.Invalid(
                    f"Preset '{preset[CONF_PRESET_NAME]}' requests audio "
                    "on an HV model; select an HVA model"
                )
    return config

CONFIG_SCHEMA = cv.All(cv.Schema({
    cv.GenerateID(): cv.declare_id(ExtronCrossPoint),
    cv.Required(CONF_MODEL): cv.one_of(*MODELS.keys(), lower=True),
    cv.Optional(CONF_UPDATE_INTERVAL, default="30s"): cv.positive_time_period_milliseconds,
    cv.Optional(CONF_RESPONSE_TIMEOUT, default="500ms"): cv.positive_time_period_milliseconds,
    cv.Optional(CONF_PRESETS, default=[]): cv.ensure_list(PRESET_SCHEMA),
}).extend(cv.COMPONENT_SCHEMA).extend(uart.UART_DEVICE_SCHEMA), validate_model_config)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    inputs, outputs, has_audio = MODELS[config[CONF_MODEL]]
    cg.add(var.set_model(config[CONF_MODEL]))
    cg.add(var.set_input_count(inputs))
    cg.add(var.set_output_count(outputs))
    cg.add(var.set_has_audio(has_audio))
    cg.add(var.set_update_interval(config[CONF_UPDATE_INTERVAL].total_milliseconds))
    cg.add(var.set_response_timeout(config[CONF_RESPONSE_TIMEOUT].total_milliseconds))

    for preset in config[CONF_PRESETS]:
        cg.add(var.add_preset(preset[CONF_PRESET_NAME]))
        for route in preset[CONF_ROUTES]:
            video = route.get(CONF_VIDEO, 255)
            audio = route.get(CONF_AUDIO, 255)
            cg.add(var.add_preset_route(
                preset[CONF_PRESET_NAME], route[CONF_OUTPUT], video, audio
            ))
