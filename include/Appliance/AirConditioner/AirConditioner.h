#pragma once
#include "Helpers/Platform.h"
#include "Appliance/ApplianceBase.h"
#include "Appliance/AirConditioner/Capabilities.h"
#include "Appliance/AirConditioner/StatusData.h"
#include "Appliance/AirConditioner/DiagnosticData.h"
#include "Appliance/AirConditioner/Properties.h"
#include "Appliance/AirConditioner/ErrorCodes.h"
#include <string>
#include "Helpers/Helpers.h"

namespace dudanov {
namespace midea {
namespace ac {

// Air conditioner control command
struct Control {
  Optional<float> targetTemp{};
  Optional<Mode> mode{};
  Optional<Preset> preset{};
  Optional<FanMode> fanMode{};
  Optional<SwingMode> swingMode{};
  // Status-frame extras (msmart-ng SetStateCommand byte 9: purifier 0x20, aux heat 0x08).
  Optional<bool> purifier{};
  Optional<bool> auxHeat{};
  // Raw fan speed 1..100 (byte 3 & 0x7F); only for appliances reporting custom fan speed.
  Optional<uint8_t> fanSpeed{};
  // Aux heating mode (msmart-ng AuxHeatMode): off, heat + aux, aux only.
  Optional<AuxMode> auxMode{};
  // Temperature display unit on the appliance (byte 10, bit 0x04).
  Optional<bool> fahrenheit{};
};

using PropertyCallback = std::function<void(const PropertyEntry &)>;

class AirConditioner : public ApplianceBase {
 public:
  AirConditioner() : ApplianceBase(AIR_CONDITIONER) {}
  void m_setup() override;
  void m_onIdle() override { this->m_getStatus(); }
  void control(const Control &control);
  // Explicit opt-in query; one transmission, using the configured response timeout.
  // Returns false if another Group 7 query is already queued or awaiting a reply.
  // onData receives watts; onError runs if no valid reply arrives before the deadline.
  bool requestGroup7Power(std::function<void(float)> onData, Handler onError = nullptr);
  // Read-only diagnostic group query (groups 0,1,2,3,5,11; see DiagnosticData.h). Only one may be pending.
  bool requestDiagnosticGroup(uint8_t group, Handler onSuccess = nullptr, Handler onError = nullptr,
                              std::function<void(const DiagnosticReadings &)> onReadings = nullptr) {
    if (this->m_diagnosticPending || !isDiagnosticGroup(group))
      return false;
    this->m_diagnosticPending = true;
    const uint8_t selector = static_cast<uint8_t>(0x40 | group);
    FrameData query({0x41, 0x21, 0x01, selector, 0x00, 0x01});
    query.appendCRC();
    this->m_queueRequest(DEVICE_QUERY, std::move(query),
      [this, group, onReadings](FrameData data) -> ResponseStatus {
        if (data.size() < 5 || !data.hasValidCRC() || !isDiagnosticReply(group, data))
          return RESPONSE_WRONG;
        if (onReadings && !DiagnosticReadings::decode(group, data, this->m_diagnosticReadings))
          return RESPONSE_WRONG;
        return RESPONSE_OK;
      },
      [this, onSuccess, onReadings]() {
        this->m_diagnosticPending = false;
        if (onReadings) onReadings(this->m_diagnosticReadings);
        if (onSuccess) onSuccess();
      },
      [this, onError]() {
        this->m_diagnosticPending = false;
        if (onError) onError();
      }, 1);
    return true;
  }
  /// Read one new-protocol property (0xB1). Returns false while another property request is pending.
  bool requestProperty(uint16_t id, PropertyCallback onData, Handler onError = nullptr);
  /// Write one new-protocol property (0xB0). `value` is the logical value, encoded per msmart-ng.
  bool setPropertyValue(uint16_t id, int value, PropertyCallback onData = nullptr, Handler onError = nullptr);
  bool isPropertyPending() const { return this->m_propertyPending; }
  /// Error code from status byte 16 (msmart-ng StateResponse.error_code); -1 when unknown.
  int getErrorCode() const { return this->m_errorCode; }
  bool getFilterAlert() const { return this->m_filterAlert; }
  bool getApplianceError() const { return this->m_applianceError; }
  /// millis() of the last valid C0 status reply; 0 until the first one.
  uint32_t getLastStatusMillis() const { return this->m_lastStatusMillis; }
  bool getNaturalWind() const { return this->m_naturalWind; }
  bool getSmartEye() const { return this->m_smartEye; }
  bool getComfortMode() const { return this->m_comfortMode; }
  float getPmv() const { return this->m_pmv; }
  /// Query the appliance serial number / electronic ID (frame type 0x07, as the Wi-Fi dongle does
  /// at start-up). The reply layout is not documented: printable ASCII in the reply payload is
  /// returned. EXPERIMENTAL, unverified on hardware. Returns false while a query is pending.
  bool requestSerialNumber(std::function<void(const std::string &)> onData, Handler onError = nullptr);
  bool getPurifier() const { return this->m_purifier; }
  bool getAuxHeat() const { return this->m_auxHeat; }
  bool getIndependentAuxHeat() const { return this->m_independentAuxHeat; }
  AuxMode getAuxMode() const {
    return this->m_independentAuxHeat ? AUX_MODE_ONLY : (this->m_auxHeat ? AUX_MODE_HEAT : AUX_MODE_OFF);
  }
  /// Temperature display unit of the appliance: true = Fahrenheit.
  bool getFahrenheit() const { return this->m_fahrenheit; }
  bool getFollowMeActive() const { return this->m_followMeActive; }
  uint8_t getFanSpeed() const { return this->m_rawFanSpeed; }
  /// Session energy in kWh from Group 4 bytes 12..15 (msmart-ng current_energy); NaN until read.
  float getCurrentEnergyUsage() const { return this->m_currentEnergyUsage; }
  void setPowerState(bool state);
  bool getPowerState() const { return this->m_mode != Mode::MODE_OFF; }
  void togglePowerState() { this->setPowerState(this->m_mode == Mode::MODE_OFF); }
  float getTargetTemp() const { return this->m_targetTemp; }
  float getIndoorTemp() const { return this->m_indoorTemp; }
  float getOutdoorTemp() const { return this->m_outdoorTemp; }
  float getIndoorHum() const { return this->m_indoorHumidity; }
  float getPowerUsage() const { return this->m_powerUsage; }
  void setPowerFormat(PowerFormat format) { this->m_powerFormat = format; }
  PowerFormat getPowerFormat() const { return this->m_powerFormat; }
  /// Cumulative energy in kWh from the Group 4 reply; NaN until a valid reading arrives.
  float getTotalEnergyUsage() const { return this->m_totalEnergyUsage; }
  void setEnergyFormat(PowerFormat format) { this->m_energyFormat = format; }
  PowerFormat getEnergyFormat() const { return this->m_energyFormat; }
  Mode getMode() const { return this->m_mode; }
  SwingMode getSwingMode() const { return this->m_swingMode; }
  FanMode getFanMode() const { return this->m_fanMode; }
  Preset getPreset() const { return this->m_preset; }
  Display getLight() const { return this->m_light; }
  const Capabilities &getCapabilities() const { return this->m_capabilities; }
  void displayToggle() { this->m_displayToggle(); }
  /// Report an external room temperature in °C ("Follow Me"). Repeat at least every few minutes.
  /// While active, getIndoorTemp() returns the reported value, not the appliance's own sensor.
  void setFollowMeTemp(float temp);
 protected:
  void m_getPowerUsage();
  void m_getCapabilities();
  void m_getStatus();
  void m_setStatus(StatusData status);
  void m_processPendingControl();
  void m_displayToggle();
  ResponseStatus m_readStatus(FrameData data);
  Capabilities m_capabilities{};
  Timer m_powerUsageTimer;
  float m_indoorHumidity{};
  float m_indoorTemp{};
  float m_outdoorTemp{};
  float m_targetTemp{};
  float m_powerUsage{};
  PowerFormat m_powerFormat{POWER_FORMAT_BCD};
  PowerFormat m_energyFormat{POWER_FORMAT_BCD};
  float m_totalEnergyUsage{NAN};
  float m_currentEnergyUsage{NAN};
  int m_errorCode{-1};
  bool m_filterAlert{};
  bool m_purifier{};
  bool m_auxHeat{};
  bool m_independentAuxHeat{};
  bool m_followMeActive{};
  bool m_fahrenheit{};
  bool m_applianceError{};
  bool m_naturalWind{};
  bool m_smartEye{};
  bool m_comfortMode{};
  float m_pmv{NAN};
  bool m_serialPending{};
  uint32_t m_lastStatusMillis{};
  std::string m_serial{};
  uint8_t m_rawFanSpeed{};
  bool m_propertyPending{};
  std::vector<PropertyEntry> m_propertyEntries{};
  bool m_queueProperty(FrameType type, FrameData frame, uint16_t id, PropertyCallback onData, Handler onError);
  Display m_light{};
  Mode m_mode{Mode::MODE_OFF};
  Preset m_preset{Preset::PRESET_NONE};
  FanMode m_fanMode{FanMode::FAN_AUTO};
  SwingMode m_swingMode{SwingMode::SWING_OFF};
  Preset m_lastPreset{Preset::PRESET_NONE};
  StatusData m_status{};
  bool m_sendControl{};
  Control m_pendingControl{};
  bool m_hasPendingControl{};
  bool m_group7Pending{};
  bool m_diagnosticPending{};
  DiagnosticReadings m_diagnosticReadings{};
  float m_group7Power{};
};

}  // namespace ac
}  // namespace midea
}  // namespace dudanov
