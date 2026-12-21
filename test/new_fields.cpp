#include <cassert>
#include <cstdio>
#include <deque>
#include <sstream>
#include <tuple>
#include "Appliance/AirConditioner/AirConditioner.h"
#include <cmath>
#include <string>

using namespace dudanov::midea;
unsigned long test_millis = 0;

struct FakeStream : Stream {
  std::deque<uint8_t> rx;
  std::vector<std::vector<uint8_t>> tx;
  int available() override { return rx.size(); }
  int read() override { auto value = rx.front(); rx.pop_front(); return value; }
  int peek() override { return rx.front(); }
  size_t write(uint8_t value) override { return write(&value, 1); }
  size_t write(const uint8_t *data, size_t size) override {
    tx.emplace_back(data, data + size);
    return size;
  }
  void flush() override {}
  void inject(const std::vector<uint8_t> &frame) { rx.insert(rx.end(), frame.begin(), frame.end()); }
  void inject(const FrameData &payload, uint8_t type = DEVICE_QUERY) {
    Frame frame(0xAC, 3, type, payload);
    inject(std::vector<uint8_t>(frame.data(), frame.data() + frame.size()));
  }
};

struct TestAC : ac::AirConditioner {
  // Tests enqueue requests explicitly; disable background capability/power/status polling.
  void m_setup() override {}
  void m_onIdle() override {}
  void status(Handler success, Handler error) {
    m_queueRequest(DEVICE_QUERY, ac::QueryStateData{},
                  [this](FrameData data) { return m_readStatus(data); }, success, error);
  }
  ResponseStatus parse(FrameData data) { return m_readStatus(data); }
  std::vector<uint8_t> cached() const { return {m_status.data(), m_status.data() + m_status.size()}; }
  bool controlPending() const { return m_sendControl; }
  bool readCaps(const FrameData &d) { return m_capabilities.read(d); }
  auto state() const {
    return std::make_tuple(getMode(), getTargetTemp(), getIndoorTemp(), getOutdoorTemp(),
                           getFanMode(), getSwingMode(), getPreset(), getIndoorHum());
  }
};

std::vector<uint8_t> bytes(const char *hex) {
  std::istringstream input(hex);
  unsigned int value;
  std::vector<uint8_t> result;
  while (input >> std::hex >> value) result.push_back(value);
  return result;
}

FrameData payload(const std::vector<uint8_t> &frame) {
  return FrameData(frame.data() + 10, frame.size() - 11);
}

bool valid_checksum(const FrameData &data) {
  unsigned int sum = 0;
  for (size_t i = 0; i < data.size(); ++i) sum += data.data()[i];
  return data.size() != 0 && (sum & 255) == 0;
}

struct Fixture {
  FakeStream stream;
  TestAC device;
  int publications = 0;
  int accepted = 0;
  int failed = 0;

  Fixture() {
    device.addOnStateCallback([this]() { ++publications; });
    device.setStream(&stream);
    device.setPeriod(1);
    device.setTimeout(100);
    device.setNumAttempts(3);
    device.setup();
    tick();
    tick();
    stream.tx.clear();
  }
  void tick(unsigned long ms = 1) { test_millis += ms; device.loop(); }
  void query() {
    device.status([this]() { ++accepted; }, [this]() { ++failed; });
    tick();
  }
};


static FrameData withCRC(const char *hex) {
  auto b = bytes(hex);
  FrameData f(b.data(), b.size());
  if (!f.hasValidCRC()) f.appendCRC();
  return f;
}
static bool near(float a, float b, float eps = 0.01f) { return std::fabs(a - b) < eps; }

// msmart-ng tests (MIT, Tucker Kern): group 5 defrost/humidity frames.
void test_group5() {
  ac::DiagnosticReadings r;
  assert(ac::DiagnosticReadings::decode(5, withCRC("c1 21 01 45 1e 4f 2b 5e 00 3c 01 00 00 00 69 29 00 cf 7e 00 01 bb 38"), r));
  assert(r.values[ac::DEFROST_ACTIVE] == 1.0f);
  assert(ac::DiagnosticReadings::decode(5, withCRC("c1 21 01 45 1e 4d cf 5e 61 1f 00 00 00 00 52 ad 29 00 cf 7e 00 02"), r));
  assert(r.values[ac::DEFROST_ACTIVE] == 0.0f && r.values[ac::OUTDOOR_FAN_SPEED_G5] == 0x61 * 8.0f);
  const auto full = bytes("aa 20 ac 00 00 00 00 00 03 03 c1 21 01 45 3f 54 6c 00 5d 0a 00 00 00 de 1f 00 00 ba 9a 00 04 af 9c");
  FrameData p = payload(full);
  assert(p.hasValidCRC());
  assert(ac::DiagnosticReadings::decode(5, p, r));
  assert(r.values[ac::MEASURED_INDOOR_HUMIDITY] == 63.0f);
}

void test_groups_0_2_11() {
  ac::DiagnosticReadings r;
  // Group 0 (midea-local XC140 layout): 1 day 2:30:00 power-on, 10 days total, 0:45 current.
  assert(ac::DiagnosticReadings::decode(0, withCRC("c1 21 01 40 00 01 02 1e 00 00 0a 00 00 00 00 00 00 2d 00"), r));
  assert(near(r.values[ac::POWER_ON_TIME_HOURS], 26.5f));
  assert(near(r.values[ac::TOTAL_OPERATING_TIME_HOURS], 240.0f));
  assert(near(r.values[ac::CURRENT_OPERATING_TIME_HOURS], 0.75f));
  assert(ac::DiagnosticReadings::decode(2, withCRC("c1 21 01 42 34 35 00 00 10 00 00 00 00 00 00 00 00 00 00 00"), r));
  assert(r.values[ac::WATER_PUMP_RUNNING] == 1.0f && r.values[ac::INDOOR_FAN_SPEED] == 0x35 * 8.0f);
  assert(ac::DiagnosticReadings::decode(11, withCRC("c1 21 01 4b 00 64 00 64 00 48 64 00 f0 00 00 00 00 00 00 00"), r));
  assert(r.values[ac::HORIZONTAL_LOUVER_ANGLE] == 0x48 && r.values[ac::VERTICAL_LOUVER_ANGLE] == 0xf0);
  // Replies without the 0x40 bit are accepted; wrong group is rejected.
  assert(ac::DiagnosticReadings::decode(11, withCRC("c1 21 01 0b 00 64 00 64 00 48 64 00 f0 00 00 00 00 00 00 00"), r));
  assert(!ac::DiagnosticReadings::decode(5, withCRC("c1 21 01 4b 00 64 00 64 00 48 64 00 f0 00 00 00 00 00 00 00"), r));
  assert(!ac::isDiagnosticGroup(4) && !ac::isDiagnosticGroup(7) && ac::isDiagnosticGroup(11));
}

// msmart-ng tests: group 4 energy (total, current, real-time power).
void test_group4_energy() {
  ac::StatusData a = payload(bytes("aa 20 ac 00 00 00 00 00 02 03 c1 21 01 44 00 56 4a 02 64 00 00 00 00 14 ae 00 00 00 00 00 04 1a 22"));
  assert(std::isnan(a.getTotalEnergyUsage()));  // strict BCD rejects 0x4A
  assert(near(a.getTotalEnergyUsage(ac::POWER_FORMAT_LENIENT_BCD), 5650.02f, 0.05f));
  assert(near(a.getCurrentEnergyUsage(ac::POWER_FORMAT_LENIENT_BCD), 1514.0f, 0.05f));
  ac::StatusData b = payload(bytes("aa 22 ac 00 00 00 00 00 08 03 c1 21 01 44 00 00 05 e0 00 00 00 00 00 00 00 06 00 0a eb 00 00 00 48 7a 5e"));
  assert(near(b.getTotalEnergyUsage(ac::POWER_FORMAT_BINARY), 150.4f, 0.05f));
  assert(near(b.getCurrentEnergyUsage(ac::POWER_FORMAT_BINARY), 0.6f, 0.05f));
  assert(near(b.getPowerUsage(ac::POWER_FORMAT_BINARY), 279.5f, 0.05f));
}

void test_status_extras() {
  std::vector<uint8_t> s(24, 0);
  s[0] = 0xC0; s[3] = 0x37; s[8] = 0xC0; s[9] = 0x28; s[13] = 0x20; s[16] = 0x26;
  ac::StatusData st(FrameData(s.data(), s.size()));
  assert(st.getErrorCode() == 0x26 && st.getFilterAlert() && st.getPurifier() && st.getAuxHeat());
  assert(st.getIndependentAuxHeat() && st.getFollowMeActive() && st.getRawFanSpeed() == 0x37);
  ac::StatusData set;
  set.setPurifier(true); set.setAuxHeat(true); set.setRawFanSpeed(42);
  assert(set.getPurifier() && set.getAuxHeat() && set.getRawFanSpeed() == 42);
  std::vector<uint8_t> shortFrame(14, 0); shortFrame[0] = 0xC0;
  assert(ac::StatusData(FrameData(shortFrame.data(), shortFrame.size())).getErrorCode() == -1);
}

void test_property_codec() {
  using namespace ac;
  assert((encodeProperty(PROPERTY_OUT_SILENT, 1) == std::vector<uint8_t>{3}));
  assert((encodeProperty(PROPERTY_BREEZE_AWAY, 0) == std::vector<uint8_t>{1}));
  auto ieco = encodeProperty(PROPERTY_IECO, 1, 8);
  assert(ieco.size() == 13 && ieco[0] == 0 && ieco[1] == 8 && ieco[2] == 1);
  assert((encodeProperty(PROPERTY_SWING_UD_ANGLE, 75) == std::vector<uint8_t>{75}));
  GetPropertiesData q(PROPERTY_OUT_SILENT);
  assert(q.data()[0] == 0xB1 && q.data()[1] == 1 && q.data()[2] == 0xCD && q.data()[3] == 0 && q.hasValidCRC());
  SetPropertiesData w(PROPERTY_SWING_LR_ANGLE, {50});
  assert(w.data()[0] == 0xB0 && w.data()[2] == 0x0A && w.data()[4] == 1 && w.data()[5] == 50 && w.hasValidCRC());
  // msmart-ng sample properties response and set acknowledgement.
  std::vector<PropertyEntry> e;
  FrameData resp = payload(bytes("aa 21 ac 00 00 00 00 00 03 03 b1 04 09 00 00 01 00 0a 00 00 01 00 15 00 00 01 2b 1e 02 00 00 00 5f a3"));
  assert(parsePropertiesReply(resp, e));
  assert(e.size() >= 3 && e[0].id == 0x09 && e[0].valid && e[0].value == 0 && e[1].id == 0x0A);
  FrameData ack = payload(bytes("aa 18 ac 00 00 00 00 00 03 02 b0 02 0a 00 00 01 32 09 00 11 01 00 00 89 a4"));
  assert(parsePropertiesReply(ack, e));
  assert(e.size() == 2 && e[0].id == 0x0A && e[0].valid && e[0].value == 50 && e[1].id == 0x09 && !e[1].valid);
}

void test_property_request_roundtrip() {
  Fixture f;
  int value = -1;
  assert(f.device.requestProperty(ac::PROPERTY_SWING_UD_ANGLE, [&](const ac::PropertyEntry &e) { value = e.valid ? e.value : -2; }));
  assert(!f.device.requestProperty(ac::PROPERTY_SWING_LR_ANGLE, nullptr));  // one at a time
  f.tick();
  assert(!f.stream.tx.empty());
  const auto &sent = f.stream.tx.back();
  assert(sent[10] == 0xB1 && sent[11] == 1 && sent[12] == 0x09 && sent[13] == 0x00);
  f.stream.inject(bytes("aa 21 ac 00 00 00 00 00 03 03 b1 04 09 00 00 01 00 0a 00 00 01 00 15 00 00 01 2b 1e 02 00 00 00 5f a3"));
  f.tick();
  assert(value == 0 && !f.device.isPropertyPending());
}


// msmart-ng tests (MIT): capability frames with aux heat modes, breeze away direction and cascade.
void test_capabilities_msmart() {
  // https://github.com/mill1000/midea-ac-py/issues/297#issuecomment-2622720960 (MODES = 9)
  ac::Capabilities c;
  c.read(payload(bytes("aa 29 ac 00 00 00 00 00 03 03 b5 05 14 02 01 09 15 02 01 02 1a 02 01 01 25 02 07 20 3c 20 3c 20 3c 00 34 02 01 01 01 00 7b 1d")));
  assert(c.supportAuxHeatMode() && c.supportAuxOnlyMode());
  assert(c.supportHeatMode() && c.supportCoolMode() && c.supportDryMode() && c.supportAutoMode());
  c.read(payload(bytes("aa 2f ac 00 00 00 00 00 03 03 b5 08 10 02 01 05 1f 02 01 00 30 00 01 00 13 02 01 00 19 02 01 01 39 00 01 00 93 00 01 01 94 00 01 01 00 00 95 ca")));
  assert(c.electricAuxHeating() && c.supportAuxHeatMode());
  // https://github.com/mill1000/midea-ac-py/issues/359#issuecomment-3028509967
  ac::Capabilities d;
  d.read(payload(bytes("aa 3b ac 00 00 00 00 00 03 03 b5 0a 1e 02 01 01 13 02 01 01 22 02 01 00 19 02 01 00 39 00 01 01 58 00 01 02 42 00 01 01 59 00 01 01 09 00 01 01 0a 00 01 01 00 00 00 00 00 00 cf bf")));
  assert(d.supportBreezeAwayDirection() && d.supportCascade() && d.supportBreezeAway());
  assert(d.supportFahrenheit());          // 0x0222 = 0 -> unit changeable (msmart-ng fahrenheit)
  assert(!d.supportAuxHeatMode() && !d.supportAuxOnlyMode());
  // Original dudanov MODES values 0..3 are unchanged by the msmart-ng table.
  const char *modes[] = {"00", "01", "02", "03"};
  const bool expect[4][4] = {{0, 1, 1, 1}, {1, 1, 1, 1}, {1, 0, 0, 1}, {0, 1, 0, 0}};  // heat cool dry auto
  for (int m = 0; m < 4; ++m) {
    std::string hex = std::string("b5 01 14 02 01 ") + modes[m] + " 00 00 00 00 00 00 00 00";
    auto f = withCRC(hex.c_str());
    ac::Capabilities e;
    e.read(f);
    assert(e.supportHeatMode() == expect[m][0] && e.supportCoolMode() == expect[m][1]);
    assert(e.supportDryMode() == expect[m][2] && e.supportAutoMode() == expect[m][3]);
    assert(!e.supportAuxOnlyMode());
  }
  // SOUND capability 0x022C == 1
  ac::Capabilities g;
  g.read(withCRC("b5 01 2c 02 01 01 00 00 00 00 00 00 00"));
  assert(g.supportSound());
}

// msmart-ng test_command.py encode/decode tables for SOUND, BREEZE_AWAY_DIRECTION, CASCADE, FRESH_AIR.
void test_property_codec_new() {
  using namespace ac;
  using V = std::vector<uint8_t>;
  assert(encodeProperty(PROPERTY_BREEZE_AWAY_DIRECTION, 2) == V{0x02});
  assert(encodeProperty(PROPERTY_BREEZE_AWAY_DIRECTION, 3) == V{0x03});
  assert(encodeProperty(PROPERTY_SOUND, 1) == V{0x01});
  assert(encodeProperty(PROPERTY_SOUND, 0) == V{0x00});
  assert(encodeProperty(PROPERTY_CASCADE, 0) == (V{0, 0}));
  assert(encodeProperty(PROPERTY_CASCADE, 1) == (V{1, 1}));
  assert(encodeProperty(PROPERTY_CASCADE, 2) == (V{1, 2}));
  assert(encodeProperty(PROPERTY_FRESH_AIR, 100) == (V{0x01, 0x64, 0xFF}));
  assert(encodeProperty(PROPERTY_FRESH_AIR, 60) == (V{0x01, 0x3C, 0xFF}));
  assert(encodeProperty(PROPERTY_FRESH_AIR, 0) == (V{0x00, 0x00, 0xFF}));
  int v = -1;
  const uint8_t bad2[] = {0x02}, bad3[] = {0x03}, s1[] = {1}, s0[] = {0};
  assert(decodeProperty(PROPERTY_BREEZE_AWAY_DIRECTION, bad2, 1, v) && v == 2);
  assert(decodeProperty(PROPERTY_BREEZE_AWAY_DIRECTION, bad3, 1, v) && v == 3);
  assert(decodeProperty(PROPERTY_SOUND, s1, 1, v) && v == 1);
  assert(decodeProperty(PROPERTY_SOUND, s0, 1, v) && v == 0);
  const uint8_t c00[] = {0, 0}, c11[] = {1, 1}, c12[] = {1, 2};
  assert(decodeProperty(PROPERTY_CASCADE, c00, 2, v) && v == 0);
  assert(decodeProperty(PROPERTY_CASCADE, c11, 2, v) && v == 1);
  assert(decodeProperty(PROPERTY_CASCADE, c12, 2, v) && v == 2);
  const uint8_t f100[] = {1, 100, 0xFF}, f60[] = {1, 60, 0xFF}, foff[] = {0, 60, 0xFF};
  assert(decodeProperty(PROPERTY_FRESH_AIR, f100, 3, v) && v == 100);
  assert(decodeProperty(PROPERTY_FRESH_AIR, f60, 3, v) && v == 60);
  assert(decodeProperty(PROPERTY_FRESH_AIR, foff, 3, v) && v == 0);
  SetPropertiesData w(PROPERTY_SOUND, encodeProperty(PROPERTY_SOUND, 1));
  assert(w.data()[2] == 0x2C && w.data()[3] == 0x02 && w.data()[4] == 1 && w.data()[5] == 1 && w.hasValidCRC());
}

static FrameData statusFrame(uint8_t b8, uint8_t b9, uint8_t b10) {
  std::vector<uint8_t> s(24, 0);
  s[0] = 0xC0; s[1] = 0x01; s[2] = 0x45; s[3] = 0x66; s[4] = 0x7F; s[5] = 0x7F;
  s[8] = b8; s[9] = b9; s[10] = b10; s[11] = 0x5C; s[12] = 0x6B;
  FrameData f(s.data(), s.size());
  f.appendCRC();
  return f;
}

static const std::vector<uint8_t> &lastSent(Fixture &f) { return f.stream.tx.back(); }

// Status readback and SET_STATUS bytes per msmart-ng StateResponse / SetStateCommand.
void test_aux_mode_fahrenheit_follow_me() {
  Fixture f;
  // Aux-only appliance (MODES = 9).
  f.device.readCaps(payload(bytes("aa 29 ac 00 00 00 00 00 03 03 b5 05 14 02 01 09 15 02 01 02 1a 02 01 01 25 02 07 20 3c 20 3c 20 3c 00 34 02 01 01 01 00 7b 1d")));
  f.query();
  f.stream.inject(statusFrame(0xC0, 0x00, 0x04));  // byte 8: follow me 0x80 + independent aux 0x40; byte 10: F
  f.tick();
  assert(f.accepted == 1);
  assert(f.device.getAuxMode() == ac::AUX_MODE_ONLY && f.device.getFollowMeActive() && f.device.getFahrenheit());
  // An unrelated change keeps the aux-only request bit (byte 22) set.
  ac::Control t;
  t.targetTemp = 22.0F;
  f.device.control(t);
  f.tick();
  {
    const auto &p = lastSent(f);
    assert(p[10] == 0x40 && (p[10 + 22] & 0x08) && (p[10 + 10] & 0x04));
  }
  f.stream.inject(statusFrame(0xC0, 0x00, 0x04), DEVICE_CONTROL);
  f.tick();
  assert(!f.device.controlPending());
  // Switch to heat + aux: byte 9 bit 0x08 set, byte 22 bit 0x08 and byte 8 bit 0x40 cleared.
  ac::Control a;
  a.auxMode = ac::AUX_MODE_HEAT;
  a.fahrenheit = false;
  f.device.control(a);
  f.tick();
  {
    const auto &p = lastSent(f);
    assert((p[10 + 9] & 0x08) && !(p[10 + 22] & 0x08) && !(p[10 + 8] & 0x40) && !(p[10 + 10] & 0x04));
  }
  f.stream.inject(statusFrame(0x00, 0x08, 0x00), DEVICE_CONTROL);
  f.tick();
  assert(f.device.getAuxMode() == ac::AUX_MODE_HEAT && !f.device.getFahrenheit() && !f.device.getFollowMeActive());
  // Off clears both request bits.
  ac::Control o;
  o.auxMode = ac::AUX_MODE_OFF;
  f.device.control(o);
  f.tick();
  {
    const auto &p = lastSent(f);
    assert(!(p[10 + 9] & 0x08) && !(p[10 + 22] & 0x08));
  }
  f.stream.inject(statusFrame(0x00, 0x00, 0x00), DEVICE_CONTROL);
  f.tick();
  assert(!f.device.controlPending());
}

// Without the aux-only capability, a status byte 8 bit 0x40 (midea-local: "smart eye") is not echoed into byte 22.
void test_aux_only_needs_capability() {
  Fixture f;
  f.query();
  f.stream.inject(statusFrame(0x40, 0x00, 0x00));
  f.tick();
  ac::Control t;
  t.targetTemp = 23.0F;
  f.device.control(t);
  f.tick();
  assert(!(lastSent(f)[10 + 22] & 0x08));
  f.stream.inject(statusFrame(0x40, 0x00, 0x00), DEVICE_CONTROL);
  f.tick();
  assert(!f.device.controlPending());
}

// Appliance error flag (byte 1 bit 7, juchong/MideaUART test vector), extended read-only fields, error text.
void test_error_and_extended_status() {
  std::vector<uint8_t> s(24, 0);
  s[0] = 0xC0; s[1] = 0x80; s[16] = 0x19;
  s[8] = 0x40; s[9] = 0x02; s[14] = 0x07; s[22] = 0x01;
  ac::StatusData st(FrameData(s.data(), s.size()));
  assert(st.getApplianceError() && st.getErrorCode() == 0x19);
  assert(st.getSmartEye() && st.getNaturalWind() && st.getComfortMode() && near(st.getPmv(), 0.0f));
  s[1] = 0; s[14] = 0; s[22] = 0;
  ac::StatusData clear(FrameData(s.data(), s.size()));
  assert(!clear.getApplianceError() && std::isnan(clear.getPmv()) && !clear.getComfortMode());
  assert(ac::describeErrorCode(0) == "No error");
  assert(ac::describeErrorCode(25) == "Code 25: Heating anti-cold-air (cold wind) protection (unverified)");
  assert(ac::describeErrorCode(3) == "Code 3: Indoor and outdoor unit communication error, display EL 01 / E1 (unverified)");
  assert(ac::describeErrorCode(200) == "Code 200: not in table (unverified)");
  ac::Capabilities d;
  d.read(payload(bytes("aa 3b ac 00 00 00 00 00 03 03 b5 0a 1e 02 01 01 13 02 01 01 22 02 01 00 19 02 01 00 39 00 01 01 58 00 01 02 42 00 01 01 59 00 01 01 09 00 01 01 0a 00 01 01 00 00 00 00 00 00 cf bf")));
  const std::string sum = d.summary();
  assert(sum.find("cascade") != std::string::npos && sum.find("breeze_dir") != std::string::npos && sum.size() < 255);
}

void test_serial_number_query() {
  Fixture f;
  std::string sn;
  assert(f.device.requestSerialNumber([&](const std::string &v) { sn = v; }));
  assert(!f.device.requestSerialNumber(nullptr));
  f.tick();
  assert(!f.stream.tx.empty() && f.stream.tx.back()[9] == 0x07);
  const char *text = "000000P0000000Q1ABCDEF0123456789";
  std::vector<uint8_t> body(text, text + 32);
  f.stream.inject(FrameData(body.data(), body.size()), 0x07);
  f.tick();
  assert(sn == text);
}

int main() {
  test_group5();
  test_groups_0_2_11();
  test_group4_energy();
  test_status_extras();
  test_property_codec();
  test_property_request_roundtrip();
  test_capabilities_msmart();
  test_property_codec_new();
  test_aux_mode_fahrenheit_follow_me();
  test_aux_only_needs_capability();
  test_error_and_extended_status();
  test_serial_number_query();
  puts("PASS: groups 0/2/5/11, Group 4 current energy (strict/lenient BCD, binary), status extras, properties codec and round trip, capabilities (aux modes, breeze away direction, cascade, sound, fahrenheit), property codec (sound, breeze away direction, cascade level, fresh air speed), aux mode / fahrenheit / follow-me status and SET_STATUS bytes, appliance error flag, error text table, extended status, capabilities summary, serial number query");
}
