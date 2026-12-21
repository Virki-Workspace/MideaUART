#if (defined(USE_ARDUINO) && !defined(USE_RP2) && !defined(USE_LIBRETINY)) || defined(USE_ESP_IDF)

#include "esphome/core/helpers.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "air_conditioner.h"
#include "ac_adapter.h"
#include <cmath>
#include <cstdint>

namespace esphome::midea::ac {

void AirConditioner::setup() {
  ApplianceBase<dudanov::midea::ac::AirConditioner>::setup();
  if (this->compressor_power_sensor_ != nullptr)
    this->set_timeout("compressor_power_start", 60000, [this]() { this->poll_compressor_power_(); });
  bool any_group = false;
  for (uint8_t i = 0; i < dudanov::midea::ac::DIAGNOSTIC_GROUP_COUNT; ++i)
    any_group |= this->has_diagnostic_group_(dudanov::midea::ac::DIAGNOSTIC_GROUPS[i]);
  if (any_group)
    this->set_timeout("diagnostic_poll", 65000, [this]() { this->poll_diagnostics_(); });
  if (!this->bindings_.empty())
    this->set_timeout("property_poll", 70000, [this]() { this->poll_properties_(); });
#ifdef USE_TEXT_SENSOR
  if (this->serial_number_text_sensor_ != nullptr)
    this->set_timeout("serial_number", 75000, [this]() { this->query_serial_number_(); });
#endif
  if (this->uart_timeouts_sensor_ != nullptr || this->uart_failed_requests_sensor_ != nullptr ||
      this->last_status_age_sensor_ != nullptr)
    this->set_interval("link_health", 30000, [this]() { this->publish_link_health_(); });
}

void AirConditioner::publish_link_health_() {
  if (this->uart_timeouts_sensor_ != nullptr)
    this->uart_timeouts_sensor_->publish_state(static_cast<float>(this->base_.getResponseTimeouts()));
  if (this->uart_failed_requests_sensor_ != nullptr)
    this->uart_failed_requests_sensor_->publish_state(static_cast<float>(this->base_.getFailedRequests()));
  if (this->last_status_age_sensor_ != nullptr) {
    const uint32_t last = this->base_.getLastStatusMillis();
    this->last_status_age_sensor_->publish_state(
        last == 0 ? NAN : static_cast<float>(static_cast<uint32_t>(millis() - last)) / 1000.0f);
  }
}

#ifdef USE_TEXT_SENSOR
void AirConditioner::query_serial_number_() {
  // At most three attempts, five minutes apart; units that do not answer cost three requests per boot.
  if (++this->serial_attempts_ > 3)
    return;
  const bool queued = this->base_.requestSerialNumber(
      [this](const std::string &sn) {
        this->serial_number_text_sensor_->publish_state(sn);
      },
      [this]() {
        ESP_LOGD(Constants::TAG, "No serial number reply (attempt %u)", static_cast<unsigned>(this->serial_attempts_));
        this->set_timeout("serial_number", 300000, [this]() { this->query_serial_number_(); });
      });
  if (!queued)
    this->set_timeout("serial_number", 10000, [this]() { this->query_serial_number_(); });
}
#endif

bool AirConditioner::has_diagnostic_group_(uint8_t group) const {
  if (group == 1 && this->compressor_running_binary_sensor_ != nullptr)
    return true;
  for (uint8_t i = 0; i < dudanov::midea::ac::DIAGNOSTIC_FIELD_COUNT; ++i) {
    if ((this->diagnostic_sensors_[i] != nullptr || this->diagnostic_binary_sensors_[i] != nullptr) &&
        dudanov::midea::ac::diagnosticGroup(static_cast<dudanov::midea::ac::DiagnosticField>(i)) == group)
      return true;
  }
  return false;
}

void AirConditioner::publish_diagnostics_(uint8_t group, const dudanov::midea::ac::DiagnosticReadings &readings) {
  if (group == 1 && this->compressor_running_binary_sensor_ != nullptr) {
    const float frequency = readings.values[dudanov::midea::ac::COMPRESSOR_FREQUENCY];
    if (std::isfinite(frequency))
      this->compressor_running_binary_sensor_->publish_state(frequency > 0);
    else
      this->compressor_running_binary_sensor_->invalidate_state();
  }
  for (uint8_t i = 0; i < dudanov::midea::ac::DIAGNOSTIC_FIELD_COUNT; ++i) {
    if (this->diagnostic_sensors_[i] != nullptr &&
        dudanov::midea::ac::diagnosticGroup(static_cast<dudanov::midea::ac::DiagnosticField>(i)) == group)
      this->diagnostic_sensors_[i]->publish_state(readings.values[i]);
    auto *bs = this->diagnostic_binary_sensors_[i];
    if (bs != nullptr &&
        dudanov::midea::ac::diagnosticGroup(static_cast<dudanov::midea::ac::DiagnosticField>(i)) == group) {
      if (std::isfinite(readings.values[i]))
        bs->publish_state(readings.values[i] != 0.0f);
      else
        bs->invalidate_state();
    }
  }
}

void AirConditioner::poll_diagnostics_() {
  using dudanov::midea::ac::DiagnosticReadings;
  this->set_timeout("diagnostic_poll", 10000, [this]() { this->poll_diagnostics_(); });
  static const char *const stale_names[] = {"diag_stale_1", "diag_stale_2", "diag_stale_3",
                                             "diag_stale_0", "diag_stale_5", "diag_stale_11"};
  static_assert(sizeof(stale_names) / sizeof(stale_names[0]) == dudanov::midea::ac::DIAGNOSTIC_GROUP_COUNT,
                "one stale timer name per diagnostic group");
  for (uint8_t count = 0; count < dudanov::midea::ac::DIAGNOSTIC_GROUP_COUNT; ++count) {
    const uint8_t index = this->diagnostic_index_;
    this->diagnostic_index_ = (index + 1) % dudanov::midea::ac::DIAGNOSTIC_GROUP_COUNT;
    const uint8_t group = dudanov::midea::ac::DIAGNOSTIC_GROUPS[index];
    if (!this->has_diagnostic_group_(group))
      continue;
    if (this->diagnostic_paused_[index]) {
      if (static_cast<uint32_t>(millis() - this->diagnostic_cooldown_[index]) < 300000)
        continue;
      this->diagnostic_paused_[index] = false;
      this->diagnostic_failures_[index] = 0;
    }
    const char *stale_name = stale_names[index];
    this->base_.requestDiagnosticGroup(
        group, nullptr,
        [this, group, index, stale_name]() {
          this->cancel_timeout(stale_name);
          this->publish_diagnostics_(group, DiagnosticReadings{});
          if (++this->diagnostic_failures_[index] >= 3) {
            this->diagnostic_paused_[index] = true;
            this->diagnostic_cooldown_[index] = millis();
            ESP_LOGW(Constants::TAG, "Diagnostic group %u failed three times; pausing for five minutes",
                     static_cast<unsigned>(group));
          }
        },
        [this, group, index, stale_name](const DiagnosticReadings &readings) {
          this->diagnostic_failures_[index] = 0;
          this->publish_diagnostics_(group, readings);
          this->set_timeout(stale_name, 120000, [this, group]() {
            this->publish_diagnostics_(group, DiagnosticReadings{});
          });
        });
    // At most one extra diagnostic request per tick, including queue refusal.
    return;
  }
}

void AirConditioner::poll_compressor_power_() {
  this->set_timeout("compressor_power", 30000, [this]() { this->poll_compressor_power_(); });
  if (this->compressor_power_cooldown_)
    return;
  // The library permits only one queued/in-flight Group 7 request and sends it once.
  // Queue refusal is not a failed transmission; the next interval will try again.
  this->base_.requestGroup7Power(
      [this](float watts) {
        this->compressor_power_failures_ = 0;
        this->compressor_power_sensor_->publish_state(watts);
        // Refresh on every valid reply, even when the measured value did not change.
        this->set_timeout("compressor_power_stale", 120000,
                          [this]() { this->compressor_power_sensor_->publish_state(NAN); });
      },
      [this]() {
        if (++this->compressor_power_failures_ < 3)
          return;
        this->compressor_power_cooldown_ = true;
        ESP_LOGW(Constants::TAG, "Group 7 power query failed three times; pausing for five minutes");
        this->set_timeout("compressor_power_cooldown", 300000, [this]() {
          this->compressor_power_failures_ = 0;
          this->compressor_power_cooldown_ = false;
        });
      });
}


static void set_sensor(Sensor *sensor, float value) {
  if (sensor != nullptr && (!sensor->has_state() || sensor->get_raw_state() != value))
    sensor->publish_state(value);
}

template<typename T> void update_property(T &property, const T &value, bool &flag) {
  if (property != value) {
    property = value;
    flag = true;
  }
}

void AirConditioner::on_status_change() {
  // Add frost protection custom preset once when autoconf completes
  if (this->base_.getAutoconfStatus() == dudanov::midea::AUTOCONF_OK &&
      this->base_.getCapabilities().supportFrostProtectionPreset() && !this->frost_protection_set_) {
    // Read existing presets (set by codegen), append frost protection, write back
    auto traits = this->get_traits();
    const auto &existing = traits.get_supported_custom_presets();
    bool found = false;
    for (const char *p : existing) {
      if (strcmp(p, Constants::FREEZE_PROTECTION) == 0) {
        found = true;
        break;
      }
    }
    if (!found) {
      std::vector<const char *> merged(existing.begin(), existing.end());
      merged.push_back(Constants::FREEZE_PROTECTION);
      this->set_supported_custom_presets(merged);
    }
    this->frost_protection_set_ = true;
  }
  bool need_publish = false;
  update_property(this->target_temperature, this->base_.getTargetTemp(), need_publish);
  update_property(this->current_temperature, this->base_.getIndoorTemp(), need_publish);
  auto mode = Converters::to_climate_mode(this->base_.getMode());
  update_property(this->mode, mode, need_publish);
  auto swing_mode = Converters::to_climate_swing_mode(this->base_.getSwingMode());
  update_property(this->swing_mode, swing_mode, need_publish);
  // Preset
  auto preset = this->base_.getPreset();
  if (Converters::is_custom_midea_preset(preset)) {
    if (this->set_custom_preset_(Converters::to_custom_climate_preset(preset)))
      need_publish = true;
  } else if (this->set_preset_(Converters::to_climate_preset(preset))) {
    need_publish = true;
  }
  // Fan mode
  auto fan_mode = this->base_.getFanMode();
  if (Converters::is_custom_midea_fan_mode(fan_mode)) {
    if (this->set_custom_fan_mode_(Converters::to_custom_climate_fan_mode(fan_mode)))
      need_publish = true;
  } else if (this->set_fan_mode_(Converters::to_climate_fan_mode(fan_mode))) {
    need_publish = true;
  }
  if (need_publish)
    this->publish_state();
  set_sensor(this->outdoor_temperature_sensor_, this->base_.getOutdoorTemp());
  set_sensor(this->power_sensor_, this->base_.getPowerUsage());
  // Publish actual readings only: an unknown counter must not look like a meter reset.
  const float energy = this->base_.getTotalEnergyUsage();
  if (std::isfinite(energy))
    set_sensor(this->total_energy_sensor_, energy);
  set_sensor(this->humidity_setpoint_sensor_, this->base_.getIndoorHum());
  const float session = this->base_.getCurrentEnergyUsage();
  if (std::isfinite(session))
    set_sensor(this->current_energy_sensor_, session);
  const int code = this->base_.getErrorCode();
  if (code >= 0) {
    set_sensor(this->error_code_sensor_, static_cast<float>(code));
    if (this->error_binary_sensor_ != nullptr)
      this->error_binary_sensor_->publish_state(code != 0);
  }
  if (this->filter_alert_binary_sensor_ != nullptr)
    this->filter_alert_binary_sensor_->publish_state(this->base_.getFilterAlert());
  if (this->aux_heat_active_binary_sensor_ != nullptr)
    this->aux_heat_active_binary_sensor_->publish_state(this->base_.getAuxHeat() || this->base_.getIndependentAuxHeat());
  if (this->follow_me_active_binary_sensor_ != nullptr)
    this->follow_me_active_binary_sensor_->publish_state(this->base_.getFollowMeActive());
  if (this->appliance_error_binary_sensor_ != nullptr)
    this->appliance_error_binary_sensor_->publish_state(this->base_.getApplianceError());
  if (this->natural_wind_binary_sensor_ != nullptr)
    this->natural_wind_binary_sensor_->publish_state(this->base_.getNaturalWind());
  if (this->smart_eye_binary_sensor_ != nullptr)
    this->smart_eye_binary_sensor_->publish_state(this->base_.getSmartEye());
  if (this->comfort_mode_binary_sensor_ != nullptr)
    this->comfort_mode_binary_sensor_->publish_state(this->base_.getComfortMode());
  if (this->pmv_sensor_ != nullptr) {
    const float pmv = this->base_.getPmv();
    if (!this->pmv_sensor_->has_state() || !(pmv == this->pmv_sensor_->get_raw_state()))
      this->pmv_sensor_->publish_state(pmv);
  }
#ifdef USE_TEXT_SENSOR
  if (this->error_description_text_sensor_ != nullptr && code >= 0 && code != this->error_description_code_) {
    this->error_description_code_ = code;
    this->error_description_text_sensor_->publish_state(dudanov::midea::ac::describeErrorCode(code));
  }
  if (this->capabilities_text_sensor_ != nullptr && !this->capabilities_published_ &&
      this->base_.getAutoconfStatus() == dudanov::midea::AUTOCONF_OK) {
    this->capabilities_published_ = true;
    this->capabilities_text_sensor_->publish_state(this->base_.getCapabilities().summary());
  }
#endif
#ifdef USE_SWITCH
  if (this->status_switches_[0] != nullptr)
    this->status_switches_[0]->publish_state(this->base_.getPurifier());
  if (this->status_switches_[1] != nullptr)
    this->status_switches_[1]->publish_state(this->base_.getAuxHeat());
  if (this->status_switches_[2] != nullptr)
    this->status_switches_[2]->publish_state(this->base_.getFahrenheit());
#endif
#ifdef USE_SELECT
  if (this->aux_mode_select_ != nullptr) {
    const int8_t index = static_cast<int8_t>(this->base_.getAuxMode());
    if (index != this->aux_mode_published_) {
      this->aux_mode_published_ = index;
      this->aux_mode_select_->publish_state(static_cast<size_t>(index));
    }
  }
#endif
#ifdef USE_NUMBER
  if (this->fan_speed_number_ != nullptr && this->base_.getFanSpeed() > 0 && this->base_.getFanSpeed() <= 100 &&
      (!this->fan_speed_number_->has_state() || this->fan_speed_number_->state != this->base_.getFanSpeed()))
    this->fan_speed_number_->publish_state(this->base_.getFanSpeed());
#endif
}

/* ################## */
/* ### PROPERTIES ### */
/* ################## */

bool AirConditioner::property_supported(uint16_t id) const {
  using namespace dudanov::midea::ac;
  if (!this->capability_gating_)
    return true;
  if (this->base_.getAutoconfStatus() != dudanov::midea::AUTOCONF_OK)
    return false;
  const auto &c = this->base_.getCapabilities();
  switch (id) {
    case PROPERTY_OUT_SILENT: return c.supportOutSilent();
    case PROPERTY_RATE_SELECT: return c.rateSelectLevels() != 0;
    case PROPERTY_SWING_UD_ANGLE: return c.supportVerticalSwingAngle();
    case PROPERTY_SWING_LR_ANGLE: return c.supportHorizontalSwingAngle();
    case PROPERTY_BREEZELESS: return c.supportBreezeless();
    case PROPERTY_BREEZE_AWAY: return c.supportBreezeAway();
    case PROPERTY_BREEZE_CONTROL: return c.breezeControl();
    case PROPERTY_CASCADE: return c.supportCascade();
    case PROPERTY_FLASH: return c.supportFlash();
    case PROPERTY_IECO: return c.supportIeco();
    case PROPERTY_ANION: return c.supportAnion();
    case PROPERTY_FRESH_AIR: return c.supportFreshAir();
    case PROPERTY_SELF_CLEAN: return c.supportSelfClean();
    case PROPERTY_SOUND: return c.supportSound();
    case PROPERTY_BREEZE_AWAY_DIRECTION: return c.supportBreezeAwayDirection();
    default: return false;
  }
}

void AirConditioner::write_property(uint16_t id, int value) {
  for (auto &b : this->bindings_) {
    if (b.id != id)
      continue;
    if (!this->property_supported(id)) {
      ESP_LOGW(Constants::TAG, "Property 0x%04X is not reported by the 0xB5 capabilities; not sent", id);
      return;
    }
    if (id == dudanov::midea::ac::PROPERTY_RATE_SELECT && this->capability_gating_ &&
        this->base_.getCapabilities().rateSelectLevels() == 2 && value != 100 && value != 50 && value != 75) {
      ESP_LOGW(Constants::TAG, "Rate select level %d needs a 5-level appliance; not sent", value);
      return;
    }
    b.pending = value;
    this->set_timeout("property_poll", 50, [this]() { this->poll_properties_(); });
    return;
  }
}

void AirConditioner::publish_property_(Binding &b, const dudanov::midea::ac::PropertyEntry &e) {
  if (!e.valid)
    return;
#ifdef USE_SWITCH
  if (b.sw != nullptr)
    static_cast<PropertySwitch *>(b.sw)->publish_state(e.value != 0);
#endif
#ifdef USE_SELECT
  if (b.sel != nullptr)
    static_cast<PropertySelect *>(b.sel)->publish_value(e.value);
#endif
#ifdef USE_NUMBER
  if (b.num != nullptr)
    static_cast<PropertyNumber *>(b.num)->publish_state(static_cast<float>(e.value));
#endif
}

void AirConditioner::poll_properties_() {
  this->set_timeout("property_poll", this->property_interval_, [this]() { this->poll_properties_(); });
  if (this->bindings_.empty() || this->base_.isPropertyPending())
    return;
  // Writes first, then one read per interval, round robin.
  Binding *target = nullptr;
  for (auto &b : this->bindings_)
    if (b.pending != INT32_MIN) { target = &b; break; }
  bool write = target != nullptr;
  for (size_t n = 0; !target && n < this->bindings_.size(); ++n) {
    auto &b = this->bindings_[this->binding_index_];
    this->binding_index_ = (this->binding_index_ + 1) % this->bindings_.size();
    if (this->property_supported(b.id))
      target = &b;
  }
  if (target == nullptr)
    return;
  const size_t idx = static_cast<size_t>(target - this->bindings_.data());
  auto on_data = [this, idx](const dudanov::midea::ac::PropertyEntry &e) {
    auto &b = this->bindings_[idx];
    b.failures = 0;
    if (!e.valid)
      ESP_LOGD(Constants::TAG, "Property 0x%04X: no value (result 0x%02X)", b.id, e.result);
    // Several entities can share one property (e.g. the cascade switch and the cascade_mode select).
    for (auto &other : this->bindings_)
      if (other.id == b.id)
        this->publish_property_(other, e);
  };
  auto on_error = [this, idx]() {
    auto &b = this->bindings_[idx];
    if (++b.failures >= 3) {
      ESP_LOGW(Constants::TAG, "Property 0x%04X: no reply three times", b.id);
      b.failures = 0;
      b.pending = INT32_MIN;
    }
  };
  if (write) {
    const int value = target->pending;
    if (this->base_.setPropertyValue(target->id, value, on_data, on_error))
      target->pending = INT32_MIN;
  } else {
    this->base_.requestProperty(target->id, on_data, on_error);
  }
}

void AirConditioner::write_status_flag(StatusFlag flag, bool state) {
  dudanov::midea::ac::Control ctrl{};
  if (flag == StatusFlag::PURIFIER) {
    ctrl.purifier = state;
  } else if (flag == StatusFlag::FAHRENHEIT) {
    if (this->capability_gating_ && !this->base_.getCapabilities().supportFahrenheit()) {
      ESP_LOGW(Constants::TAG, "Fahrenheit display is not reported by the 0xB5 capabilities; not sent");
      return;
    }
    ctrl.fahrenheit = state;
  } else {
    ctrl.auxHeat = state;
  }
  this->base_.control(ctrl);
}

void AirConditioner::write_aux_mode(uint8_t mode) {
  using dudanov::midea::ac::AuxMode;
  const auto &c = this->base_.getCapabilities();
  if (this->capability_gating_ && ((mode == dudanov::midea::ac::AUX_MODE_HEAT && !c.supportAuxHeatMode()) ||
                                   (mode == dudanov::midea::ac::AUX_MODE_ONLY && !c.supportAuxOnlyMode()))) {
    ESP_LOGW(Constants::TAG, "Aux mode %u is not reported by the 0xB5 capabilities; not sent",
             static_cast<unsigned>(mode));
    return;
  }
  dudanov::midea::ac::Control ctrl{};
  ctrl.auxMode = static_cast<AuxMode>(mode);
  this->base_.control(ctrl);
}

void AirConditioner::write_fan_speed(float percent) {
  if (this->capability_gating_ && !this->base_.getCapabilities().supportCustomFanSpeed()) {
    ESP_LOGW(Constants::TAG, "Custom fan speed is not reported by the 0xB5 capabilities; not sent");
    return;
  }
  dudanov::midea::ac::Control ctrl{};
  ctrl.fanSpeed = static_cast<uint8_t>(esphome::clamp(std::lround(percent), 1L, 100L));
  this->base_.control(ctrl);
}

#ifdef USE_SWITCH
void PropertySwitch::write_state(bool state) { this->parent_->write_property(this->id_, state ? 1 : 0); }
void StatusSwitch::write_state(bool state) { this->parent_->write_status_flag(this->flag_, state); }
#endif

#ifdef USE_SELECT
void PropertySelect::control(size_t index) {
  if (index < this->values_.size())
    this->parent_->write_property(this->id_, this->values_[index]);
}
void PropertySelect::publish_value(int value) {
  for (size_t i = 0; i < this->values_.size(); ++i) {
    if (this->values_[i] == value) {
      this->publish_state(i);
      return;
    }
  }
  ESP_LOGD(Constants::TAG, "Property 0x%04X: value %d has no option", this->id_, value);
}
void AuxModeSelect::control(size_t index) {
  if (index <= 2)
    this->parent_->write_aux_mode(static_cast<uint8_t>(index));
}
#endif

#ifdef USE_NUMBER
void FanSpeedNumber::control(float value) { this->parent_->write_fan_speed(value); }
void PropertyNumber::control(float value) {
  this->parent_->write_property(this->id_, static_cast<int>(esphome::clamp(std::lround(value), 0L, 100L)));
}
#endif

void AirConditioner::control(const ClimateCall &call) {
  dudanov::midea::ac::Control ctrl{};
  auto target_temp_val = call.get_target_temperature();
  if (target_temp_val.has_value())
    ctrl.targetTemp = *target_temp_val;
  auto swing_mode_val = call.get_swing_mode();
  if (swing_mode_val.has_value())
    ctrl.swingMode = Converters::to_midea_swing_mode(*swing_mode_val);
  auto mode_val = call.get_mode();
  if (mode_val.has_value())
    ctrl.mode = Converters::to_midea_mode(*mode_val);
  auto preset_val = call.get_preset();
  if (preset_val.has_value()) {
    ctrl.preset = Converters::to_midea_preset(*preset_val);
  } else if (call.has_custom_preset()) {
    // get_custom_preset() returns StringRef pointing to null-terminated string literals from codegen
    ctrl.preset = Converters::to_midea_preset(call.get_custom_preset().c_str());
  }
  auto fan_mode_val = call.get_fan_mode();
  if (fan_mode_val.has_value()) {
    ctrl.fanMode = Converters::to_midea_fan_mode(*fan_mode_val);
  } else if (call.has_custom_fan_mode()) {
    // get_custom_fan_mode() returns StringRef pointing to null-terminated string literals from codegen
    ctrl.fanMode = Converters::to_midea_fan_mode(call.get_custom_fan_mode().c_str());
  }
  this->base_.control(ctrl);
}

ClimateTraits AirConditioner::traits() {
  auto traits = ClimateTraits();
  traits.add_feature_flags(climate::CLIMATE_SUPPORTS_CURRENT_TEMPERATURE);
  traits.set_visual_min_temperature(17);
  traits.set_visual_max_temperature(30);
  traits.set_visual_temperature_step(0.5);
  traits.set_supported_modes(this->supported_modes_);
  traits.set_supported_swing_modes(this->supported_swing_modes_);
  traits.set_supported_presets(this->supported_presets_);
  // Custom fan modes and presets are stored on Climate base class and wired via get_traits()
  /* + MINIMAL SET OF CAPABILITIES */
  traits.add_supported_fan_mode(ClimateFanMode::CLIMATE_FAN_AUTO);
  traits.add_supported_fan_mode(ClimateFanMode::CLIMATE_FAN_LOW);
  traits.add_supported_fan_mode(ClimateFanMode::CLIMATE_FAN_MEDIUM);
  traits.add_supported_fan_mode(ClimateFanMode::CLIMATE_FAN_HIGH);
  if (this->base_.getAutoconfStatus() == dudanov::midea::AUTOCONF_OK) {
    Converters::to_climate_traits(traits, this->base_.getCapabilities());
  }
  if (!traits.get_supported_modes().empty())
    traits.add_supported_mode(ClimateMode::CLIMATE_MODE_OFF);
  if (!traits.get_supported_swing_modes().empty())
    traits.add_supported_swing_mode(ClimateSwingMode::CLIMATE_SWING_OFF);
  if (!traits.get_supported_presets().empty())
    traits.add_supported_preset(ClimatePreset::CLIMATE_PRESET_NONE);
  return traits;
}

#ifdef USE_REMOTE_TRANSMITTER
static const LogString *display_control_str(DisplayControl control) {
  switch (control) {
    case DisplayControl::DISPLAY_CONTROL_UART:
      return LOG_STR("UART");
    case DisplayControl::DISPLAY_CONTROL_IR:
      return LOG_STR("IR");
    default:
      return LOG_STR("AUTO");
  }
}
#endif

void AirConditioner::dump_config() {
  ESP_LOGCONFIG(Constants::TAG,
                "MideaDongle:\n"
                "  [x] Period: %" PRIu32 "ms\n"
                "  [x] Response timeout: %" PRIu32 "ms\n"
                "  [x] Request attempts: %d",
                this->base_.getPeriod(), this->base_.getTimeout(), this->base_.getNumAttempts());
#ifdef USE_REMOTE_TRANSMITTER
  ESP_LOGCONFIG(Constants::TAG,
                "  [x] Using RemoteTransmitter\n"
                "  [x] Display control: %s",
                LOG_STR_ARG(display_control_str(this->display_control_)));
#endif
  if (this->base_.getAutoconfStatus() == dudanov::midea::AUTOCONF_OK) {
    this->base_.getCapabilities().dump();
  } else if (this->base_.getAutoconfStatus() == dudanov::midea::AUTOCONF_ERROR) {
    ESP_LOGW(Constants::TAG,
             "Failed to get 0xB5 capabilities report. Suggest to disable it in config and manually set your "
             "appliance options.");
  }
  this->dump_traits_(Constants::TAG);
}

/* ACTIONS */

void AirConditioner::probe_diagnostic_group(uint8_t group) {
  if (!this->base_.requestDiagnosticGroup(
          group,
          [group]() { ESP_LOGI(Constants::TAG, "Diagnostic group %u: reply received", static_cast<unsigned>(group)); },
          [group]() { ESP_LOGW(Constants::TAG, "Diagnostic group %u: no valid reply", static_cast<unsigned>(group)); })) {
    ESP_LOGW(Constants::TAG, "Diagnostic group %u: request rejected", static_cast<unsigned>(group));
  }
}

void AirConditioner::do_follow_me(float temperature, bool use_fahrenheit, bool beeper) {
#ifdef USE_REMOTE_TRANSMITTER
  // Check if temperature is finite (not NaN or infinite)
  if (!std::isfinite(temperature)) {
    ESP_LOGW(Constants::TAG, "Follow me action requires a finite temperature, got: %f", temperature);
    return;
  }

  // Clamp to the uint8_t range before rounding so lroundf never sees an out-of-range value
  uint8_t temp_uint8 = static_cast<uint8_t>(std::lroundf(esphome::clamp(temperature, 0.0f, 255.0f)));

  char temp_symbol = use_fahrenheit ? 'F' : 'C';
  ESP_LOGD(Constants::TAG, "Follow me action called with temperature: %.5f °%c, rounded to: %u °%c", temperature,
           temp_symbol, temp_uint8, temp_symbol);

  // Create and transmit the data
  IrFollowMeData data(temp_uint8, use_fahrenheit, beeper);
  this->transmitter_.transmit(data);
#else
  ESP_LOGW(Constants::TAG, "Action needs remote_transmitter component");
#endif
}

void AirConditioner::do_swing_step() {
#ifdef USE_REMOTE_TRANSMITTER
  IrSpecialData data(0x01);
  this->transmitter_.transmit(data);
#else
  ESP_LOGW(Constants::TAG, "Action needs remote_transmitter component");
#endif
}

void AirConditioner::do_display_toggle() {
#ifdef USE_REMOTE_TRANSMITTER
  // AUTO uses IR unless the appliance reports light control over UART. Without a transmitter
  // built in, every setting sends the UART request: Mundoclima, Rotenso and others accept it
  // without advertising it in the 0xB5 capabilities report.
  const bool use_ir = this->display_control_ == DisplayControl::DISPLAY_CONTROL_IR ||
                      (this->display_control_ == DisplayControl::DISPLAY_CONTROL_AUTO &&
                       !this->base_.getCapabilities().supportLightControl());
  if (use_ir) {
    IrSpecialData data(0x08);
    this->transmitter_.transmit(data);
    return;
  }
#endif
  this->base_.displayToggle();
}

}  // namespace esphome::midea::ac

#endif  // USE_ARDUINO || USE_ESP_IDF
