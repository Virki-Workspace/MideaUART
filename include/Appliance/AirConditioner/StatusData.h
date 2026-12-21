#pragma once
#include "Helpers/Platform.h"
#include "Frame/FrameData.h"
#include <cmath>

namespace dudanov {
namespace midea {
namespace ac {

/// Enum for all modes a Midea device can be in.
enum Mode : uint8_t {
  ///
  MODE_OFF,
  /// The Midea device is set to automatically change the heating/cooling cycle
  MODE_AUTO,
  /// The Midea device is manually set to cool mode (not in auto mode!)
  MODE_COOL,
  /// The Midea device is manually set to dry mode
  MODE_DRY,
  /// The Midea device is manually set to heat mode (not in auto mode!)
  MODE_HEAT,
  /// The Midea device is manually set to fan only mode
  MODE_FAN_ONLY,
};

/// Enum for all modes a Midea fan can be in
enum FanMode : uint8_t {
  /// The fan mode is set to Auto
  FAN_AUTO = 102,
  /// The fan mode is set to Silent
  FAN_SILENT = 20,
  /// The fan mode is set to Low
  FAN_LOW = 40,
  /// The fan mode is set to Medium
  FAN_MEDIUM = 60,
  /// The fan mode is set to High
  FAN_HIGH = 80,
  /// The fan mode is set to Turbo
  FAN_TURBO = 100,
};

/// Enum for all modes a Midea swing can be in
enum SwingMode : uint8_t {
  /// The sing mode is set to Off
  SWING_OFF = 0b0000,
  /// The fan mode is set to Both
  SWING_BOTH = 0b1111,
  /// The fan mode is set to Vertical
  SWING_VERTICAL = 0b1100,
  /// The fan mode is set to Horizontal
  SWING_HORIZONTAL = 0b0011,
};

/// Enum for all presets a Midea can be in
enum Preset : uint8_t {
  /// None preset
  PRESET_NONE,
  /// The SLEEP preset
  PRESET_SLEEP,
  /// The TURBO preset
  PRESET_TURBO,
  /// The ECO preset
  PRESET_ECO,
  /// The FREEZE_PROTECTION preset
  PRESET_FREEZE_PROTECTION,
};

/// Group 4 power encoding. BCD preserves existing behavior.
/// BCD: strict, NaN on a non-decimal nibble. BINARY: big-endian x0.1.
/// LENIENT_BCD: 10*hi+lo per byte without validation, as msmart-ng / midea_ac decode_bcd does
/// (its sample 00 56 4A 02 reads 5650.02 kWh).
enum PowerFormat : uint8_t { POWER_FORMAT_BCD, POWER_FORMAT_BINARY, POWER_FORMAT_LENIENT_BCD };

/// Auxiliary heating mode (msmart-ng AirConditioner.AuxHeatMode).
/// AUX_HEAT: heat pump plus electric aux heater (set: byte 9 bit 0x08; read: byte 9 bit 0x08).
/// AUX_ONLY: electric aux heater without the heat pump ("independent aux heat";
///           set: byte 22 bit 0x08; read: byte 8 bit 0x40).
enum AuxMode : uint8_t { AUX_MODE_OFF = 0, AUX_MODE_HEAT = 1, AUX_MODE_ONLY = 2 };

/// Display status, as reported by compatible appliances.
enum Display : uint8_t { DISPLAY_OFF = 7, DISPLAY_ON = 0 };

class StatusData : public FrameData {
 public:
  StatusData() : FrameData({0x40, 0x00, 0x00, 0x00, 0x7F, 0x7F, 0x00, 0x00, 0x00, 0x00,
                            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                            0x00, 0x00, 0x00, 0x00}) {}
  StatusData(const FrameData &data) : FrameData(data) {}

  /// Copy status from another StatusData
  void copyStatus(const StatusData &p) {
    if (p.size() < 11 || this->m_data.size() < 11)
      return;
    memcpy(this->m_data.data() + 1, p.data() + 1, 10);
  }

  /* TARGET TEMPERATURE */
  float getTargetTemp() const;
  void setTargetTemp(float temp);

  /* MODE */
  Mode getRawMode() const { return static_cast<Mode>(this->m_getValue(2, 7, 5)); }
  Mode getMode() const;
  void setMode(Mode mode);

  /* FAN SPEED */
  FanMode getFanMode() const;
  void setFanMode(FanMode mode) { this->m_setValue(3, mode); };

  /* SWING MODE */
  SwingMode getSwingMode() const { return static_cast<SwingMode>(this->m_getValue(7, 15)); }
  void setSwingMode(SwingMode mode) { this->m_setValue(7, 0x30 | mode); }

  /* INDOOR TEMPERATURE */
  float getIndoorTemp() const;

  /* OUTDOOR TEMPERATURE */
  float getOutdoorTemp() const;

  /* HUMIDITY SETPOINT */
  float getHumiditySetpoint() const;

  /* PRESET */
  Preset getPreset() const;
  void setPreset(Preset preset);
  void clearPowerSaving() { this->m_setMask(8, false, 0x08); }

  /* POWER USAGE */
  float getPowerUsage(PowerFormat format = POWER_FORMAT_BCD) const;

  /* TOTAL ENERGY */
  /// Cumulative energy in kWh (Group 4, bytes 4-7): BCD in 0.01 kWh steps, binary in 0.1 kWh steps.
  /// NaN if this is not a Group 4 reply, or if a BCD counter holds a non-decimal digit.
  float getTotalEnergyUsage(PowerFormat format = POWER_FORMAT_BCD) const;

  /* CURRENT (SESSION) ENERGY */
  /// Energy of the current run in kWh (Group 4, bytes 12-15), same encoding as the total counter.
  float getCurrentEnergyUsage(PowerFormat format = POWER_FORMAT_BCD) const;

  /* ERROR CODE */
  /// Appliance error code from the status reply (byte 16, as msmart-ng StateResponse). 0 means no error.
  /// Returns -1 when the reply is too short to carry it.
  int getErrorCode() const { return this->m_data.size() > 16 ? this->m_getValue(16) : -1; }

  /* APPLIANCE ERROR FLAG */
  /// Raw "in error" flag, byte 1 bit 0x80 (reneklootwijk/midea-uart A0/C0 parsers, juchong/MideaUART).
  /// On some multi-zone systems it is set while byte 16 stays 0, e.g. on an indoor unit whose mode
  /// conflicts with another unit (juchong/esphome-midea observation); its meaning is not universal.
  bool getApplianceError() const { return this->m_getValue(1, 0x80); }

  /* EXTENDED READ-ONLY STATUS (midea-local XC0MessageBody; juchong/MideaUART "corroborated") */
  /// Natural wind, byte 9 bit 0x02.
  bool getNaturalWind() const { return this->m_getValue(9, 0x02); }
  /// Smart eye, byte 8 bit 0x40. msmart-ng reads the same bit as "independent aux heat" (aux only);
  /// on units whose 0xB5 report lists the aux-only mode, use the aux mode instead.
  bool getSmartEye() const { return this->m_getValue(8, 0x40); }
  /// Comfort mode, byte 22 bit 0x01 (only in long status replies).
  bool getComfortMode() const { return this->m_data.size() > 22 && this->m_getValue(22, 0x01); }
  /// PMV ("predicted mean vote") comfort value, byte 14 low nibble: 0 = off (NaN), else n * 0.5 - 3.5.
  float getPmv() const {
    const uint8_t n = this->m_getValue(14, 0x0F);
    return n == 0 ? NAN : static_cast<float>(n) * 0.5F - 3.5F;
  }

  /* FILTER ALERT */
  /// Filter cleaning reminder (byte 13, bit 0x20, as msmart-ng StateResponse).
  bool getFilterAlert() const { return this->m_data.size() > 13 && this->m_getValue(13, 0x20); }

  /* PURIFIER / ANION (ionizer) */
  bool getPurifier() const { return this->m_getValue(9, 0x20); }
  void setPurifier(bool state) { this->m_setMask(9, state, 0x20); }

  /* AUXILIARY (ELECTRIC) HEATING */
  bool getAuxHeat() const { return this->m_getValue(9, 0x08); }
  void setAuxHeat(bool state) { this->m_setMask(9, state, 0x08); }
  bool getIndependentAuxHeat() const { return this->m_getValue(8, 0x40); }
  /// Write side of "independent aux heat" (msmart-ng SetStateCommand byte 22, bit 0x08).
  void setIndependentAuxHeat(bool state) {
    if (this->m_data.size() > 22)
      this->m_setMask(22, state, 0x08);
  }
  AuxMode getAuxMode() const {
    if (this->getIndependentAuxHeat())
      return AUX_MODE_ONLY;
    return this->getAuxHeat() ? AUX_MODE_HEAT : AUX_MODE_OFF;
  }
  /// Set the aux mode in an outgoing SET_STATUS frame, the way msmart-ng SetStateCommand does.
  /// Byte 8 bit 0x40 is a read-only status bit; neither msmart-ng nor midea-local sends it.
  void setAuxMode(AuxMode mode) {
    this->m_setMask(8, false, 0x40);
    this->setAuxHeat(mode == AUX_MODE_HEAT);
    this->setIndependentAuxHeat(mode == AUX_MODE_ONLY);
  }

  /* FOLLOW ME flag */
  bool getFollowMeActive() const { return this->m_getValue(8, 0x80); }

  /* RAW FAN SPEED (0..100, 102 = auto) */
  uint8_t getRawFanSpeed() const { return this->m_getValue(3, 0x7F); }
  void setRawFanSpeed(uint8_t value) { this->m_setValue(3, value); }

  void setBeeper(bool state) {
    this->m_setMask(1, true, 2);
    this->m_setMask(1, state, 64);
  }

  Display getLight() const { return static_cast<Display>(this->m_getValue(14, 7, 4)); }

  /// Temperature display unit of the appliance (byte 10, bit 0x04). Temperatures in the frames stay Celsius-coded.
  bool isFahrenheits() const { return this->m_getValue(10, 4); }
  void setFahrenheits(bool state) { this->m_setMask(10, state, 4); }

 protected:
  /* POWER */
  bool m_getPower() const { return this->m_getValue(1, 1); }
  void m_setPower(bool state) { this->m_setMask(1, state, 1); }
  /* ECO MODE */
  bool m_getEco() const { return this->m_getValue(9, 16); }
  void m_setEco(bool state) { this->m_setMask(9, state, 128); }
  /* TURBO MODE */
  bool m_getTurbo() const { return this->m_getValue(8, 32) || this->m_getValue(10, 2); }
  void m_setTurbo(bool state) {
    this->m_setMask(8, state, 32);
    this->m_setMask(10, state, 2);
  }
  /* FREEZE PROTECTION */
  bool m_getFreezeProtection() const { return this->m_getValue(21, 128); }
  void m_setFreezeProtection(bool state) { this->m_setMask(21, state, 128); }
  /* SLEEP MODE */
  bool m_getSleep() const { return this->m_getValue(10, 1); }
  void m_setSleep(bool state) { this->m_setMask(10, state, 1); }
};


class QueryStateData : public FrameData {
 public:
  QueryStateData() : FrameData({0x41, 0x81, 0x00, 0xFF, 0x03, 0xFF, 0x00, 0x02, 0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                0x03, FrameData::m_getID()}) { this->appendCRC(); }
};

class QueryPowerData : public FrameData {
 public:
  QueryPowerData() : FrameData({0x41, 0x21, 0x01, 0x44, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                0x00, 0x04, FrameData::m_getID()}) { this->appendCRC(); }
};

class DisplayToggleData : public FrameData {
 public:
  DisplayToggleData() : FrameData({0x41, 0x61, 0x00, 0xFF, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00,
                                   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                   0x00, FrameData::m_getRandom()}) { this->appendCRC(); }
};

// Reports an external room temperature ("Follow Me"). The appliance enables Follow Me by itself,
// replies with a regular status frame and falls back to its own sensor after about 7 minutes
// without a new report, so callers must repeat it periodically (like the IR remote does).
// While Follow Me is active, the indoor temperature in status replies is the reported value,
// not the appliance's own sensor. Switching the appliance off clears Follow Me.
// Temperature byte: celsius * 2 + 50 (0.5 °C resolution). One tested unit clamped values to
// about -9 .. 70 °C and ignored 0xFF.
class FollowMeData : public FrameData {
 public:
  FollowMeData(uint8_t encodedTemp, bool beeper)
      : FrameData({0x41, static_cast<uint8_t>(beeper ? 0x61 : 0x21), 0x00, 0xFF, 0x01, encodedTemp, 0x00, 0x00, 0x00,
                   0x00, 0x00, 0x00, 0x00, FrameData::m_getID()}) {
    this->appendCRC();
  }
};

class GetCapabilitiesData : public FrameData {
 public:
  GetCapabilitiesData() : FrameData({0xB5, 0x01, 0x11}) { this->appendCRC(); }
};

class GetCapabilitiesSecondData : public FrameData {
 public:
  GetCapabilitiesSecondData() : FrameData({0xB5, 0x01, 0x01, 0x00}) { this->appendCRC(); }
};

}  // namespace ac
}  // namespace midea
}  // namespace dudanov
