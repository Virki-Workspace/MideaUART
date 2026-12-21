#pragma once
#include "Helpers/Platform.h"
#include <set>
#include <string>

namespace dudanov {
namespace midea {

class FrameData;

namespace ac {

class Capabilities {
 public:
  // Read from frames
  bool read(const FrameData &data);
  // Dump capabilities
  void dump() const;
  // Short comma-separated list of the reported features (for a text sensor; at most ~250 chars).
  std::string summary() const;

  // Control humidity
  bool autoSetHumidity() const { return this->m_autoSetHumidity; };
  bool activeClean() const { return this->m_activeClean; };
  bool breezeControl() const { return this->m_breezeControl; };
  bool buzzer() const { return this->m_buzzer; }
  bool decimals() const { return this->m_decimals; }
  bool electricAuxHeating() const { return this->m_electricAuxHeating; }
  bool fanSpeedControl() const { return this->m_fanSpeedControl; }
  bool indoorHumidity() const { return this->m_indoorHumidity; }
  // Control humidity
  bool manualSetHumidity() const { return this->m_manualSetHumidity; }
  bool nestCheck() const { return this->m_nestCheck; }
  bool nestNeedChange() const { return this->m_nestNeedChange; }
  bool oneKeyNoWindOnMe() const { return this->m_oneKeyNoWindOnMe; }
  bool powerCal() const { return this->m_powerCal; }
  bool powerCalSetting() const { return this->m_powerCalSetting; }
  bool silkyCool() const { return this->m_silkyCool; }
  // Intelligent eye function
  bool smartEye() const { return this->m_smartEye; }
  // Temperature unit can be changed between Celsius and Fahrenheit
  bool unitChangeable() const { return this->m_unitChangeable; }
  bool windOfMe() const { return this->m_windOfMe; }
  bool windOnMe() const { return this->m_windOnMe; }
  
  /* MODES */

  bool supportAutoMode() const { return this->m_autoMode; }
  bool supportCoolMode() const { return this->m_coolMode; }
  bool supportHeatMode() const { return this->m_heatMode; }
  bool supportDryMode() const { return this->m_dryMode; }

  /* PRESETS */

  bool supportFrostProtectionPreset() const { return this->m_frostProtectionMode; }
  bool supportTurboPreset() const { return this->m_turboCool || this->m_turboHeat; }
  bool supportEcoPreset() const { return this->m_ecoMode || this->m_specialEco; }

  /* SWING MODES */

  bool supportVerticalSwing() const { return this->m_updownFan; }
  bool supportHorizontalSwing() const { return this->m_leftrightFan; }
  bool supportBothSwing() const { return this->m_updownFan && this->m_leftrightFan; }

  /* TEMPERATURES */

  float maxTempAuto() const { return this->m_maxTempAuto; }
  float maxTempCool() const { return this->m_maxTempCool; }
  float maxTempHeat() const { return this->m_maxTempHeat; }
  float minTempAuto() const { return this->m_minTempAuto; }
  float minTempCool() const { return this->m_minTempCool; }
  float minTempHeat() const { return this->m_minTempHeat; }

  // Ability to turn LED display off
  bool supportLightControl() const { return this->m_lightControl; }

  /* NEW-PROTOCOL PROPERTIES (0xB0/0xB1). Mappings from msmart-ng (MIT), CapabilitiesResponse. */

  bool supportOutSilent() const { return this->m_outSilent; }              // 0x00CD in {1,3}
  uint8_t rateSelectLevels() const { return this->m_rateSelectLevels; }    // 0x0048: 1 -> 2 levels, 2/3 -> 5 levels
  bool supportVerticalSwingAngle() const { return this->m_swingUDAngle; }  // 0x0009
  bool supportHorizontalSwingAngle() const { return this->m_swingLRAngle; }// 0x000A
  bool supportBreezeless() const { return this->m_breezeless; }            // 0x0018
  bool supportBreezeAway() const { return this->m_oneKeyNoWindOnMe; }      // 0x0042
  bool supportCascade() const { return this->m_cascade; }                  // 0x0059
  bool supportFlash() const { return this->m_flash; }                      // 0x0067 in {1..4}
  bool supportIeco() const { return this->m_ieco; }                        // 0x00E3
  uint8_t iecoNumber() const { return this->m_iecoNumber; }                // 8 / 3 / 1 per msmart-ng
  bool supportAnion() const { return this->m_anion; }                      // 0x021E
  bool supportFreshAir() const { return this->m_freshAir; }                // 0x004B
  bool supportSelfClean() const { return this->m_activeClean; }            // 0x0039
  bool supportFilterNotice() const { return this->m_nestCheck; }           // 0x0217 in {1,2,4}
  bool supportCustomFanSpeed() const { return this->m_customFanSpeed; }    // 0x0210 == 1 (msmart-ng fan_custom)
  bool supportBreezeAwayDirection() const { return this->m_breezeAwayDirection; } // 0x0058 in {1,2,3}
  bool supportSound() const { return this->m_sound; }                      // 0x022C == 1 (msmart-ng sound)
  // Temperature display unit can be switched to Fahrenheit (0x0222 == 0, msmart-ng fahrenheit)
  bool supportFahrenheit() const { return this->m_unitChangeable; }
  // Auxiliary heating modes (msmart-ng AuxHeatMode): "heat + aux" and "aux only".
  // 0x0214 == 9 or 0x0219 == 1 -> AUX_HEAT; 0x0214 in {9,10,11,13,14,15} -> AUX_ONLY.
  bool supportAuxHeatMode() const { return this->m_auxHeatMode || this->m_electricAuxHeating; }
  bool supportAuxOnlyMode() const { return this->m_auxOnlyMode; }

 protected:
  bool m_updownFan{false};
  bool m_leftrightFan{false};
  bool m_autoMode{false};
  bool m_coolMode{false};
  bool m_dryMode{false};
  bool m_ecoMode{false};
  bool m_specialEco{false};
  bool m_frostProtectionMode{false};
  bool m_heatMode{false};
  bool m_turboCool{false};
  bool m_turboHeat{false};
  bool m_autoSetHumidity{false};
  bool m_activeClean{false};
  bool m_breezeControl{false};
  bool m_buzzer{false};
  bool m_decimals{false};
  bool m_electricAuxHeating{false};
  bool m_fanSpeedControl{true};
  bool m_indoorHumidity{false};
  bool m_lightControl{false};
  bool m_manualSetHumidity{false};
  float m_maxTempAuto{30};
  float m_maxTempCool{30};
  float m_maxTempHeat{30};
  float m_minTempAuto{17};
  float m_minTempCool{17};
  float m_minTempHeat{17};
  bool m_nestCheck{false};
  bool m_nestNeedChange{false};
  bool m_oneKeyNoWindOnMe{false};
  bool m_powerCal{false};
  bool m_powerCalSetting{false};
  bool m_silkyCool{false};
  bool m_smartEye{false};
  bool m_unitChangeable{false};
  bool m_windOfMe{false};
  bool m_windOnMe{false};
  bool m_outSilent{false};
  uint8_t m_rateSelectLevels{0};
  bool m_swingUDAngle{false};
  bool m_swingLRAngle{false};
  bool m_breezeless{false};
  bool m_cascade{false};
  bool m_flash{false};
  bool m_ieco{false};
  uint8_t m_iecoNumber{1};
  bool m_anion{false};
  bool m_freshAir{false};
  bool m_customFanSpeed{false};
  bool m_breezeAwayDirection{false};
  bool m_sound{false};
  bool m_auxHeatMode{false};
  bool m_auxOnlyMode{false};
};

}  // namespace ac
}  // namespace midea
}  // namespace dudanov
