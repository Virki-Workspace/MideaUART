#include "Appliance/AirConditioner/Capabilities.h"
#include "Frame/FrameData.h"
#include "Helpers/Log.h"
#include <cstddef>
#include <initializer_list>
#include <iterator>

namespace dudanov {
namespace midea {
namespace ac {

static const char *TAG = "Capabilities";

enum CapabilityID : uint16_t {
  CAPABILITY_SWING_UD_ANGLE = 0x0009,
  CAPABILITY_SWING_LR_ANGLE = 0x000A,
  CAPABILITY_INDOOR_HUMIDITY = 0x0015,
  CAPABILITY_SILKY_COOL = 0x0018,
  CAPABILITY_SMART_EYE = 0x0030,
  CAPABILITY_WIND_ON_ME = 0x0032,
  CAPABILITY_WIND_OF_ME = 0x0033,
  CAPABILITY_ACTIVE_CLEAN = 0x0039,
  CAPABILITY_ONE_KEY_NO_WIND_ON_ME = 0x0042,
  CAPABILITY_BREEZE_CONTROL = 0x0043,
  CAPABILITY_RATE_SELECT = 0x0048,
  CAPABILITY_FRESH_AIR = 0x004B,
  CAPABILITY_BREEZE_AWAY_DIRECTION = 0x0058,
  CAPABILITY_CASCADE = 0x0059,
  CAPABILITY_FLASH = 0x0067,
  CAPABILITY_OUT_SILENT = 0x00CD,
  CAPABILITY_IECO = 0x00E3,
  CAPABILITY_FAN_SPEED_CONTROL = 0x0210,
  CAPABILITY_PRESET_ECO = 0x0212,
  CAPABILITY_PRESET_FREEZE_PROTECTION = 0x0213,
  CAPABILITY_MODES = 0x0214,
  CAPABILITY_SWING_MODES = 0x0215,
  CAPABILITY_POWER = 0x0216,
  CAPABILITY_NEST = 0x0217,
  CAPABILITY_AUX_ELECTRIC_HEATING = 0x0219,
  CAPABILITY_PRESET_TURBO = 0x021A,
  CAPABILITY_HUMIDITY = 0x021F,
  CAPABILITY_UNIT_CHANGEABLE = 0x0222,
  CAPABILITY_LIGHT_CONTROL = 0x0224,
  CAPABILITY_TEMPERATURES = 0x0225,
  CAPABILITY_ANION = 0x021E,
  CAPABILITY_BUZZER = 0x022C,
};

static uint16_t read_u16(const uint8_t *data) { return (data[1] << 8) | data[0]; }

class CapabilityData {
 public:
  CapabilityData(const FrameData &data) :
    m_it(data.data() + 2),
    m_end(data.data() + data.size() - 1),
    m_num(*(data.data() + 1)) {}
  // Get capability ID
  CapabilityID id() const { return static_cast<CapabilityID>(read_u16(this->m_it)); }
  // Read-only indexed access to capability data
  const uint8_t &operator[](uint8_t idx) const { return *(this->m_it + idx + 3); }
  // Get size of capability data
  uint8_t size() const { return this->m_it[2]; }
  // Capability header and data are fully inside the frame
  bool isValid() const {
    const ptrdiff_t available = this->m_available();
    return this->m_num && available >= 3 && available >= 3 + this->size();
  }
  // One more request needed
  bool isNeedMore() const { return this->m_available() == 2 && *this->m_it != 0; }
  // Advance to next capability. Never moves past the end of data.
  void advance() {
    const ptrdiff_t available = this->m_available();
    if (available < 3 || this->size() + 3 > available) {
      this->m_it = this->m_end;
      this->m_num = 0;
      return;
    }
    this->m_it += this->size() + 3;
    --this->m_num;
  }
 private:
  ptrdiff_t m_available() const { return std::distance(this->m_it, this->m_end); }
  // Iterator
  const uint8_t *m_it;
  // End of data
  const uint8_t *const m_end;
  // Number of capabilities in answer
  uint8_t m_num;
};

bool Capabilities::read(const FrameData &frame) {
  if (frame.size() < 14)
    return false;

  CapabilityData cap(frame);

  for (; cap.isValid(); cap.advance()) {
    if (!cap.size())
      continue;
    const uint8_t uval = cap[0];
    const bool bval = uval;
    switch (cap.id()) {
      case CAPABILITY_INDOOR_HUMIDITY:
        this->m_indoorHumidity = bval;
        break;
      case CAPABILITY_SILKY_COOL:
        this->m_silkyCool = bval;
        // msmart-ng names 0x0018 BREEZELESS ("No Wind Sense"); value 1 means supported.
        this->m_breezeless = uval == 1;
        break;
      case CAPABILITY_SWING_UD_ANGLE:
        this->m_swingUDAngle = uval == 1;
        break;
      case CAPABILITY_SWING_LR_ANGLE:
        this->m_swingLRAngle = uval == 1;
        break;
      case CAPABILITY_RATE_SELECT:
        this->m_rateSelectLevels = uval == 1 ? 2 : (uval == 2 || uval == 3) ? 5 : 0;
        break;
      case CAPABILITY_FRESH_AIR:
        this->m_freshAir = uval == 1;
        break;
      case CAPABILITY_CASCADE:
        this->m_cascade = uval == 1;
        break;
      case CAPABILITY_BREEZE_AWAY_DIRECTION:
        this->m_breezeAwayDirection = uval >= 1 && uval <= 3;
        break;
      case CAPABILITY_FLASH:
        this->m_flash = uval >= 1 && uval <= 4;
        break;
      case CAPABILITY_OUT_SILENT:
        this->m_outSilent = uval == 1 || uval == 3;
        break;
      case CAPABILITY_IECO: {
        this->m_ieco = uval != 0;
        const uint8_t end = cap.size() > 1 ? cap[1] : 0;
        this->m_iecoNumber = end == 8 ? 8 : (end >= 1 && end <= 3) ? 3 : 1;
        break;
      }
      case CAPABILITY_ANION:
        this->m_anion = uval == 1;
        break;
      case CAPABILITY_SMART_EYE:
        this->m_smartEye = uval == 1;
        break;
      case CAPABILITY_WIND_ON_ME:
        this->m_windOnMe = uval == 1;
        break;
      case CAPABILITY_WIND_OF_ME:
        this->m_windOfMe = uval == 1;
        break;
      case CAPABILITY_ACTIVE_CLEAN:
        this->m_activeClean = uval == 1;
        break;
      case CAPABILITY_ONE_KEY_NO_WIND_ON_ME:
        this->m_oneKeyNoWindOnMe = uval == 1;
        break;
      case CAPABILITY_BREEZE_CONTROL:
        this->m_breezeControl = uval == 1;
        break;
      case CAPABILITY_FAN_SPEED_CONTROL:
        this->m_fanSpeedControl = uval != 1;
        this->m_customFanSpeed = uval == 1;
        break;
      case CAPABILITY_PRESET_ECO:
        this->m_ecoMode = uval == 1;
        this->m_specialEco = uval == 2;
        break;
      case CAPABILITY_PRESET_FREEZE_PROTECTION:
        this->m_frostProtectionMode = uval == 1;
        break;
      case CAPABILITY_MODES: {
        // Value tables from msmart-ng (MIT) CapabilitiesResponse; identical to the original
        // dudanov mapping for values 0..3, extended to the values 4..15 msmart-ng knows.
        auto in = [uval](std::initializer_list<uint8_t> list) {
          for (uint8_t v : list)
            if (v == uval)
              return true;
          return false;
        };
        this->m_heatMode = in({1, 2, 4, 6, 7, 9, 10, 11, 12, 13});
        this->m_coolMode = in({0, 1, 3, 4, 5, 6, 7, 8, 9, 11, 13, 14, 15});
        this->m_dryMode = in({0, 1, 5, 6, 9, 11, 13, 14, 15});
        this->m_autoMode = in({0, 1, 2, 7, 8, 9, 13, 14});
        this->m_auxHeatMode = uval == 9;
        this->m_auxOnlyMode = in({9, 10, 11, 13, 14, 15});
        break;
      }
      case CAPABILITY_SWING_MODES:
        switch (uval) {
          case 0:
            this->m_leftrightFan = false;
            this->m_updownFan = true;
            break;
          case 1:
            this->m_leftrightFan = true;
            this->m_updownFan = true;
            break;
          case 2:
            this->m_leftrightFan = false;
            this->m_updownFan = false;
            break;
          case 3:
            this->m_leftrightFan = true;
            this->m_updownFan = false;
            break;
        }
        break;
      case CAPABILITY_POWER:
        switch (uval) {
          case 0:
          case 1:
            this->m_powerCal = false;
            this->m_powerCalSetting = false;
            break;
          case 2:
            this->m_powerCal = true;
            this->m_powerCalSetting = false;
            break;
          case 3:
            this->m_powerCal = true;
            this->m_powerCalSetting = true;
            break;
        }
        break;
      case CAPABILITY_NEST:
        switch (uval) {
          case 0:
            this->m_nestCheck = false;
            this->m_nestNeedChange = false;
            break;
          case 1:
          case 2:
            this->m_nestCheck = true;
            this->m_nestNeedChange = false;
            break;
          case 3:
            this->m_nestCheck = false;
            this->m_nestNeedChange = true;
            break;
          case 4:
            this->m_nestCheck = true;
            this->m_nestNeedChange = true;
            break;
        }
        break;
      case CAPABILITY_AUX_ELECTRIC_HEATING:
        this->m_electricAuxHeating = bval;
        break;
      case CAPABILITY_PRESET_TURBO:
        switch (uval) {
          case 0:
            this->m_turboHeat = false;
            this->m_turboCool = true;
            break;
          case 1:
            this->m_turboHeat = true;
            this->m_turboCool = true;
            break;
          case 2:
            this->m_turboHeat = false;
            this->m_turboCool = false;
            break;
           case 3:
            this->m_turboHeat = true;
            this->m_turboCool = false;
            break;
        }
        break;
      case CAPABILITY_HUMIDITY:
        switch (uval) {
          case 0:
            this->m_autoSetHumidity = false;
            this->m_manualSetHumidity = false;
            break;
          case 1:
            this->m_autoSetHumidity = true;
            this->m_manualSetHumidity = false;
            break;
          case 2:
            this->m_autoSetHumidity = true;
            this->m_manualSetHumidity = true;
            break;
          case 3:
            this->m_autoSetHumidity = false;
            this->m_manualSetHumidity = true;
            break;
        }
        break;
      case CAPABILITY_UNIT_CHANGEABLE:
        this->m_unitChangeable = !bval;
        break;
      case CAPABILITY_LIGHT_CONTROL:
        this->m_lightControl = bval;
        break;
      case CAPABILITY_TEMPERATURES:
        if (cap.size() >= 6) {
          this->m_minTempCool = static_cast<float>(uval) * 0.5f;
          this->m_maxTempCool = static_cast<float>(cap[1]) * 0.5f;
          this->m_minTempAuto = static_cast<float>(cap[2]) * 0.5f;
          this->m_maxTempAuto = static_cast<float>(cap[3]) * 0.5f;
          this->m_minTempHeat = static_cast<float>(cap[4]) * 0.5f;
          this->m_maxTempHeat = static_cast<float>(cap[5]) * 0.5f;
          this->m_decimals = (cap.size() > 6) ? cap[6] : cap[2];
        }
        break;
      case CAPABILITY_BUZZER:
        this->m_buzzer = bval;
        this->m_sound = uval == 1;
        break;
    }
  }

  // Как минимум указывает на предпоследний элемент (минимум 2 непрочитанных байта)
  if (cap.isNeedMore())
    return true; // если предпоследний байт != 0, то нужно опрашивать дальше

  return false;
}

#define LOG_CAPABILITY(str, condition) \
  if (condition) \
    LOG_CONFIG(TAG, str);

void Capabilities::dump() const {
  LOG_CONFIG(TAG, "CAPABILITIES REPORT:");
  if (this->m_autoMode) {
    LOG_CONFIG(TAG, "  [x] AUTO MODE");
    LOG_CONFIG(TAG, "      - MIN TEMP: %.1f", this->m_minTempAuto);
    LOG_CONFIG(TAG, "      - MAX TEMP: %.1f", this->m_maxTempAuto);
  }
  if (this->m_coolMode) {
    LOG_CONFIG(TAG, "  [x] COOL MODE");
    LOG_CONFIG(TAG, "      - MIN TEMP: %.1f", this->m_minTempCool);
    LOG_CONFIG(TAG, "      - MAX TEMP: %.1f", this->m_maxTempCool);
  }
  if (this->m_heatMode) {
    LOG_CONFIG(TAG, "  [x] HEAT MODE");
    LOG_CONFIG(TAG, "      - MIN TEMP: %.1f", this->m_minTempHeat);
    LOG_CONFIG(TAG, "      - MAX TEMP: %.1f", this->m_maxTempHeat);
  }
  LOG_CAPABILITY("  [x] DRY MODE", this->m_dryMode);
  LOG_CAPABILITY("  [x] ECO MODE", this->m_ecoMode);
  LOG_CAPABILITY("  [x] SPECIAL ECO", this->m_specialEco);
  LOG_CAPABILITY("  [x] FROST PROTECTION MODE", this->m_frostProtectionMode);
  LOG_CAPABILITY("  [x] TURBO COOL", this->m_turboCool);
  LOG_CAPABILITY("  [x] TURBO HEAT", this->m_turboHeat);
  LOG_CAPABILITY("  [x] FANSPEED CONTROL", this->m_fanSpeedControl);
  LOG_CAPABILITY("  [x] BREEZE CONTROL", this->m_breezeControl);
  LOG_CAPABILITY("  [x] LIGHT CONTROL", this->m_lightControl);
  LOG_CAPABILITY("  [x] UPDOWN FAN", this->m_updownFan);
  LOG_CAPABILITY("  [x] LEFTRIGHT FAN", this->m_leftrightFan);
  LOG_CAPABILITY("  [x] AUTO SET HUMIDITY", this->m_autoSetHumidity);
  LOG_CAPABILITY("  [x] MANUAL SET HUMIDITY", this->m_manualSetHumidity);
  LOG_CAPABILITY("  [x] INDOOR HUMIDITY", this->m_indoorHumidity);
  LOG_CAPABILITY("  [x] POWER CAL", this->m_powerCal);
  LOG_CAPABILITY("  [x] POWER CAL SETTING", this->m_powerCalSetting);
  LOG_CAPABILITY("  [x] BUZZER", this->m_buzzer);
  LOG_CAPABILITY("  [x] ACTIVE CLEAN", this->m_activeClean);
  LOG_CAPABILITY("  [x] DECIMALS", this->m_decimals);
  LOG_CAPABILITY("  [x] ELECTRIC AUX HEATING", this->m_electricAuxHeating);
  LOG_CAPABILITY("  [x] NEST CHECK", this->m_nestCheck);
  LOG_CAPABILITY("  [x] NEST NEED CHANGE", this->m_nestNeedChange);
  LOG_CAPABILITY("  [x] ONE KEY NO WIND ON ME", this->m_oneKeyNoWindOnMe);
  LOG_CAPABILITY("  [x] SILKY COOL", this->m_silkyCool);
  LOG_CAPABILITY("  [x] SMART EYE", this->m_smartEye);
  LOG_CAPABILITY("  [x] CUSTOM FAN SPEED", this->m_customFanSpeed);
  LOG_CAPABILITY("  [x] OUT SILENT", this->m_outSilent);
  LOG_CAPABILITY("  [x] RATE SELECT 2 LEVELS", this->m_rateSelectLevels == 2);
  LOG_CAPABILITY("  [x] RATE SELECT 5 LEVELS", this->m_rateSelectLevels == 5);
  LOG_CAPABILITY("  [x] VERTICAL SWING ANGLE", this->m_swingUDAngle);
  LOG_CAPABILITY("  [x] HORIZONTAL SWING ANGLE", this->m_swingLRAngle);
  LOG_CAPABILITY("  [x] BREEZELESS", this->m_breezeless);
  LOG_CAPABILITY("  [x] CASCADE", this->m_cascade);
  LOG_CAPABILITY("  [x] FLASH", this->m_flash);
  LOG_CAPABILITY("  [x] IECO", this->m_ieco);
  LOG_CAPABILITY("  [x] ANION", this->m_anion);
  LOG_CAPABILITY("  [x] FRESH AIR", this->m_freshAir);
  LOG_CAPABILITY("  [x] UNIT CHANGEABLE (FAHRENHEIT)", this->m_unitChangeable);
  LOG_CAPABILITY("  [x] BREEZE AWAY DIRECTION", this->m_breezeAwayDirection);
  LOG_CAPABILITY("  [x] SOUND", this->m_sound);
  LOG_CAPABILITY("  [x] AUX HEAT MODE (HEAT + AUX)", this->m_auxHeatMode || this->m_electricAuxHeating);
  LOG_CAPABILITY("  [x] AUX ONLY MODE", this->m_auxOnlyMode);
  LOG_CAPABILITY("  [x] WIND OF ME", this->m_windOfMe);
  LOG_CAPABILITY("  [x] WIND ON ME", this->m_windOnMe);
}

std::string Capabilities::summary() const {
  std::string out;
  auto add = [&out](bool cond, const char *name) {
    if (!cond || out.size() > 230)
      return;
    if (!out.empty())
      out += ",";
    out += name;
  };
  add(this->m_autoMode, "auto");
  add(this->m_coolMode, "cool");
  add(this->m_heatMode, "heat");
  add(this->m_dryMode, "dry");
  add(this->m_ecoMode || this->m_specialEco, "eco");
  add(this->m_turboCool || this->m_turboHeat, "turbo");
  add(this->m_frostProtectionMode, "frost");
  add(this->m_updownFan, "swing_v");
  add(this->m_leftrightFan, "swing_h");
  add(this->m_swingUDAngle, "angle_v");
  add(this->m_swingLRAngle, "angle_h");
  add(this->m_customFanSpeed, "fan%");
  add(this->m_lightControl, "display");
  add(this->m_powerCal, "energy");
  add(this->m_indoorHumidity, "humidity");
  add(this->m_autoSetHumidity || this->m_manualSetHumidity, "hum_set");
  add(this->m_nestCheck, "filter");
  add(this->m_activeClean, "self_clean");
  add(this->m_outSilent, "out_silent");
  add(this->m_rateSelectLevels == 2, "rate2");
  add(this->m_rateSelectLevels == 5, "rate5");
  add(this->m_breezeless, "breezeless");
  add(this->m_oneKeyNoWindOnMe, "breeze_away");
  add(this->m_breezeControl, "breeze_ctl");
  add(this->m_breezeAwayDirection, "breeze_dir");
  add(this->m_cascade, "cascade");
  add(this->m_flash, "flash");
  add(this->m_ieco, "ieco");
  add(this->m_anion, "anion");
  add(this->m_freshAir, "fresh_air");
  add(this->m_sound, "sound");
  add(this->m_buzzer && !this->m_sound, "buzzer");
  add(this->m_unitChangeable, "fahrenheit");
  add(this->m_auxHeatMode || this->m_electricAuxHeating, "aux_heat");
  add(this->m_auxOnlyMode, "aux_only");
  add(this->m_smartEye, "smart_eye");
  add(this->m_windOnMe, "wind_on_me");
  add(this->m_windOfMe, "wind_off_me");
  return out;
}

}  // namespace ac
}  // namespace midea
}  // namespace dudanov
