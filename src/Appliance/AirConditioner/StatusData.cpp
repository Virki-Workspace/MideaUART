#include "Appliance/AirConditioner/StatusData.h"
#include <limits>
#include <cmath>

namespace dudanov {
namespace midea {
namespace ac {

float StatusData::getTargetTemp() const {
  uint8_t tmp = this->m_getValue(2, 15) + 16;
  uint8_t tmpNew = this->m_getValue(13, 31);
  if (tmpNew)
    tmp = tmpNew + 12;
  float temp = static_cast<float>(tmp);
  if (this->m_getValue(2, 16))
    temp += 0.5F;
  return temp;
}

void StatusData::setTargetTemp(float temp) {
  if (!std::isfinite(temp) || temp < 12.0F || temp > 43.0F)
    return;
  uint8_t tmp = static_cast<uint8_t>(temp * 4.0F) + 1;
  uint8_t integer = tmp / 4;
  this->m_setValue(18, integer - 12, 31);
  integer -= 16;
  if (integer < 1 || integer > 14)
    integer = 1;
  this->m_setValue(2, ((tmp & 2) << 3) | integer, 31);
}

static float getTemp(int integer, int decimal, bool fahrenheits) {
  integer -= 50;
  if (!fahrenheits && decimal > 0)
    return static_cast<float>(integer / 2) + static_cast<float>(decimal) * ((integer >= 0) ? 0.1F : -0.1F);
  if (decimal >= 5)
    return static_cast<float>(integer / 2) + ((integer >= 0) ? 0.5F : -0.5F);
  return static_cast<float>(integer) * 0.5F;
}
float StatusData::getIndoorTemp() const { return getTemp(this->m_getValue(11), this->m_getValue(15, 15), this->isFahrenheits()); }
float StatusData::getOutdoorTemp() const { return getTemp(this->m_getValue(12), this->m_getValue(15, 15, 4), this->isFahrenheits()); }
float StatusData::getHumiditySetpoint() const { return static_cast<float>(this->m_getValue(19, 127)); }

Mode StatusData::getMode() const { return this->m_getPower() ? this->getRawMode() : Mode::MODE_OFF; }

void StatusData::setMode(Mode mode) {
  if (mode != Mode::MODE_OFF) {
    this->m_setPower(true);
    this->m_setValue(2, mode, 7, 5);
  } else {
    this->m_setPower(false);
  }
}

FanMode StatusData::getFanMode() const {
  //some ACs return 30 for LOW and 50 for MEDIUM. Note though, in appMode, this device still uses 40/60
  uint8_t fanMode = this->m_getValue(3);
  if (fanMode == 30) {
    fanMode = FAN_LOW;
  } else if (fanMode == 50) {
    fanMode = FAN_MEDIUM;
  }
  return static_cast<FanMode>(fanMode); 
}

Preset StatusData::getPreset() const {
  if (this->m_getEco())
    return Preset::PRESET_ECO;
  if (this->m_getTurbo())
    return Preset::PRESET_TURBO;
  if (this->m_getSleep())
    return Preset::PRESET_SLEEP;
  if (this->m_getFreezeProtection())
    return Preset::PRESET_FREEZE_PROTECTION;
  return Preset::PRESET_NONE;
}

void StatusData::setPreset(Preset preset) {
  this->m_setEco(false);
  this->m_setSleep(false);
  this->m_setTurbo(false);
  this->m_setFreezeProtection(false);
  switch (preset) {
    case Preset::PRESET_NONE:
      break;
    case Preset::PRESET_ECO:
      this->m_setEco(true);
      break;
    case Preset::PRESET_TURBO:
      this->m_setTurbo(true);
      break;
    case Preset::PRESET_SLEEP:
      this->m_setSleep(true);
      break;
    case Preset::PRESET_FREEZE_PROTECTION:
      this->m_setFreezeProtection(true);
      break;
    default:
      break;
  }
}

static uint8_t bcd2u8(uint8_t bcd) { return 10 * (bcd >> 4) + (bcd & 15); }

float StatusData::getPowerUsage(PowerFormat format) const {
  if (!this->hasPowerInfo())
    return std::numeric_limits<float>::quiet_NaN();
  const uint8_t *p = this->m_data.data() + 16;
  uint32_t power;
  if (format == POWER_FORMAT_BINARY)
    power = (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2];
  else if (format == POWER_FORMAT_LENIENT_BCD)
    power = 10000u * (10u * (p[0] >> 4) + (p[0] & 15)) + 100u * (10u * (p[1] >> 4) + (p[1] & 15)) +
            (10u * (p[2] >> 4) + (p[2] & 15));
  else
    power = 10000u * bcd2u8(p[0]) + 100u * bcd2u8(p[1]) + bcd2u8(p[2]);
  return static_cast<float>(power) * 0.1F;
}

static float decodeEnergy(const uint8_t *p, PowerFormat format);

float StatusData::getTotalEnergyUsage(PowerFormat format) const {
  if (!this->hasPowerInfo())
    return std::numeric_limits<float>::quiet_NaN();
  return decodeEnergy(this->m_data.data() + 4, format);
}

float StatusData::getCurrentEnergyUsage(PowerFormat format) const {
  if (!this->hasPowerInfo() || this->m_data.size() < 17)
    return std::numeric_limits<float>::quiet_NaN();
  return decodeEnergy(this->m_data.data() + 12, format);
}

static float decodeEnergy(const uint8_t *p, PowerFormat format) {
  if (format == POWER_FORMAT_BINARY) {
    const uint32_t energy = (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3];
    return static_cast<float>(energy) * 0.1F;
  }
  uint32_t energy = 0;
  for (uint8_t i = 0; i < 4; ++i) {
    if (format == POWER_FORMAT_LENIENT_BCD) {
      energy = 100u * energy + 10u * (p[i] >> 4) + (p[i] & 15);
      continue;
    }
    // A non-decimal digit means the counter is not BCD: report unknown rather than a wrong total.
    if ((p[i] >> 4) > 9 || (p[i] & 15) > 9)
      return std::numeric_limits<float>::quiet_NaN();
    energy = 100u * energy + bcd2u8(p[i]);
  }
  return static_cast<float>(energy) * 0.01F;
}

}  // namespace ac
}  // namespace midea
}  // namespace dudanov
