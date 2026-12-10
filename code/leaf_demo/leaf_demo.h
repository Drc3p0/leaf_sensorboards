// Live-readings demo for the "Leaf Sensor NYU v2 r2" three-bank Qwiic chain.
// Prints a human-readable dashboard over the USB console every few seconds.
//
// Chain layout (leaf_sensor_v2.kicad_sch):
//   trunk @3.3V/100kHz: VEML7700 0x10, MLX90614 0x5A, SHTC3 0x70,
//   TCA9543A switches 0x71 (bank A) / 0x72 (bank B) / 0x73 (bank C);
//   each switch ch0 -> that bank's AS7341 0x39 at 1.8V; ch1 unconnected.
//
// Everything here talks raw I2C registers on purpose: no sensor libraries,
// so the whole chain is readable from one file. See README.md.
#pragma once

#include <cstdint>
#include <cstdio>

#include "esphome/components/i2c/i2c_bus.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace leaf_demo {

static const char *const TAG = "leaf";

using esphome::i2c::ERROR_OK;
using esphome::i2c::I2CBus;

// ---------------------------------------------------------------- helpers
inline bool probe(I2CBus *bus, uint8_t addr) { return bus->write(addr, nullptr, 0) == ERROR_OK; }

inline bool rd(I2CBus *bus, uint8_t addr, const uint8_t *cmd, size_t cmd_len, uint8_t *out, size_t out_len) {
  return bus->write_readv(addr, cmd, cmd_len, out, out_len) == ERROR_OK;
}
inline bool rd8(I2CBus *bus, uint8_t addr, uint8_t reg, uint8_t &out) { return rd(bus, addr, &reg, 1, &out, 1); }
inline bool wr8(I2CBus *bus, uint8_t addr, uint8_t reg, uint8_t val) {
  uint8_t b[2] = {reg, val};
  return bus->write(addr, b, 2) == ERROR_OK;
}

// ---------------------------------------------------------------- TCA9543A
// Control register: bit0 = channel 0, bit1 = channel 1. 0x00 closes both.
inline bool switch_select(I2CBus *bus, uint8_t sw_addr, uint8_t ctrl) {
  return bus->write(sw_addr, &ctrl, 1) == ERROR_OK;
}
inline void close_all_switches(I2CBus *bus) {
  for (uint8_t sw = 0x71; sw <= 0x73; sw++)
    switch_select(bus, sw, 0x00);
}

// ---------------------------------------------------------------- AS7341
// 10-channel spectral sensor behind each bank's switch.
// Channels: F1 415nm, F2 445, F3 480, F4 515, F5 555, F6 590, F7 630, F8 680,
// Clear (broadband), NIR ~910nm. The chip has 6 ADCs, so a full read takes
// two passes with different SMUX (sensor multiplexer) maps.
static constexpr uint8_t AS7341_ADDR = 0x39;
static const char *const AS7341_CH_NAMES[10] = {"415", "445", "480", "515", "555", "590", "630", "680", "Clear", "NIR"};

// SMUX maps from the AMS application note (same tables Adafruit's library uses).
static const uint8_t SMUX_F1F4_CLEAR_NIR[20] = {0x30, 0x01, 0x00, 0x00, 0x00, 0x42, 0x00, 0x00, 0x50, 0x00,
                                                0x00, 0x00, 0x20, 0x04, 0x00, 0x30, 0x01, 0x50, 0x00, 0x06};
static const uint8_t SMUX_F5F8_CLEAR_NIR[20] = {0x00, 0x00, 0x00, 0x40, 0x02, 0x00, 0x10, 0x03, 0x50, 0x10,
                                                0x03, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x50, 0x00, 0x06};

// Integration: (ATIME+1)*(ASTEP+1)*2.78us = (29+1)*(599+1)*2.78us ~= 50 ms,
// full scale = (ATIME+1)*(ASTEP+1) = 18000 counts.
static constexpr uint8_t AS7341_ATIME = 29;
static constexpr uint16_t AS7341_ASTEP = 599;
static constexpr uint16_t AS7341_FULL_SCALE = (AS7341_ATIME + 1) * (AS7341_ASTEP + 1);

// Gain register values: 0=0.5x 1=1x 2=2x 3=4x 4=8x 5=16x 6=32x 7=64x 8=128x 9=256x 10=512x
static const uint8_t AS7341_GAIN_LADDER[] = {7, 4, 1, 0};  // 64x -> 8x -> 1x -> 0.5x
static const float AS7341_GAIN_X[] = {0.5, 1, 2, 4, 8, 16, 32, 64, 128, 256, 512};

inline bool as7341_id_ok(I2CBus *bus) {
  uint8_t id;
  if (!rd8(bus, AS7341_ADDR, 0x92, id))
    return false;
  return ((id >> 2) & 0x3F) == 0x09;
}

// One measurement with the given SMUX map; fills out[6] in ADC0..ADC5 order.
inline bool as7341_measure(I2CBus *bus, const uint8_t smux[20], uint8_t gain_reg, uint16_t out[6]) {
  if (!wr8(bus, AS7341_ADDR, 0x80, 0x01))  // ENABLE: PON only
    return false;
  wr8(bus, AS7341_ADDR, 0xAF, 0x10);  // CFG6: next SMUXEN writes config from RAM
  for (uint8_t r = 0; r < 20; r++)
    wr8(bus, AS7341_ADDR, r, smux[r]);
  wr8(bus, AS7341_ADDR, 0x80, 0x11);  // PON | SMUXEN
  uint32_t t0 = esphome::millis();
  uint8_t en = 0x11;
  while (esphome::millis() - t0 < 100) {
    if (rd8(bus, AS7341_ADDR, 0x80, en) && !(en & 0x10))
      break;
    esphome::delay(2);
  }
  if (en & 0x10)
    return false;

  wr8(bus, AS7341_ADDR, 0x81, AS7341_ATIME);
  wr8(bus, AS7341_ADDR, 0xCA, AS7341_ASTEP & 0xFF);
  wr8(bus, AS7341_ADDR, 0xCB, AS7341_ASTEP >> 8);
  wr8(bus, AS7341_ADDR, 0xAA, gain_reg);
  wr8(bus, AS7341_ADDR, 0x80, 0x03);  // PON | SP_EN: start

  t0 = esphome::millis();
  uint8_t status2 = 0;
  while (esphome::millis() - t0 < 300) {
    if (rd8(bus, AS7341_ADDR, 0xA3, status2) && (status2 & 0x40))  // AVALID
      break;
    esphome::delay(5);
  }
  if (!(status2 & 0x40))
    return false;
  uint8_t raw[12], reg = 0x95;
  if (!rd(bus, AS7341_ADDR, &reg, 1, raw, 12))
    return false;
  wr8(bus, AS7341_ADDR, 0x80, 0x01);  // spectral off, stay powered
  for (int i = 0; i < 6; i++)
    out[i] = raw[2 * i] | (raw[2 * i + 1] << 8);
  return true;
}

// Full 10-channel read with auto-ranging gain. Returns the gain used (x) or <0 on failure.
inline float as7341_read_all(I2CBus *bus, uint16_t ch[10], bool &saturated) {
  saturated = false;
  for (uint8_t gain_reg : AS7341_GAIN_LADDER) {
    uint16_t a[6], b[6];
    if (!as7341_measure(bus, SMUX_F1F4_CLEAR_NIR, gain_reg, a))
      return -1;
    // Clear is ADC4 in both maps; if it's pegged, step the gain down and retry.
    if (a[4] >= AS7341_FULL_SCALE - 1 && gain_reg != AS7341_GAIN_LADDER[sizeof(AS7341_GAIN_LADDER) - 1])
      continue;
    if (!as7341_measure(bus, SMUX_F5F8_CLEAR_NIR, gain_reg, b))
      return -1;
    ch[0] = a[0]; ch[1] = a[1]; ch[2] = a[2]; ch[3] = a[3];  // F1..F4
    ch[4] = b[0]; ch[5] = b[1]; ch[6] = b[2]; ch[7] = b[3];  // F5..F8
    ch[8] = b[4];                                            // Clear
    ch[9] = b[5];                                            // NIR
    for (int i = 0; i < 10; i++)
      saturated |= (ch[i] >= AS7341_FULL_SCALE - 1);
    return AS7341_GAIN_X[gain_reg];
  }
  return -1;
}

// ---------------------------------------------------------------- VEML7700
// Ambient light, trunk, bank A. Gain 1x / integration 100 ms -> 0.0576 lux/count.
inline bool veml7700_read(I2CBus *bus, float &lux, uint16_t &raw) {
  static bool configured = false;
  if (!configured) {
    uint8_t cfg[3] = {0x00, 0x00, 0x00};  // ALS_CONF: ALS on, gain 1x, IT 100ms
    if (bus->write(0x10, cfg, 3) != ERROR_OK)
      return false;
    configured = true;
    esphome::delay(180);  // let the first integration window finish
  }
  uint8_t cmd = 0x04, b[2];  // ALS data register
  if (!rd(bus, 0x10, &cmd, 1, b, 2)) {
    configured = false;
    return false;
  }
  raw = b[0] | (b[1] << 8);
  lux = raw * 0.0576f;
  return true;
}

// ---------------------------------------------------------------- MLX90614
// IR thermometer, trunk, bank B. RAM 0x06 = ambient (die), 0x07 = object (leaf).
inline uint8_t crc8_smbus(const uint8_t *d, size_t len) {  // poly 0x07, init 0
  uint8_t crc = 0;
  for (size_t i = 0; i < len; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++)
      crc = (crc & 0x80) ? (crc << 1) ^ 0x07 : crc << 1;
  }
  return crc;
}
inline bool mlx90614_read(I2CBus *bus, uint8_t ram_cmd, float &t_c) {
  uint8_t b[3];
  if (!rd(bus, 0x5A, &ram_cmd, 1, b, 3))
    return false;
  uint16_t raw = b[0] | (b[1] << 8);
  uint8_t pec_src[5] = {0x5A << 1, ram_cmd, (0x5A << 1) | 1, b[0], b[1]};
  if (crc8_smbus(pec_src, 5) != b[2] || (raw & 0x8000))
    return false;
  t_c = raw * 0.02f - 273.15f;
  return true;
}

// ---------------------------------------------------------------- SHTC3
// Humidity + temperature, trunk, bank C. Sleeps between reads.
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
inline bool shtc3_read(I2CBus *bus, float &t_c, float &rh) {
  if (!shtc3_cmd(bus, 0x3517))  // wake up
    return false;
  esphome::delay(1);
  shtc3_cmd(bus, 0x7866);  // measure, normal mode, no clock stretch, T first
  esphome::delay(15);
  uint8_t m[6];
  bool got = false;
  for (int tries = 0; tries < 5 && !got; tries++) {
    got = rd(bus, 0x70, nullptr, 0, m, 6);
    if (!got)
      esphome::delay(5);
  }
  shtc3_cmd(bus, 0xB098);  // back to sleep
  if (!got || crc8_sensirion(m, 2) != m[2] || crc8_sensirion(m + 3, 2) != m[5])
    return false;
  t_c = -45.0f + 175.0f * ((m[0] << 8) | m[1]) / 65536.0f;
  rh = 100.0f * ((m[3] << 8) | m[4]) / 65536.0f;
  return true;
}

// ---------------------------------------------------------------- dashboard
inline void print_as7341(I2CBus *bus, uint8_t sw_addr) {
  if (!probe(bus, sw_addr)) {
    ESP_LOGW(TAG, "  AS7341 spectrum : switch 0x%02X not responding (bank unplugged or unpowered?)", sw_addr);
    return;
  }
  switch_select(bus, sw_addr, 0x01);  // open ch0 -> this bank's AS7341
  if (!probe(bus, AS7341_ADDR) || !as7341_id_ok(bus)) {
    ESP_LOGW(TAG, "  AS7341 spectrum : no reply behind switch 0x%02X (1.8 V rail?)", sw_addr);
    switch_select(bus, sw_addr, 0x00);
    return;
  }
  uint16_t ch[10];
  bool sat;
  float gain = as7341_read_all(bus, ch, sat);
  switch_select(bus, sw_addr, 0x00);  // close so the next bank's AS7341 is unambiguous
  if (gain < 0) {
    ESP_LOGW(TAG, "  AS7341 spectrum : measurement timed out");
    return;
  }
  ESP_LOGI(TAG, "  AS7341 spectrum : 415nm=%-5u 445nm=%-5u 480nm=%-5u 515nm=%-5u 555nm=%-5u", ch[0], ch[1], ch[2], ch[3], ch[4]);
  ESP_LOGI(TAG, "                    590nm=%-5u 630nm=%-5u 680nm=%-5u Clear=%-5u NIR=%-5u  (gain %gx, 50 ms, full scale %u)%s",
           ch[5], ch[6], ch[7], ch[8], ch[9], gain, AS7341_FULL_SCALE, sat ? "  SATURATED" : "");
}

inline void run(I2CBus *bus) {
  close_all_switches(bus);

  ESP_LOGI(TAG, "================== LEAF SENSOR v2 r2  live readings ==================");

  // ---- Bank A: top arm, faces the sky
  ESP_LOGI(TAG, "Bank A  (top arm, faces sky)");
  float lux;
  uint16_t raw;
  if (veml7700_read(bus, lux, raw))
    ESP_LOGI(TAG, "  VEML7700 light  : %.1f lux  (raw %u%s)", lux, raw, raw == 0xFFFF ? ", SATURATED" : "");
  else
    ESP_LOGW(TAG, "  VEML7700 light  : not responding");
  print_as7341(bus, 0x71);

  // ---- Bank B: underneath the leaf
  ESP_LOGI(TAG, "Bank B  (under leaf)");
  float t_obj, t_amb;
  bool ok_o = mlx90614_read(bus, 0x07, t_obj);
  bool ok_a = mlx90614_read(bus, 0x06, t_amb);
  if (ok_o && ok_a)
    ESP_LOGI(TAG, "  MLX90614 IR temp: leaf %.2f C   sensor body %.2f C", t_obj, t_amb);
  else
    ESP_LOGW(TAG, "  MLX90614 IR temp: not responding / checksum error");
  print_as7341(bus, 0x72);

  // ---- Bank C: 45 degree arm, faces the top of the leaf
  ESP_LOGI(TAG, "Bank C  (45 deg arm, faces leaf top)");
  float t_air, rh;
  if (shtc3_read(bus, t_air, rh))
    ESP_LOGI(TAG, "  SHTC3 air       : %.2f C   %.1f %%RH%s", t_air, rh, rh > 95 ? "  (pegged: optics may be fogged)" : "");
  else
    ESP_LOGW(TAG, "  SHTC3 air       : not responding / checksum error");
  print_as7341(bus, 0x73);

  ESP_LOGI(TAG, "");
}

}  // namespace leaf_demo
