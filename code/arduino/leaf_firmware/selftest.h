// Functional self-test for the Leaf Sensor v2 r2 chain: 31 pass/fail checks
// against the schematic. Same checks as the ESPHome sensortest.
#pragma once
#include "leaf_sensors.h"

namespace selftest {

static int pass_count, fail_count;

inline void check(bool ok, const char *what, const char *detail = "") {
  if (ok) pass_count++; else fail_count++;
  Serial.print(ok ? "  PASS  " : "  FAIL  ");
  Serial.print(what);
  if (detail[0]) { Serial.print(" : "); Serial.print(detail); }
  Serial.println();
}

inline bool contains(const uint8_t *list, size_t n, uint8_t a) {
  for (size_t i = 0; i < n; i++) if (list[i] == a) return true;
  return false;
}

// Returns true if everything passed.
inline bool run() {
  using namespace leaf;
  pass_count = fail_count = 0;
  char d[96];

  Serial.println("================ LEAF SENSOR v2 r2 SELF-TEST ================");
  close_all_switches();

  // --- 1. Trunk census: exactly the six schematic devices, nothing else ---
  Serial.println("[trunk] census");
  struct { uint8_t addr; const char *name; } expected[] = {
      {0x10, "VEML7700 (bank A)"}, {0x5A, "MLX90614 (bank B)"}, {0x70, "SHTC3 (bank C)"},
      {0x71, "TCA9543A (bank A)"}, {0x72, "TCA9543A (bank B)"}, {0x73, "TCA9543A (bank C)"}};
  uint8_t trunk[32];
  size_t n_trunk = scan(trunk, 32);
  for (auto &e : expected) {
    snprintf(d, sizeof(d), "0x%02X %s", e.addr, e.name);
    check(contains(trunk, n_trunk, e.addr), "trunk device present", d);
  }
  for (size_t i = 0; i < n_trunk; i++) {
    bool known = false;
    for (auto &e : expected) known |= (trunk[i] == e.addr);
    if (!known) {
      snprintf(d, sizeof(d), "unexpected device at 0x%02X%s", trunk[i],
               trunk[i] == AS7341_ADDR ? " (an AS7341 is leaking past its switch!)" : "");
      check(false, "trunk has only schematic devices", d);
    }
  }

  // --- 2. Per bank: switch control, AS7341 behind ch0, empty ch1, isolation ---
  struct { const char *name; uint8_t sw; } banks[] = {{"A", 0x71}, {"B", 0x72}, {"C", 0x73}};
  for (auto &bank : banks) {
    Serial.print("[bank "); Serial.print(bank.name); Serial.print("] switch 0x");
    Serial.print(bank.sw, HEX); Serial.println(" + AS7341");
    if (!probe(bank.sw)) {
      check(false, "switch reachable", "bank missing from chain, cable/power?");
      continue;
    }
    uint8_t ctrl = 0xFF;
    bool rb = switch_select(bank.sw, 0x01) && rd(bank.sw, nullptr, 0, &ctrl, 1);
    snprintf(d, sizeof(d), "wrote 0x01, read back 0x%02X", ctrl);
    check(rb && (ctrl & 0x03) == 0x01, "switch ch0 selects and reads back", d);

    check(probe(AS7341_ADDR), "AS7341 acks via ch0 (1.8V rail up)");
    uint8_t id = 0;
    bool got_id = rd8(AS7341_ADDR, 0x92, id);
    snprintf(d, sizeof(d), got_id ? "ID reg 0x92 = 0x%02X" : "no reply reading ID reg 0x92", id);
    check(got_id && ((id >> 2) & 0x3F) == 0x09, "AS7341 identity", d);

    uint16_t ch[6];
    bool meas = as7341_measure(SMUX_F1F4_CLEAR_NIR, 7, ch);
    if (meas) snprintf(d, sizeof(d), "F1=%u F2=%u F3=%u F4=%u Clear=%u NIR=%u", ch[0], ch[1], ch[2], ch[3], ch[4], ch[5]);
    else snprintf(d, sizeof(d), "measurement failed or timed out");
    check(meas, "AS7341 spectral measurement", d);

    uint8_t tmp[32];
    size_t with_ch0 = scan(tmp, 32);
    check(with_ch0 == n_trunk + 1, "ch0 adds only the AS7341");

    switch_select(bank.sw, 0x02);  // ch1 is unconnected in the schematic
    size_t with_ch1 = scan(tmp, 32);
    snprintf(d, sizeof(d), "%u device(s) appeared", (unsigned) (with_ch1 - n_trunk));
    check(with_ch1 == n_trunk, "ch1 is empty (spare)", d);

    switch_select(bank.sw, 0x00);
    check(!probe(AS7341_ADDR), "AS7341 isolated again when closed");
  }

  // --- 3. Trunk sensors deliver real, checksum-clean data ---
  Serial.println("[sensors] trunk sensor readings");
  float lux; uint16_t raw;
  veml7700_config(false);
  delay(180);
  bool ok_l = veml7700_read(lux, raw);
  snprintf(d, sizeof(d), ok_l ? "ALS=%u -> %.1f lux%s" : "ALS read failed", raw, lux, raw == 0xFFFF ? " (SATURATED)" : "");
  check(ok_l, "VEML7700 illuminance", d);

  float ta, tobj;
  bool ok_a = mlx90614_read(0x06, ta);
  snprintf(d, sizeof(d), ok_a ? "%.2f degC" : "read failed or PEC mismatch", ta);
  check(ok_a && ta > -40 && ta < 85, "MLX90614 ambient temp", d);
  bool ok_o = mlx90614_read(0x07, tobj);
  snprintf(d, sizeof(d), ok_o ? "%.2f degC" : "read failed or PEC mismatch", tobj);
  check(ok_o && tobj > -70 && tobj < 380, "MLX90614 object (leaf) temp", d);

  float t, rh;
  bool ok_id = shtc3_cmd(0x3517) && (delay(1), shtc3_id_ok());
  bool ok_s = ok_id && shtc3_read(t, rh);
  if (ok_s) snprintf(d, sizeof(d), "%.2f degC, %.1f %%RH", t, rh);
  else snprintf(d, sizeof(d), ok_id ? "measurement failed or CRC mismatch" : "ID read failed or not an SHTC3");
  check(ok_s, "SHTC3 humidity/temperature", d);

  if (fail_count == 0) {
    Serial.print("======== ALL "); Serial.print(pass_count);
    Serial.println(" CHECKS PASSED : chain matches the schematic ========");
  } else {
    Serial.print("======== "); Serial.print(fail_count); Serial.print(" FAILED / ");
    Serial.print(pass_count); Serial.println(" passed ========");
  }
  Serial.println();
  return fail_count == 0;
}

}  // namespace selftest
