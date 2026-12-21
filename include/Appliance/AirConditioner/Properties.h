#pragma once
#include "Frame/FrameData.h"
#include <cstdint>
#include <vector>

namespace dudanov {
namespace midea {
namespace ac {

// "New protocol" properties, read with 0xB1 and written with 0xB0.
// IDs, value encodings and the reply layout follow msmart-ng (MIT), msmart/device/AC/command.py
// (PropertyId, GetPropertiesCommand, SetPropertiesCommand, PropertiesResponse).
enum PropertyId : uint16_t {
  PROPERTY_SWING_UD_ANGLE = 0x0009,
  PROPERTY_SWING_LR_ANGLE = 0x000A,
  PROPERTY_BREEZELESS = 0x0018,
  PROPERTY_BUZZER = 0x001A,
  PROPERTY_SELF_CLEAN = 0x0039,
  PROPERTY_BREEZE_AWAY = 0x0042,
  PROPERTY_BREEZE_CONTROL = 0x0043,
  PROPERTY_RATE_SELECT = 0x0048,
  PROPERTY_FRESH_AIR = 0x004B,
  PROPERTY_BREEZE_AWAY_DIRECTION = 0x0058,
  PROPERTY_CASCADE = 0x0059,
  PROPERTY_FLASH = 0x0067,
  PROPERTY_OUT_SILENT = 0x00CD,
  PROPERTY_IECO = 0x00E3,
  PROPERTY_ANION = 0x021E,
  PROPERTY_SOUND = 0x022C,
};

/// Swing angle positions (msmart-ng AirConditioner.SwingAngle).
enum SwingAngle : uint8_t { SWING_ANGLE_OFF = 0, SWING_ANGLE_1 = 1, SWING_ANGLE_2 = 25, SWING_ANGLE_3 = 50,
                            SWING_ANGLE_4 = 75, SWING_ANGLE_5 = 100 };

/// Rate select / power limit (msmart-ng AirConditioner.RateSelect).
enum RateSelect : uint8_t { RATE_OFF = 100, RATE_GEAR_50 = 50, RATE_GEAR_75 = 75, RATE_LEVEL_1 = 1,
                            RATE_LEVEL_2 = 20, RATE_LEVEL_3 = 40, RATE_LEVEL_4 = 60, RATE_LEVEL_5 = 80 };

/// Breeze control modes (msmart-ng AirConditioner.BreezeMode), property 0x0043.
enum BreezeMode : uint8_t { BREEZE_OFF = 1, BREEZE_AWAY = 2, BREEZE_MILD = 3, BREEZELESS = 4 };

/// Cascade ("wind around") direction (msmart-ng AirConditioner.CascadeMode), property 0x0059.
/// Encoded as [on, direction]; decoded as direction when on, else 0.
enum CascadeMode : uint8_t { CASCADE_OFF = 0, CASCADE_UP = 1, CASCADE_DOWN = 2 };

/// Breeze away direction ("prevent straight wind select", msmart-ng BreezeAwayDirection), property 0x0058.
enum BreezeAwayDirection : uint8_t { BREEZE_AWAY_DIRECTION_OFF = 0, BREEZE_AWAY_DIRECTION_UP = 2,
                                     BREEZE_AWAY_DIRECTION_DOWN = 3 };

/// Fresh air fan speed 0..100 % (msmart-ng FreshAirFanSpeed: 0, 40, 60, 80, 100), property 0x004B.
/// Encoded as [on, speed, 0xFF]; decoded as speed when on, else 0.

/// Encode a logical value into the bytes the appliance expects for a property.
/// `value` is the logical value: bool for switches, a percentage/enum for selects.
/// `ieco_number` is only used for PROPERTY_IECO.
inline std::vector<uint8_t> encodeProperty(uint16_t id, int value, uint8_t ieco_number = 1) {
  switch (id) {
    case PROPERTY_BREEZE_AWAY:
      return {static_cast<uint8_t>(value ? 2 : 1)};
    case PROPERTY_CASCADE:
      return {static_cast<uint8_t>(value ? 1 : 0), static_cast<uint8_t>(value)};
    case PROPERTY_FRESH_AIR:
      return {static_cast<uint8_t>(value ? 1 : 0), static_cast<uint8_t>(value), 0xFF};
    case PROPERTY_IECO: {
      std::vector<uint8_t> v{0, ieco_number, static_cast<uint8_t>(value ? 1 : 0)};
      v.resize(13, 0);
      return v;
    }
    case PROPERTY_OUT_SILENT:
      return {static_cast<uint8_t>(value ? 3 : 0)};
    default:
      return {static_cast<uint8_t>(value)};
  }
}

/// Decode the property bytes from a reply into a logical value. Returns false when undecodable.
inline bool decodeProperty(uint16_t id, const uint8_t *data, uint8_t size, int &out) {
  if (size == 0)
    return false;
  switch (id) {
    case PROPERTY_BREEZELESS:
    case PROPERTY_FLASH:
    case PROPERTY_SELF_CLEAN:
    case PROPERTY_SOUND:
    case PROPERTY_ANION:
      out = data[0] ? 1 : 0;
      return true;
    case PROPERTY_BREEZE_AWAY:
      out = data[0] == 2;
      return true;
    case PROPERTY_BUZZER:
      return false;
    case PROPERTY_CASCADE:
      if (size < 2) return false;
      out = data[0] ? data[1] : 0;
      return true;
    case PROPERTY_FRESH_AIR:
      if (size < 2) return false;
      out = data[0] ? data[1] : 0;
      return true;
    case PROPERTY_IECO:
      if (size < 2) return false;
      out = data[1] ? 1 : 0;
      return true;
    case PROPERTY_OUT_SILENT:
      out = data[0] == 3;
      return true;
    default:
      out = data[0];
      return true;
  }
}

/// 0xB1 get-properties query (msmart-ng GetPropertiesCommand): B1, count, id LE..., message id, CRC.
/// Query one property per frame: midea-local notes devices answer an empty list if any requested id
/// is unsupported.
class GetPropertiesData : public FrameData {
 public:
  explicit GetPropertiesData(uint16_t id) : FrameData({0xB1, 0x01, static_cast<uint8_t>(id & 0xFF),
                                                       static_cast<uint8_t>(id >> 8), FrameData::m_getID()}) {
    this->appendCRC();
  }
};

/// 0xB0 set-properties command (msmart-ng SetPropertiesCommand): B0, count, id LE, len, value..., id, CRC.
class SetPropertiesData : public FrameData {
 public:
  SetPropertiesData(uint16_t id, const std::vector<uint8_t> &value) : FrameData({0xB0, 0x01}) {
    this->m_data.push_back(static_cast<uint8_t>(id & 0xFF));
    this->m_data.push_back(static_cast<uint8_t>(id >> 8));
    this->m_data.push_back(static_cast<uint8_t>(value.size()));
    this->m_data.insert(this->m_data.end(), value.begin(), value.end());
    this->m_data.push_back(FrameData::m_getID());
    this->appendCRC();
  }
};

/// One decoded entry of a 0xB0/0xB1 reply.
struct PropertyEntry {
  uint16_t id;
  uint8_t result;  // bit 0x10 set means the appliance rejected/does not support the property
  int value;
  bool valid;
};

/// Parse a 0xB0/0xB1 reply payload (payload[0] == 0xB0 or 0xB1, then count, then entries of
/// id_lo, id_hi, result, size, data...). Unknown sizes are skipped safely.
inline bool parsePropertiesReply(const FrameData &frame, std::vector<PropertyEntry> &out) {
  out.clear();
  const uint8_t *p = frame.data();
  const uint8_t n = frame.size();
  if (n < 2 || (p[0] != 0xB0 && p[0] != 0xB1) || !frame.hasValidCRC())
    return false;
  const uint8_t count = p[1];
  uint8_t i = 2;
  for (uint8_t c = 0; c < count; ++c) {
    if (i + 4 > n)
      break;
    PropertyEntry e{};
    e.id = static_cast<uint16_t>(p[i] | (uint16_t(p[i + 1]) << 8));
    e.result = p[i + 2];
    const uint8_t size = p[i + 3];
    if (i + 4 + size > n)
      break;
    e.valid = !(e.result & 0x10) && decodeProperty(e.id, p + i + 4, size, e.value);
    out.push_back(e);
    i += 4 + size;
  }
  return true;
}

}  // namespace ac
}  // namespace midea
}  // namespace dudanov
