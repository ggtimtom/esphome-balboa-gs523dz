import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.components import sensor, text_sensor, binary_sensor, switch, button, climate, select
from esphome.const import (
    CONF_ID,
    UNIT_CELSIUS,
    DEVICE_CLASS_TEMPERATURE,
    STATE_CLASS_MEASUREMENT,
)

CODEOWNERS = ["@ggtimtom"]
AUTO_LOAD = ["sensor", "text_sensor", "binary_sensor", "switch", "button", "climate", "select"]

balboa_ns = cg.esphome_ns.namespace("balboa_gs")
BalboaGSComponent = balboa_ns.class_("BalboaGSComponent", cg.PollingComponent)
BalboaClimate = balboa_ns.class_("BalboaClimate", climate.Climate, cg.Component)
BalboaSwitch = balboa_ns.class_("BalboaSwitch", switch.Switch)
BalboaButton = balboa_ns.class_("BalboaButton", button.Button)
BalboaSelect = balboa_ns.class_("BalboaSelect", select.Select)

CONF_CLOCK_PIN = "clock_pin"
CONF_READ_PIN = "read_pin"
CONF_WRITE_PIN = "write_pin"

CONF_WATER_TEMP = "water_temperature"
CONF_DISPLAY_TEXT = "display_text"
CONF_RAW_BITS = "raw_bits"
CONF_HEATING_MODE_TEXT = "heating_mode_text"
CONF_FILTER_TEXT = "filter_text"
CONF_AMPM_TEXT = "ampm_text"

CONF_HEATER = "heater"
CONF_HEAT_ICON = "heat_icon"
CONF_FILTER = "filter"
CONF_FILTER1 = "filter1"
CONF_FILTER2 = "filter2"
CONF_FILTRATION = "filtration"
CONF_DISPLAY_LIGHT = "display_backlight"
CONF_STANDARD_MODE = "standard_mode"
CONF_ECO_MODE = "eco_mode"
CONF_COLON = "colon"
CONF_AM = "am"
CONF_PM = "pm"

CONF_PUMP1 = "pump1"
CONF_PUMP2 = "pump2"
CONF_BLOWER = "blower"
CONF_LIGHT = "light"

CONF_TEMP_UP_BUTTON = "temp_up_button"
CONF_TEMP_DOWN_BUTTON = "temp_down_button"
CONF_TIME_BUTTON = "time_button"
CONF_MODE_BUTTON = "mode_button"
CONF_LIGHT_BUTTON = "light_button"
CONF_PUMP1_BUTTON = "pump1_button"
CONF_PUMP2_BUTTON = "pump2_button"
CONF_BLOWER_BUTTON = "blower_button"

CONF_CLIMATE = "thermostat"
CONF_HEATING_MODE_SELECT = "heating_mode_select"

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
    CONF_COLON,
    CONF_AM,
    CONF_PM,
]

BUTTON_KEYS = [
    (CONF_PUMP1_BUTTON, 1),
    (CONF_PUMP2_BUTTON, 2),
    (CONF_BLOWER_BUTTON, 3),
    (CONF_LIGHT_BUTTON, 4),
    (CONF_MODE_BUTTON, 5),
    (CONF_TEMP_UP_BUTTON, 6),
    (CONF_TEMP_DOWN_BUTTON, 7),
    (CONF_TIME_BUTTON, 8),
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
    cv.Optional(CONF_HEATING_MODE_TEXT): text_sensor.text_sensor_schema(),
    cv.Optional(CONF_FILTER_TEXT): text_sensor.text_sensor_schema(),
    cv.Optional(CONF_AMPM_TEXT): text_sensor.text_sensor_schema(),
    **{cv.Optional(k): binary_sensor.binary_sensor_schema() for k in BINARY_SENSOR_KEYS},
    cv.Optional(CONF_PUMP1): switch.switch_schema(BalboaSwitch),
    cv.Optional(CONF_PUMP2): switch.switch_schema(BalboaSwitch),
    cv.Optional(CONF_BLOWER): switch.switch_schema(BalboaSwitch),
    cv.Optional(CONF_LIGHT): switch.switch_schema(BalboaSwitch),
    **{cv.Optional(k): button.button_schema(BalboaButton) for k, _ in BUTTON_KEYS},
    cv.Optional(CONF_CLIMATE): climate.climate_schema(BalboaClimate),
    cv.Optional(CONF_HEATING_MODE_SELECT): select.select_schema(BalboaSelect),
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

    for key in [CONF_DISPLAY_TEXT, CONF_RAW_BITS, CONF_HEATING_MODE_TEXT, CONF_FILTER_TEXT, CONF_AMPM_TEXT]:
        if key in config:
            txt = await text_sensor.new_text_sensor(config[key])
            cg.add(getattr(var, f"set_{key}_sensor")(txt))

    for key in BINARY_SENSOR_KEYS:
        if key in config:
            bin_s = await binary_sensor.new_binary_sensor(config[key])
            cg.add(getattr(var, f"set_{key}_sensor")(bin_s))

    for key, idx in [(CONF_PUMP1, 1), (CONF_PUMP2, 2), (CONF_BLOWER, 3), (CONF_LIGHT, 4)]:
        if key in config:
            sw = await switch.new_switch(config[key])
            cg.add(sw.set_parent(var, idx))
            cg.add(getattr(var, f"set_{key}_switch")(sw))

    for key, idx in BUTTON_KEYS:
        if key in config:
            btn = await button.new_button(config[key])
            cg.add(btn.set_parent(var, idx))

    if CONF_CLIMATE in config:
        clim = await climate.new_climate(config[CONF_CLIMATE])
        cg.add(clim.set_parent(var))
        cg.add(var.set_climate(clim))

    if CONF_HEATING_MODE_SELECT in config:
        cg.add_define("USE_SELECT")
        sel = await select.new_select(
            config[CONF_HEATING_MODE_SELECT],
            options=["Standard", "Eco", "Sleep"],
        )
        cg.add(sel.set_parent(var))
        cg.add(var.set_heating_mode_select(sel))
