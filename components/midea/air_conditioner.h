#pragma once

#if (defined(USE_ARDUINO) && !defined(USE_RP2) && !defined(USE_LIBRETINY)) || defined(USE_ESP_IDF)

// MideaUART
#include <Appliance/AirConditioner/AirConditioner.h>

#include "appliance_base.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#ifdef USE_SWITCH
#include "esphome/components/switch/switch.h"
#endif
#ifdef USE_SELECT
#include "esphome/components/select/select.h"
#endif
#ifdef USE_NUMBER
#include "esphome/components/number/number.h"
#endif
#ifdef USE_TEXT_SENSOR
#include "esphome/components/text_sensor/text_sensor.h"
#endif
#include <vector>

namespace esphome::midea::ac {

using sensor::Sensor;
using climate::ClimateCall;
using climate::ClimatePreset;
using climate::ClimateTraits;
using climate::ClimateMode;
using climate::ClimateSwingMode;
using climate::ClimateFanMode;
using climate::ClimateModeMask;
using climate::ClimateSwingModeMask;
using climate::ClimatePresetMask;

// How the display toggle reaches the appliance; the AUTO rules are in do_display_toggle()
enum class DisplayControl : uint8_t {
  DISPLAY_CONTROL_UART,  // always the UART request
  DISPLAY_CONTROL_AUTO,  // UART when the appliance reports it or no transmitter is built in, else IR
  DISPLAY_CONTROL_IR,    // always the IR remote, needs a transmitter
};

class AirConditioner;

/// Status-frame flags that a switch can write (msmart-ng SetStateCommand bytes 9 and 10).
enum class StatusFlag : uint8_t { PURIFIER, AUX_HEAT, FAHRENHEIT };
static constexpr uint8_t STATUS_FLAG_COUNT = 3;

#ifdef USE_SWITCH
/// Switch backed by a new-protocol property (0xB0/0xB1), e.g. out_silent, self_clean, ieco.
class PropertySwitch : public switch_::Switch {
 public:
  PropertySwitch(AirConditioner *parent, uint16_t id) : parent_(parent), id_(id) {}
 protected:
  void write_state(bool state) override;
  AirConditioner *parent_;
  uint16_t id_;
};

/// Switch backed by a status-frame flag (purifier, aux heat).
class StatusSwitch : public switch_::Switch {
 public:
  StatusSwitch(AirConditioner *parent, StatusFlag flag) : parent_(parent), flag_(flag) {}
 protected:
  void write_state(bool state) override;
  AirConditioner *parent_;
  StatusFlag flag_;
};
#endif

#ifdef USE_SELECT
/// Select backed by a property; option i maps to values_[i] (rate select, swing angles, breeze mode).
class PropertySelect : public select::Select {
 public:
  PropertySelect(AirConditioner *parent, uint16_t id, std::vector<uint8_t> values)
      : parent_(parent), id_(id), values_(std::move(values)) {}
  void publish_value(int value);
 protected:
  void control(size_t index) override;
  AirConditioner *parent_;
  uint16_t id_;
  std::vector<uint8_t> values_;
};

/// Aux heating mode select (status frame): Off / Aux heat / Aux only (msmart-ng AuxHeatMode).
class AuxModeSelect : public select::Select {
 public:
  explicit AuxModeSelect(AirConditioner *parent) : parent_(parent) {}
 protected:
  void control(size_t index) override;
  AirConditioner *parent_;
};
#endif

#ifdef USE_NUMBER
/// Number backed by a property, e.g. fresh air fan speed 0..100 % (0x004B).
class PropertyNumber : public number::Number {
 public:
  PropertyNumber(AirConditioner *parent, uint16_t id) : parent_(parent), id_(id) {}
 protected:
  void control(float value) override;
  AirConditioner *parent_;
  uint16_t id_;
};

/// Custom fan speed 1..100 % (status byte 3), only when the appliance reports custom fan speed.
class FanSpeedNumber : public number::Number {
 public:
  explicit FanSpeedNumber(AirConditioner *parent) : parent_(parent) {}
 protected:
  void control(float value) override;
  AirConditioner *parent_;
};
#endif

class AirConditioner final : public ApplianceBase<dudanov::midea::ac::AirConditioner>, public climate::Climate {
  SUB_SENSOR(outdoor_temperature)
  SUB_SENSOR(humidity_setpoint)
  SUB_SENSOR(power)
  SUB_SENSOR(error_code)
  SUB_SENSOR(current_energy)
  SUB_BINARY_SENSOR(compressor_running)
  SUB_BINARY_SENSOR(error)
  SUB_BINARY_SENSOR(filter_alert)
  SUB_BINARY_SENSOR(aux_heat_active)
  SUB_BINARY_SENSOR(follow_me_active)
  SUB_BINARY_SENSOR(appliance_error)
  SUB_BINARY_SENSOR(natural_wind)
  SUB_BINARY_SENSOR(smart_eye)
  SUB_BINARY_SENSOR(comfort_mode)
  SUB_SENSOR(pmv)
  SUB_SENSOR(uart_timeouts)
  SUB_SENSOR(uart_failed_requests)
  SUB_SENSOR(last_status_age)

 public:
  void setup() override;
  void dump_config() override;
  void set_binary_power_format(bool binary) {
    this->base_.setPowerFormat(binary ? dudanov::midea::ac::POWER_FORMAT_BINARY : dudanov::midea::ac::POWER_FORMAT_BCD);
  }
  void set_compressor_frequency_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::COMPRESSOR_FREQUENCY] = sensor; }
  void set_target_compressor_frequency_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::TARGET_COMPRESSOR_FREQUENCY] = sensor; }
  void set_compressor_current_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::COMPRESSOR_CURRENT] = sensor; }
  void set_compressor_voltage_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::COMPRESSOR_VOLTAGE] = sensor; }
  void set_indoor_ambient_temperature_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::INDOOR_AMBIENT_TEMPERATURE] = sensor; }
  void set_indoor_coil_temperature_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::INDOOR_COIL_TEMPERATURE] = sensor; }
  void set_outdoor_coil_temperature_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::OUTDOOR_COIL_TEMPERATURE] = sensor; }
  void set_outdoor_ambient_temperature_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::OUTDOOR_AMBIENT_TEMPERATURE] = sensor; }
  void set_discharge_temperature_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::DISCHARGE_TEMPERATURE] = sensor; }
  void set_target_indoor_fan_speed_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::TARGET_INDOOR_FAN_SPEED] = sensor; }
  void set_indoor_fan_speed_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::INDOOR_FAN_SPEED] = sensor; }
  void set_outdoor_fan_speed_sensor(Sensor *sensor) { this->diagnostic_sensors_[dudanov::midea::ac::OUTDOOR_FAN_SPEED] = sensor; }
  void set_diagnostic_sensor(uint8_t field, Sensor *sensor) { this->diagnostic_sensors_[field] = sensor; }
  void set_diagnostic_binary_sensor(uint8_t field, binary_sensor::BinarySensor *sensor) {
    this->diagnostic_binary_sensors_[field] = sensor;
  }
  void set_capability_gating(bool value) { this->capability_gating_ = value; }
  void set_property_interval(uint32_t ms) { this->property_interval_ = ms; }
  void set_lenient_energy_format() { this->base_.setEnergyFormat(dudanov::midea::ac::POWER_FORMAT_LENIENT_BCD); }
  void set_lenient_power_format() { this->base_.setPowerFormat(dudanov::midea::ac::POWER_FORMAT_LENIENT_BCD); }
#ifdef USE_SWITCH
  void add_property_switch(PropertySwitch *sw, uint16_t id) { this->bindings_.push_back({id, sw, nullptr}); }
  void set_status_switch(StatusFlag flag, StatusSwitch *sw) { this->status_switches_[static_cast<uint8_t>(flag)] = sw; }
#endif
#ifdef USE_SELECT
  void add_property_select(PropertySelect *sel, uint16_t id) { this->bindings_.push_back({id, nullptr, sel}); }
  void set_aux_mode_select(AuxModeSelect *sel) { this->aux_mode_select_ = sel; }
#endif
#ifdef USE_NUMBER
  void set_fan_speed_number(FanSpeedNumber *number) { this->fan_speed_number_ = number; }
  void add_property_number(PropertyNumber *num, uint16_t id) { this->bindings_.push_back({id, nullptr, nullptr, num}); }
#endif
  /// Called by property entities. Refused (and logged) when B5 does not report the feature.
  void write_property(uint16_t id, int value);
  void write_status_flag(StatusFlag flag, bool state);
  void write_fan_speed(float percent);
  void write_aux_mode(uint8_t mode);
#ifdef USE_TEXT_SENSOR
  void set_error_description_text_sensor(text_sensor::TextSensor *s) { this->error_description_text_sensor_ = s; }
  void set_serial_number_text_sensor(text_sensor::TextSensor *s) { this->serial_number_text_sensor_ = s; }
  void set_capabilities_text_sensor(text_sensor::TextSensor *s) { this->capabilities_text_sensor_ = s; }
#endif
  bool property_supported(uint16_t id) const;
  void probe_diagnostic_group(uint8_t group);
  void report_follow_me_uart(float temperature) { this->base_.setFollowMeTemp(temperature); }
  void set_compressor_power_sensor(Sensor *sensor) { this->compressor_power_sensor_ = sensor; }
  void set_binary_energy_format(bool binary) {
    this->base_.setEnergyFormat(binary ? dudanov::midea::ac::POWER_FORMAT_BINARY : dudanov::midea::ac::POWER_FORMAT_BCD);
  }
  void set_total_energy_sensor(Sensor *sensor) { this->total_energy_sensor_ = sensor; }
  void set_display_control(DisplayControl control) { this->display_control_ = control; }
  void on_status_change() override;

  /* ############### */
  /* ### ACTIONS ### */
  /* ############### */

  void do_follow_me(float temperature, bool use_fahrenheit, bool beeper = false);
  void do_display_toggle();
  void do_swing_step();
  void do_beeper_on() { this->set_beeper_feedback(true); }
  void do_beeper_off() { this->set_beeper_feedback(false); }
  void do_power_on() { this->base_.setPowerState(true); }
  void do_power_off() { this->base_.setPowerState(false); }
  void do_power_toggle() { this->base_.setPowerState(this->mode == ClimateMode::CLIMATE_MODE_OFF); }
  void set_supported_modes(ClimateModeMask modes) { this->supported_modes_ = modes; }
  void set_supported_swing_modes(ClimateSwingModeMask modes) { this->supported_swing_modes_ = modes; }
  void set_supported_presets(ClimatePresetMask presets) { this->supported_presets_ = presets; }

 protected:
  void poll_compressor_power_();
  void publish_link_health_();
  void poll_diagnostics_();
  bool has_diagnostic_group_(uint8_t group) const;
  void publish_diagnostics_(uint8_t group, const dudanov::midea::ac::DiagnosticReadings &readings);
  Sensor *diagnostic_sensors_[dudanov::midea::ac::DIAGNOSTIC_FIELD_COUNT]{};
  binary_sensor::BinarySensor *diagnostic_binary_sensors_[dudanov::midea::ac::DIAGNOSTIC_FIELD_COUNT]{};
  uint8_t diagnostic_index_{0};
  uint8_t diagnostic_failures_[dudanov::midea::ac::DIAGNOSTIC_GROUP_COUNT]{};
  uint32_t diagnostic_cooldown_[dudanov::midea::ac::DIAGNOSTIC_GROUP_COUNT]{};
  bool diagnostic_paused_[dudanov::midea::ac::DIAGNOSTIC_GROUP_COUNT]{};
  // Properties
  struct Binding {
    uint16_t id;
    void *sw;   // PropertySwitch * (only when USE_SWITCH)
    void *sel;  // PropertySelect * (only when USE_SELECT)
    void *num{nullptr};  // PropertyNumber * (only when USE_NUMBER)
    int pending{INT32_MIN};
    uint8_t failures{0};
  };
  std::vector<Binding> bindings_;
  size_t binding_index_{0};
  bool capability_gating_{true};
  uint32_t property_interval_{15000};
  void poll_properties_();
  void publish_property_(Binding &binding, const dudanov::midea::ac::PropertyEntry &entry);
#ifdef USE_SWITCH
  StatusSwitch *status_switches_[STATUS_FLAG_COUNT]{};
#endif
#ifdef USE_SELECT
  AuxModeSelect *aux_mode_select_{nullptr};
  int8_t aux_mode_published_{-1};
#endif
#ifdef USE_NUMBER
  FanSpeedNumber *fan_speed_number_{nullptr};
#endif
#ifdef USE_TEXT_SENSOR
  text_sensor::TextSensor *error_description_text_sensor_{nullptr};
  text_sensor::TextSensor *serial_number_text_sensor_{nullptr};
  text_sensor::TextSensor *capabilities_text_sensor_{nullptr};
  int error_description_code_{-2};
  bool capabilities_published_{false};
  uint8_t serial_attempts_{0};
  void query_serial_number_();
#endif
  Sensor *compressor_power_sensor_{nullptr};
  Sensor *total_energy_sensor_{nullptr};
  uint8_t compressor_power_failures_{0};
  bool compressor_power_cooldown_{false};
  void control(const ClimateCall &call) override;
  ClimateTraits traits() override;
  ClimateModeMask supported_modes_{};
  ClimateSwingModeMask supported_swing_modes_{};
  ClimatePresetMask supported_presets_{};
  bool frost_protection_set_{false};
  DisplayControl display_control_{DisplayControl::DISPLAY_CONTROL_AUTO};
};

}  // namespace esphome::midea::ac

#endif  // USE_ARDUINO || USE_ESP_IDF
