#pragma once
#include <cstdint>
#include <cstdio>
#include <string>

namespace dudanov {
namespace midea {
namespace ac {

// UNVERIFIED MAPPING of the numeric error code in status (0xC0) byte 16.
//
// The numeric code is not the code on the unit's display. This table combines:
//   * the numeric-code list in reneklootwijk/midea-uart (MIT, src/C0_Airco_parser.cpp), which
//     comes from the Midea app plugin, and
//   * the display codes in a Midea DC-inverter multi-split (R32) service manual, sections 10.1
//     (indoor) and 10.2 (outdoor), new style (EH/EL/EC/PC + hex) and old style (E0/E1/F0/P0 ...).
// The display column is filled in only where both sources describe the same fault. Codes and
// texts are model dependent: always verify against the unit's own display and service manual.
// See ERRORS.md for the full table and its sources.
struct ErrorCodeInfo {
  uint8_t code;
  const char *display;      // display code(s) on the unit, "" when no credible match
  const char *description;  // English description
};

static const ErrorCodeInfo ERROR_CODE_TABLE[] = {
    {1, "EH 0b / Eb", "Indoor PCB and display board communication error"},
    {2, "EH 00 / E0", "Indoor EEPROM parameter error"},
    {3, "EL 01 / E1", "Indoor and outdoor unit communication error"},
    {4, "EH 02", "Zero-crossing signal detection error"},
    {5, "EH 03 / E3", "Indoor fan speed out of range"},
    {6, "EC 52 / F2", "Condenser coil sensor T3 open or short circuit"},
    {7, "EC 53 / F1", "Outdoor ambient sensor T4 open or short circuit"},
    {8, "EC 54 / F3", "Compressor discharge sensor TP open or short circuit"},
    {9, "EC 51 / F4", "Outdoor EEPROM parameter error"},
    {10, "EH 60 / E4", "Indoor room sensor T1 open or short circuit"},
    {11, "EH 61 / E5", "Evaporator coil sensor T2 open or short circuit"},
    {12, "EC 07 / F5", "Outdoor fan speed out of range"},
    {13, "PC 00 / P0", "IPM malfunction or IGBT over-current protection"},
    {14, "PC 01 / P1", "Over or under voltage protection"},
    {15, "PC 02 / P2", "Compressor top or IPM high temperature protection"},
    {16, "PC 0L / P3", "Low ambient temperature protection"},
    {17, "PC 04 / P4", "Inverter compressor drive error"},
    {18, "", "Display board EEPROM error"},
    {21, "", "Outdoor coil temperature protection"},
    {23, "PC 06", "Compressor discharge high temperature protection"},
    {25, "", "Heating anti-cold-air (cold wind) protection"},
    {26, "PC 08 / F0", "Current overload protection"},
    {29, "", "Evaporator high or low temperature protection"},
    {30, "", "Condenser high or low temperature frequency limit"},
    {31, "", "Discharge high or low temperature protection"},
    {32, "", "Indoor and outdoor communication protocol mismatch"},
    {33, "EL 0C / EC", "Refrigerant leakage detection"},
};

inline const ErrorCodeInfo *findErrorCode(int code) {
  for (const auto &e : ERROR_CODE_TABLE)
    if (e.code == code)
      return &e;
  return nullptr;
}

/// Human-readable text for the numeric code, always including the raw number and "(unverified)".
inline std::string describeErrorCode(int code) {
  if (code < 0)
    return "Unknown";
  if (code == 0)
    return "No error";
  char buf[160];
  const ErrorCodeInfo *e = findErrorCode(code);
  if (e == nullptr)
    snprintf(buf, sizeof(buf), "Code %d: not in table (unverified)", code);
  else if (e->display[0] != '\0')
    snprintf(buf, sizeof(buf), "Code %d: %s, display %s (unverified)", code, e->description, e->display);
  else
    snprintf(buf, sizeof(buf), "Code %d: %s (unverified)", code, e->description);
  return buf;
}

}  // namespace ac
}  // namespace midea
}  // namespace dudanov
