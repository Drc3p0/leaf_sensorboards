// Register-level readers for the Leaf Sensor v2 r2 chain, on Arduino Wire.
//
// Chain layout (leaf_sensor_v2.kicad_sch):
//   trunk @3.3V/100kHz: VEML7700 0x10, MLX90614 0x5A, SHTC3 0x70,
//   TCA9543A switches 0x71 (bank A) / 0x72 (bank B) / 0x73 (bank C);
//   each switch ch0 -> that bank's AS7341 0x39 at 1.8V; ch1 unconnected.
//
// No sensor libraries on purpose, so the whole chain is readable here and
// the same code runs on any Arduino core that has Wire.
#pragma once
#include <Arduino.h>
#include <Wire.h>

namespace leaf {

// ---------------------------------------------------------------- I2C helpers
inline bool probe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

inline bool wr(uint8_t addr, const uint8_t *data, size_t n) {
  Wire.beginTransmission(addr);
  Wire.write(data, n);
  return Wire.endTransmission() == 0;
}

inline bool wr8(uint8_t addr, uint8_t reg, uint8_t val) {
  uint8_t b[2] = {reg, val};
  return wr(addr, b, 2);
}

// Write cmd (may be empty), repeated start, read out_len bytes.
inline bool rd(uint8_t addr, const uint8_t *cmd, size_t cmd_len, uint8_t *out, size_t out_len) {
  if (cmd_len) {
    Wire.beginTransmission(addr);
    Wire.write(cmd, cmd_len);
    if (Wire.endTransmission(false) != 0)
      return false;
  }
  if (Wire.requestFrom((int) addr, (int) out_len) != (int) out_len)
    return false;
  for (size_t i = 0; i < out_len; i++)
    out[i] = Wire.read();
  return true;
}

inline bool rd8(uint8_t addr, uint8_t reg, uint8_t &out) { return rd(addr, &reg, 1, &out, 1); }

// ---------------------------------------------------------------- TCA9543A
// Control register: bit0 = channel 0, bit1 = channel 1. 0x00 closes both.
inline bool switch_select(uint8_t sw_addr, uint8_t ctrl) { return wr(sw_addr, &ctrl, 1); }
inline void close_all_switches() {
  for (uint8_t sw = 0x71; sw <= 0x73; sw++)
    switch_select(sw, 0x00);
}

// ---------------------------------------------------------------- AS7341
// F1 415nm, F2 445, F3 480, F4 515, F5 555, F6 590, F7 630, F8 680, Clear, NIR ~910.
// Six ADCs, so a full read is two passes with different SMUX maps.
static constexpr uint8_t AS7341_ADDR = 0x39;

static const uint8_t SMUX_F1F4_CLEAR_NIR[20] = {0x30, 0x01, 0x00, 0x00, 0x00, 0x42, 0x00, 0x00, 0x50, 0x00,
                                                0x00, 0x00, 0x20, 0x04, 0x00, 0x30, 0x01, 0x50, 0x00, 0x06};
static const uint8_t SMUX_F5F8_CLEAR_NIR[20] = {0x00, 0x00, 0x00, 0x40, 0x02, 0x00, 0x10, 0x03, 0x50, 0x10,
                                                0x03, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x50, 0x00, 0x06};

// (ATIME+1)*(ASTEP+1)*2.78us = 30*600*2.78us ~= 50 ms; full scale 18000 counts.
static constexpr uint8_t AS7341_ATIME = 29;
static constexpr uint16_t AS7341_ASTEP = 599;
static constexpr uint16_t AS7341_FULL_SCALE = (AS7341_ATIME + 1) * (AS7341_ASTEP + 1);

// Gain register: 0=0.5x 1=1x 2=2x 3=4x 4=8x 5=16x 6=32x 7=64x 8=128x 9=256x 10=512x
static const uint8_t AS7341_GAIN_LADDER[] = {7, 4, 1, 0};  // 64x -> 8x -> 1x -> 0.5x
static const float AS7341_GAIN_X[] = {0.5, 1, 2, 4, 8, 16, 32, 64, 128, 256, 512};

inline bool as7341_id_ok() {
  uint8_t id;
  if (!rd8(AS7341_ADDR, 0x92, id))
    return false;
  return ((id >> 2) & 0x3F) == 0x09;
}

inline bool as7341_power(bool on) { return wr8(AS7341_ADDR, 0x80, on ? 0x01 : 0x00); }

inline bool as7341_measure(const uint8_t smux[20], uint8_t gain_reg, uint16_t out[6]) {
  if (!wr8(AS7341_ADDR, 0x80, 0x01))  // PON only
    return false;
  wr8(AS7341_ADDR, 0xAF, 0x10);  // CFG6: next SMUXEN writes config from RAM
  for (uint8_t r = 0; r < 20; r++)
    wr8(AS7341_ADDR, r, smux[r]);
  wr8(AS7341_ADDR, 0x80, 0x11);  // PON | SMUXEN
  uint32_t t0 = millis();
  uint8_t en = 0x11;
  while (millis() - t0 < 100) {
    if (rd8(AS7341_ADDR, 0x80, en) && !(en & 0x10))
      break;
    delay(2);
  }
  if (en & 0x10)
    return false;

  wr8(AS7341_ADDR, 0x81, AS7341_ATIME);
  wr8(AS7341_ADDR, 0xCA, AS7341_ASTEP & 0xFF);
  wr8(AS7341_ADDR, 0xCB, AS7341_ASTEP >> 8);
  wr8(AS7341_ADDR, 0xAA, gain_reg);
  wr8(AS7341_ADDR, 0x80, 0x03);  // PON | SP_EN

  t0 = millis();
  uint8_t status2 = 0;
  while (millis() - t0 < 300) {
    if (rd8(AS7341_ADDR, 0xA3, status2) && (status2 & 0x40))  // AVALID
      break;
    delay(5);
  }
  if (!(status2 & 0x40))
    return false;
  uint8_t raw[12], reg = 0x95;
  if (!rd(AS7341_ADDR, &reg, 1, raw, 12))
    return false;
  wr8(AS7341_ADDR, 0x80, 0x01);  // spectral off, stay powered
  for (int i = 0; i < 6; i++)
    out[i] = raw[2 * i] | (raw[2 * i + 1] << 8);
  return true;
}

// Full 10-channel read with auto-ranging gain. Returns gain (x) or <0 on failure.
inline float as7341_read_all(uint16_t ch[10], bool &saturated) {
  saturated = false;
  const size_t n = sizeof(AS7341_GAIN_LADDER);
  for (size_t gi = 0; gi < n; gi++) {
    uint8_t gain_reg = AS7341_GAIN_LADDER[gi];
    uint16_t a[6], b[6];
    if (!as7341_measure(SMUX_F1F4_CLEAR_NIR, gain_reg, a))
      return -1;
    if (a[4] >= AS7341_FULL_SCALE - 1 && gi + 1 < n)  // Clear pegged: step gain down
      continue;
    if (!as7341_measure(SMUX_F5F8_CLEAR_NIR, gain_reg, b))
      return -1;
    ch[0] = a[0]; ch[1] = a[1]; ch[2] = a[2]; ch[3] = a[3];
    ch[4] = b[0]; ch[5] = b[1]; ch[6] = b[2]; ch[7] = b[3];
    ch[8] = b[4];
    ch[9] = b[5];
    for (int i = 0; i < 10; i++)
      saturated |= (ch[i] >= AS7341_FULL_SCALE - 1);
    return AS7341_GAIN_X[gain_reg];
  }
  return -1;
}

// ---------------------------------------------------------------- VEML7700
// Gain 1x / IT 100 ms -> 0.0576 lux per count. Shutdown bit is ALS_SD (bit 0).
inline bool veml7700_config(bool shutdown) {
  uint8_t cfg[3] = {0x00, (uint8_t) (shutdown ? 0x01 : 0x00), 0x00};
  return wr(0x10, cfg, 3);
}
inline bool veml7700_read(float &lux, uint16_t &raw) {
  uint8_t cmd = 0x04, b[2];
  if (!rd(0x10, &cmd, 1, b, 2))
    return false;
  raw = b[0] | (b[1] << 8);
  lux = raw * 0.0576f;
  return true;
}

// ---------------------------------------------------------------- MLX90614
// SMBus with PEC. RAM 0x06 = ambient (die), 0x07 = object.
inline uint8_t crc8_smbus(const uint8_t *d, size_t len) {  // poly 0x07, init 0
  uint8_t crc = 0;
  for (size_t i = 0; i < len; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++)
      crc = (crc & 0x80) ? (crc << 1) ^ 0x07 : crc << 1;
  }
  return crc;
}
inline bool mlx90614_read(uint8_t ram_cmd, float &t_c) {
  uint8_t b[3];
  if (!rd(0x5A, &ram_cmd, 1, b, 3))
    return false;
  uint16_t raw = b[0] | (b[1] << 8);
  uint8_t pec_src[5] = {0x5A << 1, ram_cmd, (0x5A << 1) | 1, b[0], b[1]};
  if (crc8_smbus(pec_src, 5) != b[2] || (raw & 0x8000))
    return false;
  t_c = raw * 0.02f - 273.15f;
  return true;
}
// Enter sleep: command 0xFF with its PEC (0xE8). Datasheet "Sleep Mode".
inline bool mlx90614_sleep() {
  uint8_t b[2] = {0xFF, 0xE8};
  return wr(0x5A, b, 2);
}
// Exit sleep: SCL held high, SDA pulled low for > 33 ms, then release.
// This is not an I2C transaction, so the bus is bit-banged for it. After
// waking, the datasheet allows 0.25 s before the first valid output.
inline void mlx90614_wake(int sda_pin, int scl_pin) {
  Wire.end();
  pinMode(scl_pin, OUTPUT);
  digitalWrite(scl_pin, HIGH);
  pinMode(sda_pin, OUTPUT);
  digitalWrite(sda_pin, LOW);
  delay(50);
  pinMode(sda_pin, INPUT);  // release, pull-ups take it high
  pinMode(scl_pin, INPUT);
}

// ---------------------------------------------------------------- SHTC3
// Sleeps between reads on its own.
inline uint8_t crc8_sensirion(const uint8_t *d, size_t len) {  // poly 0x31, init 0xFF
  uint8_t crc = 0xFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++)
      crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
  }
  return crc;
}
inline bool shtc3_cmd(uint16_t cmd) {
  uint8_t b[2] = {(uint8_t) (cmd >> 8), (uint8_t) cmd};
  return wr(0x70, b, 2);
}
inline bool shtc3_id_ok() {
  uint8_t idb[3], id_cmd[2] = {0xEF, 0xC8};
  if (!rd(0x70, id_cmd, 2, idb, 3))
    return false;
  uint16_t idw = (idb[0] << 8) | idb[1];
  return (idw & 0x083F) == 0x0807 && crc8_sensirion(idb, 2) == idb[2];
}
inline bool shtc3_read(float &t_c, float &rh) {
  if (!shtc3_cmd(0x3517))  // wake up
    return false;
  delay(1);
  shtc3_cmd(0x7866);  // measure: normal mode, no clock stretch, T first
  delay(15);
  uint8_t m[6];
  bool got = false;
  for (int tries = 0; tries < 5 && !got; tries++) {
    got = rd(0x70, nullptr, 0, m, 6);
    if (!got)
      delay(5);
  }
  shtc3_cmd(0xB098);  // back to sleep
  if (!got || crc8_sensirion(m, 2) != m[2] || crc8_sensirion(m + 3, 2) != m[5])
    return false;
  t_c = -45.0f + 175.0f * ((m[0] << 8) | m[1]) / 65536.0f;
  rh = 100.0f * ((m[3] << 8) | m[4]) / 65536.0f;
  return true;
}

// ---------------------------------------------------------------- bus scan
// Fills found[] with every address that acks in 0x08..0x77; returns count.
inline size_t scan(uint8_t *found, size_t max_n) {
  size_t n = 0;
  for (uint8_t a = 0x08; a <= 0x77 && n < max_n; a++)
    if (probe(a))
      found[n++] = a;
  return n;
}

}  // namespace leaf
