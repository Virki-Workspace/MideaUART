from esphome import automation
import esphome.codegen as cg
from esphome.components import (
    binary_sensor, climate, number, remote_base, remote_transmitter, select, sensor, switch, text_sensor, uart,
)
from esphome.components.climate import (
    CLIMATE_MODES,
    CLIMATE_PRESETS,
    CLIMATE_SWING_MODES,
)
from esphome.components.remote_base import CONF_TRANSMITTER_ID
import esphome.config_validation as cv
from esphome.const import (
    STATE_CLASS_TOTAL,
    CONF_AUTOCONF,
    CONF_BEEPER,
    CONF_CUSTOM_FAN_MODES,
    CONF_CUSTOM_PRESETS,
    CONF_ID,
    CONF_NUM_ATTEMPTS,
    CONF_OUTDOOR_TEMPERATURE,
    CONF_PERIOD,
    CONF_SUPPORTED_MODES,
    CONF_SUPPORTED_PRESETS,
    CONF_SUPPORTED_SWING_MODES,
    CONF_TEMPERATURE,
    CONF_TIMEOUT,
    CONF_USE_FAHRENHEIT,
    DEVICE_CLASS_ENERGY,
    DEVICE_CLASS_HUMIDITY,
    DEVICE_CLASS_POWER,
    DEVICE_CLASS_TEMPERATURE,
    ICON_POWER,
    ICON_THERMOMETER,
    ICON_WATER_PERCENT,
    PLATFORM_ESP32,
    PLATFORM_ESP8266,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_CELSIUS,
    UNIT_KILOWATT_HOURS,
    UNIT_PERCENT,
    UNIT_WATT,
)
from esphome.core import CORE
from esphome.types import ConfigType

CODEOWNERS = ["@dudanov"]
DEPENDENCIES = ["climate", "uart"]
AUTO_LOAD = ["sensor", "binary_sensor", "switch", "select", "number", "text_sensor"]
CONF_POWER_USAGE = "power_usage"
CONF_COMPRESSOR_POWER = "compressor_power"
CONF_POWER_FORMAT = "power_format"
CONF_ENERGY_FORMAT = "energy_format"
CONF_TOTAL_ENERGY = "total_energy"
CONF_HUMIDITY_SETPOINT = "humidity_setpoint"
CONF_DISPLAY_CONTROL = "display_control"
midea_ac_ns = cg.esphome_ns.namespace("midea").namespace("ac")
AirConditioner = midea_ac_ns.class_("AirConditioner", climate.Climate, cg.Component)
Capabilities = midea_ac_ns.namespace("Constants")
DisplayControl = midea_ac_ns.enum("DisplayControl", is_class=True)
StatusFlag = midea_ac_ns.enum("StatusFlag", is_class=True)
PropertySwitch = midea_ac_ns.class_("PropertySwitch", switch.Switch)
StatusSwitch = midea_ac_ns.class_("StatusSwitch", switch.Switch)
PropertySelect = midea_ac_ns.class_("PropertySelect", select.Select)
FanSpeedNumber = midea_ac_ns.class_("FanSpeedNumber", number.Number)
PropertyNumber = midea_ac_ns.class_("PropertyNumber", number.Number)
AuxModeSelect = midea_ac_ns.class_("AuxModeSelect", select.Select)
CONF_ERROR_CODE = "error_code"
CONF_CURRENT_ENERGY = "current_energy"
CONF_CAPABILITY_GATING = "capability_gating"
CONF_PROPERTY_INTERVAL = "property_interval"
CONF_LIBRARY_SOURCE = "library_source"
# The library is fetched from the same repository as this component. Pin a commit or tag with
# library_source (e.g. "https://github.com/Virki-Workspace/esphome-midea-uart.git#<commit>") for reproducible
# builds, or point it at a local checkout ("file:///path/to/MideaUART").
DEFAULT_LIBRARY_SOURCE = "https://github.com/Virki-Workspace/esphome-midea-uart.git#main"


def templatize(value):
    if isinstance(value, cv.Schema):
        value = value.schema
    ret = {}
    for key, val in value.items():
        ret[key] = cv.templatable(val)
    return cv.Schema(ret)


ALLOWED_CLIMATE_MODES = {
    k: CLIMATE_MODES[k] for k in ("HEAT_COOL", "COOL", "HEAT", "DRY", "FAN_ONLY")
}

ALLOWED_CLIMATE_PRESETS = {k: CLIMATE_PRESETS[k] for k in ("ECO", "BOOST", "SLEEP")}

ALLOWED_CLIMATE_SWING_MODES = {
    k: CLIMATE_SWING_MODES[k] for k in ("BOTH", "VERTICAL", "HORIZONTAL")
}

CUSTOM_FAN_MODES = {
    "SILENT": Capabilities.SILENT,
    "TURBO": Capabilities.TURBO,
}

CUSTOM_PRESETS = {
    "FREEZE_PROTECTION": Capabilities.FREEZE_PROTECTION,
}

# How midea_ac.display_toggle reaches the appliance; see do_display_toggle() for the AUTO rules
DISPLAY_CONTROLS = DisplayControl.options(
    "UART", "AUTO", "IR", prefix="DISPLAY_CONTROL_"
)

validate_modes = cv.enum(ALLOWED_CLIMATE_MODES, upper=True)
validate_presets = cv.enum(ALLOWED_CLIMATE_PRESETS, upper=True)
validate_swing_modes = cv.enum(ALLOWED_CLIMATE_SWING_MODES, upper=True)
validate_custom_fan_modes = cv.enum(CUSTOM_FAN_MODES, upper=True)
validate_custom_presets = cv.enum(CUSTOM_PRESETS, upper=True)
validate_display_control = cv.enum(DISPLAY_CONTROLS, upper=True)


def validate_display_control_with_transmitter(config: ConfigType) -> ConfigType:
    """`display_control: IR` needs a `remote_transmitter` to send through; UART and AUTO do not."""
    if config.get(CONF_DISPLAY_CONTROL) == "IR" and CONF_TRANSMITTER_ID not in config:
        raise cv.Invalid(
            f"'{CONF_DISPLAY_CONTROL}: IR' requires '{CONF_TRANSMITTER_ID}' to be set"
        )
    return config


DIAGNOSTIC_SENSORS = {
    "compressor_frequency": ("Hz", "frequency", 0),
    "target_compressor_frequency": ("Hz", "frequency", 0),
    "compressor_current": ("A", "current", 0),
    "compressor_voltage": ("V", "voltage", 0),
    "indoor_ambient_temperature": (UNIT_CELSIUS, DEVICE_CLASS_TEMPERATURE, 1),
    "indoor_coil_temperature": (UNIT_CELSIUS, DEVICE_CLASS_TEMPERATURE, 1),
    "outdoor_coil_temperature": (UNIT_CELSIUS, DEVICE_CLASS_TEMPERATURE, 1),
    "outdoor_ambient_temperature": (UNIT_CELSIUS, DEVICE_CLASS_TEMPERATURE, 1),
    "discharge_temperature": (UNIT_CELSIUS, DEVICE_CLASS_TEMPERATURE, 0),
    "target_indoor_fan_speed": ("rpm", None, 0),
    "indoor_fan_speed": ("rpm", None, 0),
    "outdoor_fan_speed": ("rpm", None, 0),
    # group 0 (midea-local XC140 layout)
    "power_on_time": ("h", "duration", 1),
    "total_operating_time": ("h", "duration", 1),
    "current_operating_time": ("h", "duration", 1),
    # group 5 (msmart-ng)
    "measured_indoor_humidity": (UNIT_PERCENT, DEVICE_CLASS_HUMIDITY, 0),
    "outdoor_fan_speed_group5": ("rpm", None, 0),
    # group 11 (msmart-ng / midea-local)
    "horizontal_louver_angle": (UNIT_PERCENT, None, 0),
    "vertical_louver_angle": (UNIT_PERCENT, None, 0),
}

# Config key -> DiagnosticField enumerator in DiagnosticData.h
DIAGNOSTIC_FIELDS = {
    "compressor_frequency": "COMPRESSOR_FREQUENCY",
    "target_compressor_frequency": "TARGET_COMPRESSOR_FREQUENCY",
    "compressor_current": "COMPRESSOR_CURRENT",
    "compressor_voltage": "COMPRESSOR_VOLTAGE",
    "indoor_ambient_temperature": "INDOOR_AMBIENT_TEMPERATURE",
    "indoor_coil_temperature": "INDOOR_COIL_TEMPERATURE",
    "outdoor_coil_temperature": "OUTDOOR_COIL_TEMPERATURE",
    "outdoor_ambient_temperature": "OUTDOOR_AMBIENT_TEMPERATURE",
    "discharge_temperature": "DISCHARGE_TEMPERATURE",
    "target_indoor_fan_speed": "TARGET_INDOOR_FAN_SPEED",
    "indoor_fan_speed": "INDOOR_FAN_SPEED",
    "outdoor_fan_speed": "OUTDOOR_FAN_SPEED",
    "power_on_time": "POWER_ON_TIME_HOURS",
    "total_operating_time": "TOTAL_OPERATING_TIME_HOURS",
    "current_operating_time": "CURRENT_OPERATING_TIME_HOURS",
    "measured_indoor_humidity": "MEASURED_INDOOR_HUMIDITY",
    "outdoor_fan_speed_group5": "OUTDOOR_FAN_SPEED_G5",
    "horizontal_louver_angle": "HORIZONTAL_LOUVER_ANGLE",
    "vertical_louver_angle": "VERTICAL_LOUVER_ANGLE",
    # binary
    "water_pump": "WATER_PUMP_RUNNING",
    "defrost": "DEFROST_ACTIVE",
}

DIAGNOSTIC_BINARY_SENSORS = {
    "water_pump": "running",
    "defrost": None,
}

# Property switches: key -> (PropertyId, icon). IDs and encodings from msmart-ng (MIT).
PROPERTY_SWITCHES = {
    "out_silent": (0x00CD, "mdi:volume-off"),
    "self_clean": (0x0039, "mdi:spray-bottle"),
    "breezeless": (0x0018, "mdi:weather-windy-variant"),
    "breeze_away": (0x0042, "mdi:weather-windy"),
    "flash_cool": (0x0067, "mdi:snowflake-alert"),
    "cascade": (0x0059, "mdi:rotate-360"),
    "anion": (0x021E, "mdi:atom"),
    "ieco": (0x00E3, "mdi:leaf"),
    "fresh_air": (0x004B, "mdi:air-filter"),
    "sound": (0x022C, "mdi:volume-high"),
}

STATUS_SWITCHES = {
    "purifier": ("PURIFIER", "mdi:air-purifier"),
    "aux_heat": ("AUX_HEAT", "mdi:heating-coil"),
    "fahrenheit": ("FAHRENHEIT", "mdi:temperature-fahrenheit"),
}

SWING_ANGLE_OPTIONS = {"Off": 0, "Position 1": 1, "Position 2": 25, "Position 3": 50, "Position 4": 75, "Position 5": 100}
PROPERTY_SELECTS = {
    "rate_select": (0x0048, {"Off": 100, "Gear 50%": 50, "Gear 75%": 75, "Level 1": 1, "Level 2": 20,
                             "Level 3": 40, "Level 4": 60, "Level 5": 80}, "mdi:speedometer"),
    "vertical_swing_angle": (0x0009, SWING_ANGLE_OPTIONS, "mdi:arrow-up-down"),
    "horizontal_swing_angle": (0x000A, SWING_ANGLE_OPTIONS, "mdi:arrow-left-right"),
    "breeze_mode": (0x0043, {"Off": 1, "Breeze away": 2, "Breeze mild": 3, "Breezeless": 4}, "mdi:weather-windy"),
    "breeze_away_direction": (0x0058, {"Off": 0, "Up": 2, "Down": 3}, "mdi:arrow-up-down-bold"),
    "cascade_mode": (0x0059, {"Off": 0, "Up": 1, "Down": 2}, "mdi:rotate-360"),
}

# Property numbers: key -> (PropertyId, min, max, step, icon)
PROPERTY_NUMBERS = {
    "fresh_air_fan_speed": (0x004B, 0, 100, 1, "mdi:fan-plus"),
}

AUX_MODE_OPTIONS = ["Off", "Aux Heat", "Aux Only"]

def diagnostic_sensor_schema(unit, device_class, decimals):
    kwargs = {} if device_class is None else {"device_class": device_class}
    if unit == "rpm":
        kwargs["icon"] = "mdi:fan"
    return sensor.sensor_schema(
        unit_of_measurement=unit, accuracy_decimals=decimals,
        state_class=STATE_CLASS_MEASUREMENT, entity_category="diagnostic", **kwargs,
    )

CONFIG_SCHEMA = cv.All(
    climate.climate_schema(AirConditioner)
    .extend(
        {
            cv.Optional(CONF_PERIOD, default="1s"): cv.time_period,
            cv.Optional(CONF_TIMEOUT, default="2s"): cv.time_period,
            cv.Optional(CONF_NUM_ATTEMPTS, default=3): cv.int_range(min=1, max=5),
            cv.OnlyWith(CONF_TRANSMITTER_ID, "remote_transmitter"): cv.use_id(
                remote_transmitter.RemoteTransmitterComponent
            ),
            cv.Optional(CONF_BEEPER, default=False): cv.boolean,
            cv.Optional(CONF_AUTOCONF, default=True): cv.boolean,
            # LENIENT_BCD decodes like msmart-ng / midea_ac (10*hi+lo per byte, no digit check).
            cv.Optional(CONF_POWER_FORMAT, default="BCD"): cv.one_of("BCD", "BINARY", "LENIENT_BCD", upper=True),
            # Defaults to power_format; set it for units with BCD energy and binary power.
            cv.Optional(CONF_ENERGY_FORMAT): cv.one_of("BCD", "BINARY", "LENIENT_BCD", upper=True),
            cv.Optional(CONF_CAPABILITY_GATING, default=True): cv.boolean,
            cv.Optional(CONF_PROPERTY_INTERVAL, default="15s"): cv.positive_time_period_milliseconds,
            cv.Optional(CONF_LIBRARY_SOURCE, default=DEFAULT_LIBRARY_SOURCE): cv.string_strict,
            cv.Optional(CONF_ERROR_CODE): sensor.sensor_schema(
                icon="mdi:alert-circle-outline", accuracy_decimals=0, entity_category="diagnostic",
            ),
            cv.Optional(CONF_CURRENT_ENERGY): sensor.sensor_schema(
                unit_of_measurement=UNIT_KILOWATT_HOURS, accuracy_decimals=2,
                device_class=DEVICE_CLASS_ENERGY, state_class=STATE_CLASS_TOTAL,
            ),
            cv.Optional("error"): binary_sensor.binary_sensor_schema(
                device_class="problem", entity_category="diagnostic"
            ),
            cv.Optional("filter_alert"): binary_sensor.binary_sensor_schema(
                device_class="problem", icon="mdi:air-filter"
            ),
            cv.Optional("aux_heat_active"): binary_sensor.binary_sensor_schema(
                device_class="heat", entity_category="diagnostic"
            ),
            cv.Optional("follow_me_active"): binary_sensor.binary_sensor_schema(
                icon="mdi:thermometer-check", entity_category="diagnostic"
            ),
            # Raw C0 byte 1 bit 7 (juchong/MideaUART); see README for its model-specific meaning.
            cv.Optional("appliance_error"): binary_sensor.binary_sensor_schema(
                device_class="problem", entity_category="diagnostic"
            ),
            # Read-only extended status (midea-local XC0MessageBody).
            cv.Optional("natural_wind"): binary_sensor.binary_sensor_schema(
                icon="mdi:weather-windy", entity_category="diagnostic"),
            cv.Optional("smart_eye"): binary_sensor.binary_sensor_schema(
                icon="mdi:eye", entity_category="diagnostic"),
            cv.Optional("comfort_mode"): binary_sensor.binary_sensor_schema(
                icon="mdi:sofa", entity_category="diagnostic"),
            cv.Optional("pmv"): sensor.sensor_schema(
                icon="mdi:human-handsup", accuracy_decimals=1,
                state_class=STATE_CLASS_MEASUREMENT, entity_category="diagnostic"),
            # Unverified text for the numeric error code; always includes the raw number.
            cv.Optional("error_description"): text_sensor.text_sensor_schema(
                icon="mdi:alert-circle-outline", entity_category="diagnostic"),
            # Experimental: serial number via frame type 0x07 (as the Wi-Fi dongle queries it).
            cv.Optional("serial_number"): text_sensor.text_sensor_schema(
                icon="mdi:barcode", entity_category="diagnostic"),
            # UART link health (dongle <-> appliance), published every 30 s.
            cv.Optional("uart_timeouts"): sensor.sensor_schema(
                icon="mdi:timer-alert-outline", accuracy_decimals=0,
                state_class=STATE_CLASS_TOTAL_INCREASING, entity_category="diagnostic"),
            cv.Optional("uart_failed_requests"): sensor.sensor_schema(
                icon="mdi:lan-disconnect", accuracy_decimals=0,
                state_class=STATE_CLASS_TOTAL_INCREASING, entity_category="diagnostic"),
            cv.Optional("last_status_age"): sensor.sensor_schema(
                unit_of_measurement="s", icon="mdi:timer-sand", accuracy_decimals=0,
                device_class="duration", state_class=STATE_CLASS_MEASUREMENT, entity_category="diagnostic"),
            # Short list of the features in the 0xB5 capabilities report.
            cv.Optional("capabilities"): text_sensor.text_sensor_schema(
                icon="mdi:format-list-checks", entity_category="diagnostic"),
            **{cv.Optional(key): binary_sensor.binary_sensor_schema(
                entity_category="diagnostic", **({"device_class": dc} if dc else {}))
               for key, dc in DIAGNOSTIC_BINARY_SENSORS.items()},
            **{cv.Optional(key): switch.switch_schema(PropertySwitch, icon=icon, default_restore_mode="DISABLED")
               for key, (_, icon) in PROPERTY_SWITCHES.items()},
            **{cv.Optional(key): switch.switch_schema(StatusSwitch, icon=icon, default_restore_mode="DISABLED")
               for key, (_, icon) in STATUS_SWITCHES.items()},
            **{cv.Optional(key): select.select_schema(PropertySelect, icon=icon)
               for key, (_, _o, icon) in PROPERTY_SELECTS.items()},
            **{cv.Optional(key): number.number_schema(PropertyNumber, icon=icon, unit_of_measurement=UNIT_PERCENT)
               for key, (_, _mn, _mx, _st, icon) in PROPERTY_NUMBERS.items()},
            # Same key and options as esphome/esphome#22837 (aux_heat_mode select).
            cv.Optional("aux_heat_mode"): select.select_schema(AuxModeSelect, icon="mdi:heating-coil"),
            cv.Optional("fan_speed"): number.number_schema(
                FanSpeedNumber, icon="mdi:fan", unit_of_measurement=UNIT_PERCENT
            ),
            cv.Optional(CONF_DISPLAY_CONTROL, default="AUTO"): validate_display_control,
            cv.Optional(CONF_SUPPORTED_MODES): cv.ensure_list(validate_modes),
            cv.Optional(CONF_SUPPORTED_SWING_MODES): cv.ensure_list(
                validate_swing_modes
            ),
            cv.Optional(CONF_SUPPORTED_PRESETS): cv.ensure_list(validate_presets),
            cv.Optional(CONF_CUSTOM_PRESETS): cv.ensure_list(validate_custom_presets),
            cv.Optional(CONF_CUSTOM_FAN_MODES): cv.ensure_list(
                validate_custom_fan_modes
            ),
            cv.Optional(CONF_OUTDOOR_TEMPERATURE): sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                icon=ICON_THERMOMETER,
                accuracy_decimals=0,
                device_class=DEVICE_CLASS_TEMPERATURE,
                state_class=STATE_CLASS_MEASUREMENT,
            ),
            cv.Optional(CONF_COMPRESSOR_POWER): sensor.sensor_schema(
                unit_of_measurement=UNIT_WATT,
                accuracy_decimals=0,
                device_class=DEVICE_CLASS_POWER,
                state_class=STATE_CLASS_MEASUREMENT,
            ),
            cv.Optional(CONF_TOTAL_ENERGY): sensor.sensor_schema(
                unit_of_measurement=UNIT_KILOWATT_HOURS,
                accuracy_decimals=2,
                device_class=DEVICE_CLASS_ENERGY,
                state_class=STATE_CLASS_TOTAL_INCREASING,
            ),
            cv.Optional(CONF_POWER_USAGE): sensor.sensor_schema(
                unit_of_measurement=UNIT_WATT,
                icon=ICON_POWER,
                accuracy_decimals=0,
                device_class=DEVICE_CLASS_POWER,
                state_class=STATE_CLASS_MEASUREMENT,
            ),
            **{cv.Optional(key): diagnostic_sensor_schema(*spec) for key, spec in DIAGNOSTIC_SENSORS.items()},
            cv.Optional("compressor_running"): binary_sensor.binary_sensor_schema(
                device_class="running", entity_category="diagnostic"
            ),
            cv.Optional(CONF_HUMIDITY_SETPOINT): sensor.sensor_schema(
                unit_of_measurement=UNIT_PERCENT,
                icon=ICON_WATER_PERCENT,
                accuracy_decimals=0,
                device_class=DEVICE_CLASS_HUMIDITY,
                state_class=STATE_CLASS_MEASUREMENT,
            ),
        }
    )
    .extend(uart.UART_DEVICE_SCHEMA)
    .extend(cv.COMPONENT_SCHEMA),
    validate_display_control_with_transmitter,
    cv.only_on(
        [
            PLATFORM_ESP32,
            PLATFORM_ESP8266,
        ]
    ),
)

MIDEA_ACTION_BASE_SCHEMA = cv.Schema(
    {
        cv.GenerateID(CONF_ID): cv.use_id(AirConditioner),
    }
)

# FollowMe action
MIDEA_FOLLOW_ME_SCHEMA = cv.Schema(
    {
        cv.Required(CONF_TEMPERATURE): cv.templatable(cv.temperature),
        cv.Optional(CONF_USE_FAHRENHEIT, default=False): cv.templatable(cv.boolean),
        cv.Optional(CONF_BEEPER, default=False): cv.templatable(cv.boolean),
    }
)


automation.register_apply_action(
    "midea_ac.follow_me",
    templatize(MIDEA_FOLLOW_ME_SCHEMA).extend(MIDEA_ACTION_BASE_SCHEMA),
    automation.ApplyCall(
        "do_follow_me({}, {}, {})",
        (
            (CONF_TEMPERATURE, cg.float_),
            (CONF_USE_FAHRENHEIT, cg.bool_),
            (CONF_BEEPER, cg.bool_),
        ),
    ),
)

automation.register_apply_action(
    "midea_ac.follow_me_uart",
    cv.Schema({cv.Required(CONF_TEMPERATURE): cv.templatable(cv.temperature)}).extend(MIDEA_ACTION_BASE_SCHEMA),
    automation.ApplyCall("report_follow_me_uart({})", ((CONF_TEMPERATURE, cg.float_),)),
)

automation.register_apply_action(
    "midea_ac.query_diagnostic_group",
    cv.Schema({cv.Required("group"): cv.one_of(0, 1, 2, 3, 5, 11, int=True)}).extend(MIDEA_ACTION_BASE_SCHEMA),
    automation.ApplyCall("probe_diagnostic_group({})", (("group", cg.uint8),)),
)

for _name, _call in (
    ("midea_ac.display_toggle", "do_display_toggle()"),
    ("midea_ac.swing_step", "do_swing_step()"),
    ("midea_ac.beeper_on", "do_beeper_on()"),
    ("midea_ac.beeper_off", "do_beeper_off()"),
    ("midea_ac.power_on", "do_power_on()"),
    ("midea_ac.power_off", "do_power_off()"),
    ("midea_ac.power_toggle", "do_power_toggle()"),
):
    automation.register_apply_action(
        _name, MIDEA_ACTION_BASE_SCHEMA, automation.ApplyCall(_call)
    )


FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "midea", baud_rate=9600, require_rx=True, require_tx=True
)


async def to_code(config):
    var = await climate.new_climate(config)
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    cg.add(var.set_period(config[CONF_PERIOD].total_milliseconds))
    cg.add(var.set_response_timeout(config[CONF_TIMEOUT].total_milliseconds))
    cg.add(var.set_request_attempts(config[CONF_NUM_ATTEMPTS]))
    if CONF_TRANSMITTER_ID in config:
        remote_base.request_protocol("midea")  # ir_transmitter.h uses it from C++
        cg.add_define("USE_REMOTE_TRANSMITTER")
        await cg.add_variable(var.set_transmitter, config[CONF_TRANSMITTER_ID])
    cg.add(var.set_beeper_feedback(config[CONF_BEEPER]))
    cg.add(var.set_autoconf(config[CONF_AUTOCONF]))
    cg.add(var.set_binary_power_format(config[CONF_POWER_FORMAT] == "BINARY"))
    if config[CONF_POWER_FORMAT] == "LENIENT_BCD":
        cg.add(var.set_lenient_power_format())
    energy_format = config.get(CONF_ENERGY_FORMAT, config[CONF_POWER_FORMAT])
    cg.add(var.set_binary_energy_format(energy_format == "BINARY"))
    if energy_format == "LENIENT_BCD":
        cg.add(var.set_lenient_energy_format())
    cg.add(var.set_capability_gating(config[CONF_CAPABILITY_GATING]))
    cg.add(var.set_property_interval(config[CONF_PROPERTY_INTERVAL].total_milliseconds))
    cg.add(var.set_display_control(config[CONF_DISPLAY_CONTROL]))
    cg.add_optional(var.set_supported_modes, config.get(CONF_SUPPORTED_MODES))
    if CONF_SUPPORTED_SWING_MODES in config:
        cg.add(var.set_supported_swing_modes(config[CONF_SUPPORTED_SWING_MODES]))
    cg.add_optional(var.set_supported_presets, config.get(CONF_SUPPORTED_PRESETS))
    climate.set_custom_presets(var, config.get(CONF_CUSTOM_PRESETS, []))
    climate.set_custom_fan_modes(var, config.get(CONF_CUSTOM_FAN_MODES, []))
    sensors = sensor.sub_sensors(config)
    await sensors(CONF_OUTDOOR_TEMPERATURE, var.set_outdoor_temperature_sensor)
    await sensors(CONF_POWER_USAGE, var.set_power_sensor)
    await sensors(CONF_COMPRESSOR_POWER, var.set_compressor_power_sensor)
    await sensors(CONF_TOTAL_ENERGY, var.set_total_energy_sensor)
    await sensors(CONF_HUMIDITY_SETPOINT, var.set_humidity_setpoint_sensor)
    await sensors(CONF_ERROR_CODE, var.set_error_code_sensor)
    await sensors(CONF_CURRENT_ENERGY, var.set_current_energy_sensor)
    await sensors("pmv", var.set_pmv_sensor)
    await sensors("uart_timeouts", var.set_uart_timeouts_sensor)
    await sensors("uart_failed_requests", var.set_uart_failed_requests_sensor)
    await sensors("last_status_age", var.set_last_status_age_sensor)
    for key, setter in (("error_description", var.set_error_description_text_sensor),
                        ("serial_number", var.set_serial_number_text_sensor),
                        ("capabilities", var.set_capabilities_text_sensor)):
        if key in config:
            cg.add(setter(await text_sensor.new_text_sensor(config[key])))
    for key in DIAGNOSTIC_SENSORS:
        if key in config:
            field = cg.RawExpression(f"dudanov::midea::ac::{DIAGNOSTIC_FIELDS[key]}")
            cg.add(var.set_diagnostic_sensor(field, await sensor.new_sensor(config[key])))
    for key in DIAGNOSTIC_BINARY_SENSORS:
        if key in config:
            field = cg.RawExpression(f"dudanov::midea::ac::{DIAGNOSTIC_FIELDS[key]}")
            cg.add(var.set_diagnostic_binary_sensor(field, await binary_sensor.new_binary_sensor(config[key])))
    for key, setter in (("error", var.set_error_binary_sensor),
                        ("filter_alert", var.set_filter_alert_binary_sensor),
                        ("aux_heat_active", var.set_aux_heat_active_binary_sensor),
                        ("follow_me_active", var.set_follow_me_active_binary_sensor),
                        ("appliance_error", var.set_appliance_error_binary_sensor),
                        ("natural_wind", var.set_natural_wind_binary_sensor),
                        ("smart_eye", var.set_smart_eye_binary_sensor),
                        ("comfort_mode", var.set_comfort_mode_binary_sensor)):
        if key in config:
            cg.add(setter(await binary_sensor.new_binary_sensor(config[key])))
    for key, (prop_id, _) in PROPERTY_SWITCHES.items():
        if key in config:
            sw = await switch.new_switch(config[key], var, prop_id)
            cg.add(var.add_property_switch(sw, prop_id))
    for key, (flag, _) in STATUS_SWITCHES.items():
        if key in config:
            sw = await switch.new_switch(config[key], var, getattr(StatusFlag, flag))
            cg.add(var.set_status_switch(getattr(StatusFlag, flag), sw))
    for key, (prop_id, options, _) in PROPERTY_SELECTS.items():
        if key in config:
            values = cg.RawExpression("std::vector<uint8_t>{" + ", ".join(str(v) for v in options.values()) + "}")
            sel = await select.new_select(config[key], var, prop_id, values, options=list(options.keys()))
            cg.add(var.add_property_select(sel, prop_id))
    for key, (prop_id, min_value, max_value, step, _) in PROPERTY_NUMBERS.items():
        if key in config:
            num = await number.new_number(config[key], var, prop_id,
                                          min_value=min_value, max_value=max_value, step=step)
            cg.add(var.add_property_number(num, prop_id))
    if "aux_heat_mode" in config:
        sel = await select.new_select(config["aux_heat_mode"], var, options=AUX_MODE_OPTIONS)
        cg.add(var.set_aux_mode_select(sel))
    if "fan_speed" in config:
        num = await number.new_number(config["fan_speed"], var, min_value=1, max_value=100, step=1)
        cg.add(var.set_fan_speed_number(num))
    if "compressor_running" in config:
        cg.add(var.set_compressor_running_binary_sensor(
            await binary_sensor.new_binary_sensor(config["compressor_running"])
        ))
    # MideaUART uses the Arduino WiFi API for the network-notify frame
    # (WiFi auto-enables Network via dependency mapping). On ESP-IDF the
    # library talks to esp_wifi directly, so no library entry is needed.
    if CORE.is_esp32 and CORE.using_arduino:
        cg.add_library("WiFi", None)
    # Library source: this repository by default. Override with library_source, e.g. a
    # "file:///path/to/checkout" for local builds or a git URL with "#<commit>".
    cg.add_library(name="MideaUART", version=None, repository=config[CONF_LIBRARY_SOURCE])
