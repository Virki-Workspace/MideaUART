#pragma once
#include "Frame/FrameData.h"
#include <cmath>

namespace dudanov {
namespace midea {
namespace ac {

// Diagnostic ("C1 group") fields. Byte offsets are frame payload offsets (payload[0] == 0xC1).
// Sources (all MIT licensed):
//  - groups 1..3: midea-local AC XC141/XC142/XC143 bodies, msmart-ng Group1/Group2Response
//  - group 0: midea-local XC140 body (operating time counters)
//  - group 5: msmart-ng Group5Response (humidity, outdoor fan, defrost)
//  - group 11: msmart-ng Group11Response (louver angles)
enum DiagnosticField : uint8_t {
  // group 1
  COMPRESSOR_FREQUENCY,
  TARGET_COMPRESSOR_FREQUENCY,
  COMPRESSOR_CURRENT,
  COMPRESSOR_VOLTAGE,
  INDOOR_AMBIENT_TEMPERATURE,
  INDOOR_COIL_TEMPERATURE,
  OUTDOOR_COIL_TEMPERATURE,
  OUTDOOR_AMBIENT_TEMPERATURE,
  DISCHARGE_TEMPERATURE,
  // group 2
  TARGET_INDOOR_FAN_SPEED,
  INDOOR_FAN_SPEED,
  WATER_PUMP_RUNNING,
  // group 3
  OUTDOOR_FAN_SPEED,
  // group 0
  POWER_ON_TIME_HOURS,
  TOTAL_OPERATING_TIME_HOURS,
  CURRENT_OPERATING_TIME_HOURS,
  // group 5
  MEASURED_INDOOR_HUMIDITY,
  DEFROST_ACTIVE,
  OUTDOOR_FAN_SPEED_G5,
  // group 11
  HORIZONTAL_LOUVER_ANGLE,
  VERTICAL_LOUVER_ANGLE,
  DIAGNOSTIC_FIELD_COUNT
};

/// Groups that carry decodable readings, in polling order.
static const uint8_t DIAGNOSTIC_GROUPS[] = {1, 2, 3, 0, 5, 11};
static const uint8_t DIAGNOSTIC_GROUP_COUNT = sizeof(DIAGNOSTIC_GROUPS);

inline uint8_t diagnosticGroup(DiagnosticField field) {
  if (field <= DISCHARGE_TEMPERATURE)
    return 1;
  if (field <= WATER_PUMP_RUNNING)
    return 2;
  if (field == OUTDOOR_FAN_SPEED)
    return 3;
  if (field <= CURRENT_OPERATING_TIME_HOURS)
    return 0;
  if (field <= OUTDOOR_FAN_SPEED_G5)
    return 5;
  return 11;
}

inline bool isDiagnosticGroup(uint8_t group) {
  for (uint8_t g : DIAGNOSTIC_GROUPS)
    if (g == group)
      return true;
  return false;
}

inline uint8_t diagnosticMinimumSize(uint8_t group) {
  switch (group) {
    case 0: return 20;   // 19 data bytes + CRC
    case 1: return 16;
    case 2: return 10;
    case 3: return 12;
    case 5: return 12;
    case 11: return 14;
    default: return 0;
  }
}

/// True when a C1 reply belongs to the given group. Some appliances clear the 0x40 bit of the
/// group selector in the reply (see midea-local), so compare the low nibble as well.
inline bool isDiagnosticReply(uint8_t group, const FrameData &frame) {
  if (frame.size() < 5)
    return false;
  const auto *p = frame.data();
  if (p[0] != 0xC1 || p[1] != 0x21 || p[2] != 0x01)
    return false;
  return p[3] == (0x40 | group) || p[3] == group;
}

struct DiagnosticReadings {
  float values[DIAGNOSTIC_FIELD_COUNT];
  DiagnosticReadings() {
    for (float &value : values) value = NAN;
  }

  static float hours(uint16_t days, uint8_t h, uint8_t m, uint8_t s) {
    return days * 24.0f + h + m / 60.0f + s / 3600.0f;
  }

  static bool decode(uint8_t group, const FrameData &frame, DiagnosticReadings &out) {
    const uint8_t minimum = diagnosticMinimumSize(group);
    if (!minimum || frame.size() < minimum || !frame.hasValidCRC() || !isDiagnosticReply(group, frame))
      return false;
    const auto *p = frame.data();
    out = DiagnosticReadings{};
    switch (group) {
      case 1:
        out.values[COMPRESSOR_FREQUENCY] = p[4];
        out.values[TARGET_COMPRESSOR_FREQUENCY] = p[5];
        out.values[COMPRESSOR_CURRENT] = p[7];
        out.values[COMPRESSOR_VOLTAGE] = p[8];
        out.values[INDOOR_AMBIENT_TEMPERATURE] = (int(p[10]) - 30) / 2.0f;
        out.values[INDOOR_COIL_TEMPERATURE] = (int(p[11]) - 30) / 2.0f;
        out.values[OUTDOOR_COIL_TEMPERATURE] = (int(p[12]) - 50) / 2.0f;
        out.values[OUTDOOR_AMBIENT_TEMPERATURE] = (int(p[13]) - 50) / 2.0f;
        out.values[DISCHARGE_TEMPERATURE] = p[14];
        break;
      case 2:
        out.values[TARGET_INDOOR_FAN_SPEED] = 8.0f * p[4];
        out.values[INDOOR_FAN_SPEED] = 8.0f * p[5];
        out.values[WATER_PUMP_RUNNING] = (p[8] & 0x10) ? 1.0f : 0.0f;
        break;
      case 3:
        out.values[OUTDOOR_FAN_SPEED] = 8.0f * p[10];
        break;
      case 0:
        out.values[POWER_ON_TIME_HOURS] = hours((uint16_t(p[4]) << 8) | p[5], p[6], p[7], p[8]);
        out.values[TOTAL_OPERATING_TIME_HOURS] = hours((uint16_t(p[9]) << 8) | p[10], p[11], p[12], p[13]);
        out.values[CURRENT_OPERATING_TIME_HOURS] = hours((uint16_t(p[14]) << 8) | p[15], p[16], p[17], p[18]);
        break;
      case 5:
        if (p[4] != 0)
          out.values[MEASURED_INDOOR_HUMIDITY] = p[4];
        out.values[OUTDOOR_FAN_SPEED_G5] = 8.0f * p[8];
        out.values[DEFROST_ACTIVE] = p[10] ? 1.0f : 0.0f;
        break;
      case 11:
        out.values[HORIZONTAL_LOUVER_ANGLE] = p[9];
        out.values[VERTICAL_LOUVER_ANGLE] = p[12];
        break;
      default:
        return false;
    }
    return true;
  }
};

}  // namespace ac
}  // namespace midea
}  // namespace dudanov
