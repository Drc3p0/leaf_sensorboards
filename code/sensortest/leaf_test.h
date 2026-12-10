// Functional test for the "Leaf Sensor NYU v2 r2" three-bank Qwiic chain.
// Validates the design intent from leaf_sensor_v2.kicad_sch:
//   trunk @3.3V/100kHz: VEML7700 0x10, MLX90614 0x5A, SHTC3 0x70,
//   TCA9543A switches 0x71 (A) / 0x72 (B) / 0x73 (C);
//   each switch ch0 -> that bank's AS7341 0x39 at 1.8V; ch1 unconnected.
#pragma once

#include <cstdint>
#include <cstdio>
#include <vector>

#include "esphome/components/i2c/i2c_bus.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace leaf_test {

static const char *const TAG = "leaftest";

using esphome::i2c::ERROR_OK;
using esphome::i2c::I2CBus;

static int pass_count, fail_count;

inline void check(bool ok, const char *what, const char *detail = "") {
  if (ok) {
    pass_count++;
    ESP_LOGI(TAG, "  PASS  %s%s%s", what, detail[0] ? " — " : "", detail);
  } else {
    fail_count++;
    ESP_LOGE(TAG, "  FAIL  %s%s%s", what, detail[0] ? " — " : "", detail);
  }
}

inline bool probe(I2CBus *bus, uint8_t addr) { return bus->write(addr, nullptr, 0) == ERROR_OK; }

inline std::vector<uint8_t> scan(I2CBus *bus) {
  std::vector<uint8_t> found;
  for (uint8_t a = 0x08; a <= 0x77; a++)
    if (probe(bus, a))
      found.push_back(a);
  return found;
}

inline bool rd(I2CBus *bus, uint8_t addr, const uint8_t *cmd, size_t cmd_len, uint8_t *out, size_t out_len) {
  return bus->write_readv(addr, cmd, cmd_len, out, out_len) == ERROR_OK;
}
inline bool rd8(I2CBus *bus, uint8_t addr, uint8_t reg, uint8_t &out) { return rd(bus, addr, &reg, 1, &out, 1); }
inline bool wr8(I2CBus *bus, uint8_t addr, uint8_t reg, uint8_t val) {
  uint8_t b[2] = {reg, val};
  return bus->write(addr, b, 2) == ERROR_OK;
}

// ---------- TCA9543A ----------
inline bool switch_select(I2CBus *bus, uint8_t sw_addr, uint8_t ctrl) {
  return bus->write(sw_addr, &ctrl, 1) == ERROR_OK;
}

// ---------- AS7341 (behind a switch, at 1.8V) ----------
static constexpr uint8_t AS7341_ADDR = 0x39;

inline bool as7341_id_ok(I2CBus *bus, char *detail, size_t n) {
  uint8_t id;
  if (!rd8(bus, AS7341_ADDR, 0x92, id)) {
    snprintf(detail, n, "no reply reading ID reg 0x92");
    return false;
  }
  snprintf(detail, n, "ID reg 0x92 = 0x%02X", id);
  return ((id >> 2) & 0x3F) == 0x09;  // AS7341 part number per datasheet
}

// One full spectral measurement: SMUX F1-F4+Clear+NIR, ~50 ms integration.
inline bool as7341_measure(I2CBus *bus, uint16_t ch[6], char *detail, size_t n) {
  // PON only (spectral off), then load the SMUX config into RAM and latch it.
  if (!wr8(bus, AS7341_ADDR, 0x80, 0x01)) {
    snprintf(detail, n, "ENABLE write failed");
    return false;
  }
  wr8(bus, AS7341_ADDR, 0xAF, 0x10);  // CFG6: next SMUXEN = write config from RAM
  // F1->ADC0 F2->ADC1 F3->ADC2 F4->ADC3 Clear->ADC4 NIR->ADC5 (AMS appnote map)
  static const uint8_t SMUX[20] = {0x30, 0x01, 0x00, 0x00, 0x00, 0x42, 0x00, 0x00, 0x50, 0x00,
                                   0x00, 0x00, 0x20, 0x04, 0x00, 0x30, 0x01, 0x50, 0x00, 0x06};
  for (uint8_t r = 0; r < 20; r++)
    wr8(bus, AS7341_ADDR, r, SMUX[r]);
  wr8(bus, AS7341_ADDR, 0x80, 0x11);  // PON | SMUXEN
  uint32_t t0 = esphome::millis();
  uint8_t en = 0x11;
  while (esphome::millis() - t0 < 100) {
    if (rd8(bus, AS7341_ADDR, 0x80, en) && !(en & 0x10))
      break;
    esphome::delay(2);
  }
  if (en & 0x10) {
    snprintf(detail, n, "SMUX load never completed");
    return false;
  }

  wr8(bus, AS7341_ADDR, 0x81, 29);    // ATIME
  wr8(bus, AS7341_ADDR, 0xCA, 0x57);  // ASTEP = 599 -> (29+1)*(599+1)*2.78us ~= 50ms
  wr8(bus, AS7341_ADDR, 0xCB, 0x02);
  wr8(bus, AS7341_ADDR, 0xAA, 7);     // gain 64x
  wr8(bus, AS7341_ADDR, 0x80, 0x03);  // PON | SP_EN: start measuring

  t0 = esphome::millis();
  uint8_t status2 = 0;
  while (esphome::millis() - t0 < 300) {  // ~50ms expected; generous timeout
    if (rd8(bus, AS7341_ADDR, 0xA3, status2) && (status2 & 0x40))  // AVALID
      break;
    esphome::delay(5);
  }
  if (!(status2 & 0x40)) {
    snprintf(detail, n, "no AVALID within 300 ms (STATUS2=0x%02X)", status2);
    return false;
  }
  uint8_t raw[12], reg = 0x95;
  if (!rd(bus, AS7341_ADDR, &reg, 1, raw, 12)) {
    snprintf(detail, n, "channel data read failed");
    return false;
  }
  wr8(bus, AS7341_ADDR, 0x80, 0x01);  // spectral off, leave powered
  for (int i = 0; i < 6; i++)
    ch[i] = raw[2 * i] | (raw[2 * i + 1] << 8);
  snprintf(detail, n, "F1=%u F2=%u F3=%u F4=%u Clear=%u NIR=%u", ch[0], ch[1], ch[2], ch[3], ch[4], ch[5]);
  return true;
}

// ---------- VEML7700 (trunk, bank A) ----------
inline bool veml7700_read_lux(I2CBus *bus, float &lux, char *detail, size_t n) {
  static bool configured = false;
  if (!configured) {
    uint8_t cfg[3] = {0x00, 0x00, 0x00};  // ALS on, gain 1x, IT 100ms
    if (bus->write(0x10, cfg, 3) != ERROR_OK) {
      snprintf(detail, n, "config write failed");
      return false;
    }
    configured = true;
    esphome::delay(180);  // first integration window
  }
  uint8_t cmd = 0x04, b[2];
  if (!rd(bus, 0x10, &cmd, 1, b, 2)) {
    configured = false;
    snprintf(detail, n, "ALS read failed");
    return false;
  }
  uint16_t raw = b[0] | (b[1] << 8);
  lux = raw * 0.0576f;  // resolution @ gain 1x / IT 100ms
  snprintf(detail, n, "ALS=%u -> %.1f lux%s", raw, lux, raw == 0xFFFF ? " (SATURATED)" : "");
  return true;
}

// ---------- MLX90614 (trunk, bank B) ----------
inline uint8_t crc8_smbus(const uint8_t *d, size_t len) {  // poly 0x07, init 0
  uint8_t crc = 0;
  for (size_t i = 0; i < len; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++)
      crc = (crc & 0x80) ? (crc << 1) ^ 0x07 : crc << 1;
  }
  return crc;
}

inline bool mlx90614_read_temp(I2CBus *bus, uint8_t ram_cmd, float &t_c, bool &pec_ok, char *detail, size_t n) {
  uint8_t b[3];
  if (!rd(bus, 0x5A, &ram_cmd, 1, b, 3)) {
    snprintf(detail, n, "RAM 0x%02X read failed", ram_cmd);
    return false;
  }
  uint16_t raw = b[0] | (b[1] << 8);
  uint8_t pec_src[5] = {0x5A << 1, ram_cmd, (0x5A << 1) | 1, b[0], b[1]};
  pec_ok = crc8_smbus(pec_src, 5) == b[2];
  if (raw & 0x8000) {
    snprintf(detail, n, "sensor flags error (raw=0x%04X)", raw);
    return false;
  }
  t_c = raw * 0.02f - 273.15f;
  snprintf(detail, n, "%.2f degC%s", t_c, pec_ok ? "" : " (PEC MISMATCH)");
  return true;
}

// ---------- SHTC3 (trunk, bank C) ----------
inline uint8_t crc8_sensirion(const uint8_t *d, size_t len) {  // poly 0x31, init 0xFF
  uint8_t crc = 0xFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++)
      crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
  }
  return crc;
}

inline bool shtc3_cmd(I2CBus *bus, uint16_t cmd) {
  uint8_t b[2] = {(uint8_t) (cmd >> 8), (uint8_t) cmd};
  return bus->write(0x70, b, 2) == ERROR_OK;
}

inline bool shtc3_test(I2CBus *bus, float &t_c, float &rh, char *detail, size_t n) {
  if (!shtc3_cmd(bus, 0x3517)) {  // wakeup
    snprintf(detail, n, "wakeup command not acked");
    return false;
  }
  esphome::delay(1);
  uint8_t idb[3], id_cmd[2] = {0xEF, 0xC8};
  if (!rd(bus, 0x70, id_cmd, 2, idb, 3)) {
    snprintf(detail, n, "ID read failed");
    return false;
  }
  uint16_t idw = (idb[0] << 8) | idb[1];
  if ((idw & 0x083F) != 0x0807 || crc8_sensirion(idb, 2) != idb[2]) {
    snprintf(detail, n, "ID 0x%04X doesn't match SHTC3 pattern", idw);
    return false;
  }
  shtc3_cmd(bus, 0x7866);  // measure: normal mode, no clock stretch, T first
  esphome::delay(15);
  uint8_t m[6];
  bool got = false;
  for (int tries = 0; tries < 5 && !got; tries++) {  // NACKs while busy
    got = rd(bus, 0x70, nullptr, 0, m, 6);
    if (!got)
      esphome::delay(5);
  }
  shtc3_cmd(bus, 0xB098);  // back to sleep either way
  if (!got) {
    snprintf(detail, n, "measurement never became ready");
    return false;
  }
  if (crc8_sensirion(m, 2) != m[2] || crc8_sensirion(m + 3, 2) != m[5]) {
    snprintf(detail, n, "measurement CRC mismatch");
    return false;
  }
  t_c = -45.0f + 175.0f * ((m[0] << 8) | m[1]) / 65536.0f;
  rh = 100.0f * ((m[3] << 8) | m[4]) / 65536.0f;
  snprintf(detail, n, "%.2f degC, %.1f %%RH", t_c, rh);
  return true;
}

// ---------- the whole suite ----------
inline void run(I2CBus *bus) {
  pass_count = fail_count = 0;
  char d[96];

  ESP_LOGI(TAG, "================ LEAF SENSOR v2 r2 TEST ================");

  // Make the trunk census deterministic: all switch channels closed.
  for (uint8_t sw = 0x71; sw <= 0x73; sw++)
    switch_select(bus, sw, 0x00);

  // --- 1. Trunk census: exactly the six schematic devices, nothing else ---
  ESP_LOGI(TAG, "[trunk] census");
  struct {
    uint8_t addr;
    const char *name;
  } expected[] = {{0x10, "VEML7700 (bank A)"}, {0x5A, "MLX90614 (bank B)"},   {0x70, "SHTC3 (bank C)"},
                  {0x71, "TCA9543A (bank A)"}, {0x72, "TCA9543A (bank B)"},   {0x73, "TCA9543A (bank C)"}};
  auto trunk = scan(bus);
  for (auto &e : expected) {
    bool present = false;
    for (auto a : trunk)
      present |= (a == e.addr);
    snprintf(d, sizeof(d), "0x%02X %s", e.addr, e.name);
    check(present, "trunk device present", d);
  }
  for (auto a : trunk) {
    bool known = false;
    for (auto &e : expected)
      known |= (a == e.addr);
    if (!known) {
      snprintf(d, sizeof(d), "unexpected device at 0x%02X%s", a,
               a == AS7341_ADDR ? " (an AS7341 is leaking past its switch!)" : "");
      check(false, "trunk has only schematic devices", d);
    }
  }

  // --- 2. Per bank: switch control, AS7341 behind ch0, empty ch1, isolation ---
  struct {
    const char *name;
    uint8_t sw;
  } banks[] = {{"A", 0x71}, {"B", 0x72}, {"C", 0x73}};
  for (auto &bank : banks) {
    ESP_LOGI(TAG, "[bank %s] switch 0x%02X + AS7341", bank.name, bank.sw);
    if (!probe(bus, bank.sw)) {
      check(false, "switch reachable", "bank missing from chain — cable/power?");
      continue;
    }
    uint8_t ctrl = 0xFF;
    bool rb = switch_select(bus, bank.sw, 0x01) && rd(bus, bank.sw, nullptr, 0, &ctrl, 1);
    snprintf(d, sizeof(d), "wrote 0x01, read back 0x%02X", ctrl);
    check(rb && (ctrl & 0x03) == 0x01, "switch ch0 selects and reads back", d);

    check(probe(bus, AS7341_ADDR), "AS7341 acks via ch0 (1.8V rail up)", "");
    check(as7341_id_ok(bus, d, sizeof(d)), "AS7341 identity", d);
    uint16_t ch[6];
    check(as7341_measure(bus, ch, d, sizeof(d)), "AS7341 spectral measurement", d);

    // Channel ghost check: ch0 open must add exactly one device (0x39).
    auto with_ch0 = scan(bus);
    check(with_ch0.size() == trunk.size() + 1, "ch0 adds only the AS7341", "");

    switch_select(bus, bank.sw, 0x02);  // ch1 is unconnected in the schematic
    auto with_ch1 = scan(bus);
    snprintf(d, sizeof(d), "%u device(s) appeared", (unsigned) (with_ch1.size() - trunk.size()));
    check(with_ch1.size() == trunk.size(), "ch1 is empty (spare)", d);

    switch_select(bus, bank.sw, 0x00);
    check(!probe(bus, AS7341_ADDR), "AS7341 isolated again when closed", "");
  }

  // --- 3. Trunk sensors deliver real, checksum-clean data ---
  ESP_LOGI(TAG, "[sensors] trunk sensor readings");
  float lux;
  check(veml7700_read_lux(bus, lux, d, sizeof(d)), "VEML7700 illuminance", d);

  float ta, tobj;
  bool pec_a = false, pec_o = false;
  bool ok_a = mlx90614_read_temp(bus, 0x06, ta, pec_a, d, sizeof(d));
  check(ok_a && pec_a && ta > -40 && ta < 85, "MLX90614 ambient temp", d);
  bool ok_o = mlx90614_read_temp(bus, 0x07, tobj, pec_o, d, sizeof(d));
  check(ok_o && pec_o && tobj > -70 && tobj < 380, "MLX90614 object (leaf) temp", d);

  float t, rh;
  check(shtc3_test(bus, t, rh, d, sizeof(d)), "SHTC3 humidity/temperature", d);

  if (fail_count == 0) {
    ESP_LOGI(TAG, "======== ALL %d CHECKS PASSED — chain matches the schematic ========", pass_count);
  } else {
    ESP_LOGE(TAG, "======== %d FAILED / %d passed ========", fail_count, pass_count);
  }
}

}  // namespace leaf_test
