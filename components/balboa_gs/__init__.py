import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.components import sensor, text_sensor, binary_sensor, switch, button, climate
from esphome.const import (
    CONF_ID,
    UNIT_CELSIUS,
    DEVICE_CLASS_TEMPERATURE,
    STATE_CLASS_MEASUREMENT,
)

CODEOWNERS = ["@ggtimtom"]
AUTO_LOAD = ["sensor", "text_sensor", "binary_sensor", "switch", "button", "climate"]

balboa_ns = cg.esphome_ns.namespace("balboa_gs")
BalboaGSComponent = balboa_ns.class_("BalboaGSComponent", cg.PollingComponent)
BalboaClimate = balboa_ns.class_("BalboaClimate", climate.Climate, cg.Component)
BalboaSwitch = balboa_ns.class_("BalboaSwitch", switch.Switch)
BalboaButton = balboa_ns.class_("BalboaButton", button.Button)

CONF_CLOCK_PIN = "clock_pin"
CONF_READ_PIN = "read_pin"
CONF_WRITE_PIN = "write_pin"
CONF_WATER_TEMP = "water_temperature"
CONF_DISPLAY_TEXT = "display_text"
CONF_RAW_BITS = "raw_bits"
CONF_HEATER = "heater"
CONF_HEAT_ICON = "heat_icon"
CONF_FILTER = "filter"
CONF_FILTER1 = "filter1"
CONF_FILTER2 = "filter2"
CONF_FILTRATION = "filtration"
CONF_DISPLAY_LIGHT = "display_backlight"
CONF_STANDARD_MODE = "standard_mode"
CONF_ECO_MODE = "eco_mode"
CONF_PUMP1 = "pump1"
CONF_PUMP2 = "pump2"
CONF_BLOWER = "blower"
CONF_LIGHT = "light"
CONF_MODE_BUTTON = "mode_button"
CONF_CLIMATE = "thermostat"

BINARY_SENSOR_KEYS = [
    CONF_HEATER,
    CONF_HEAT_ICON,
    CONF_FILTER,
    CONF_FILTER1,
    CONF_FILTER2,
    CONF_FILTRATION,
    CONF_DISPLAY_LIGHT,
    CONF_STANDARD_MODE,
    CONF_ECO_MODE,
]

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(BalboaGSComponent),
    cv.Required(CONF_CLOCK_PIN): pins.internal_gpio_input_pin_schema,
    cv.Required(CONF_READ_PIN): pins.internal_gpio_input_pin_schema,
    cv.Required(CONF_WRITE_PIN): pins.internal_gpio_output_pin_schema,
    cv.Optional(CONF_WATER_TEMP): sensor.sensor_schema(
        unit_of_measurement=UNIT_CELSIUS,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_TEMPERATURE,
        state_class=STATE_CLASS_MEASUREMENT,
    ),
    cv.Optional(CONF_DISPLAY_TEXT): text_sensor.text_sensor_schema(),
    cv.Optional(CONF_RAW_BITS): text_sensor.text_sensor_schema(),
    **{cv.Optional(k): binary_sensor.binary_sensor_schema() for k in BINARY_SENSOR_KEYS},
    cv.Optional(CONF_PUMP1): switch.switch_schema(BalboaSwitch),
    cv.Optional(CONF_PUMP2): switch.switch_schema(BalboaSwitch),
    cv.Optional(CONF_BLOWER): switch.switch_schema(BalboaSwitch),
    cv.Optional(CONF_LIGHT): switch.switch_schema(BalboaSwitch),
    cv.Optional(CONF_MODE_BUTTON): button.button_schema(BalboaButton),
    cv.Optional(CONF_CLIMATE): climate.climate_schema(BalboaClimate),
}).extend(cv.polling_component_schema("2s"))

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    clk = await cg.gpio_pin_expression(config[CONF_CLOCK_PIN])
    read = await cg.gpio_pin_expression(config[CONF_READ_PIN])
    write = await cg.gpio_pin_expression(config[CONF_WRITE_PIN])
    cg.add(var.set_pins(clk, read, write))

    if CONF_WATER_TEMP in config:
        sens = await sensor.new_sensor(config[CONF_WATER_TEMP])
        cg.add(var.set_water_temp_sensor(sens))

    if CONF_DISPLAY_TEXT in config:
        txt = await text_sensor.new_text_sensor(config[CONF_DISPLAY_TEXT])
        cg.add(var.set_display_text_sensor(txt))

    if CONF_RAW_BITS in config:
        raw = await text_sensor.new_text_sensor(config[CONF_RAW_BITS])
        cg.add(var.set_raw_bits_sensor(raw))

    for key in BINARY_SENSOR_KEYS:
        if key in config:
            bin_s = await binary_sensor.new_binary_sensor(config[key])
            cg.add(getattr(var, f"set_{key}_sensor")(bin_s))

    for key, idx in [(CONF_PUMP1, 1), (CONF_PUMP2, 2), (CONF_BLOWER, 3), (CONF_LIGHT, 4)]:
        if key in config:
            sw = await switch.new_switch(config[key])
            cg.add(sw.set_parent(var, idx))
            cg.add(getattr(var, f"set_{key}_switch")(sw))

    if CONF_MODE_BUTTON in config:
        btn = await button.new_button(config[CONF_MODE_BUTTON])
        cg.add(btn.set_parent(var))

    if CONF_CLIMATE in config:
        clim = await climate.new_climate(config[CONF_CLIMATE])
        cg.add(clim.set_parent(var))
        cg.add(var.set_climate(clim))
