// Leaf Sensor v2 r2 firmware (Arduino).
//
// Reads the three-bank Qwiic sensor chain and prints a dashboard over USB
// serial at 115200 baud. Optionally runs the 31-check self-test at boot.
//
// Pick a power mode below. Two of them are the configurations worth
// presenting:
//
//   POWER_SENSOR_SLEEP  "portable": the Qwiic rail stays on, sensors are put
//                       to sleep between readings in software. Runs on any
//                       board with a Qwiic port (Metro RP2350, any ESP32, etc).
//
//   POWER_RAIL_CYCLE    "low power": the Qwiic 3.3 V rail is switched off
//                       between readings and the MCU deep-sleeps. Needs a
//                       board with a rail switch (Feather ESP32 V2 has one on
//                       GPIO2; others need a load switch, see board.h) and a
//                       core with deep sleep (ESP32). On a board without deep
//                       sleep it still cuts the rail but the MCU just waits.
//
//   POWER_ALWAYS_ON     bench mode: nothing sleeps, simplest possible loop.
//
// Board pins live in board.h. Sensor code lives in leaf_sensors.h.

#include <Wire.h>
#include "board.h"
#include "leaf_sensors.h"
#include "selftest.h"

// ------------------------------------------------------------ configuration
#define POWER_ALWAYS_ON     0
#define POWER_SENSOR_SLEEP  1
#define POWER_RAIL_CYCLE    2

#ifndef POWER_MODE
#define POWER_MODE          POWER_SENSOR_SLEEP
#endif

#define READ_INTERVAL_S     10      // seconds between readings
#define SELFTEST_AT_BOOT    1       // 1 = run the 31-check self-test once at power-up
#define SERIAL_WAIT_MS      5000    // boot pause so a serial monitor can catch the banner
// ---------------------------------------------------------------------------

#if LEAF_HAS_DEEP_SLEEP
#include <esp_sleep.h>
#include <driver/gpio.h>
#endif

static char line[160];
#if LEAF_HAS_DEEP_SLEEP
RTC_DATA_ATTR  // survives deep sleep so the header stays truthful in rail-cycle mode
#endif
static int selftest_failed = -1;  // -1 = not run, else number of failed checks

// ------------------------------------------------------------ rail + bus
static void rail(bool on) {
#if LEAF_HAS_RAIL_SWITCH
  #if LEAF_HAS_DEEP_SLEEP
  gpio_hold_dis((gpio_num_t) LEAF_RAIL_PIN);
  #endif
  pinMode(LEAF_RAIL_PIN, OUTPUT);
  digitalWrite(LEAF_RAIL_PIN, on ? LEAF_RAIL_ON : !LEAF_RAIL_ON);
#else
  (void) on;
#endif
}

static void bus_begin() {
#if defined(LEAF_SDA) && defined(LEAF_SCL)
  #if defined(ARDUINO_ARCH_ESP32)
  Wire.begin(LEAF_SDA, LEAF_SCL);
  #else
  Wire.setSDA(LEAF_SDA);
  Wire.setSCL(LEAF_SCL);
  Wire.begin();
  #endif
#else
  Wire.begin();
#endif
  Wire.setClock(100000);
}

// Tri-state SDA/SCL so nothing back-powers the sensors through their ESD
// diodes while the rail is off.
static void bus_release() {
  Wire.end();
#if defined(LEAF_SDA) && defined(LEAF_SCL)
  pinMode(LEAF_SDA, INPUT);
  pinMode(LEAF_SCL, INPUT);
#endif
}

// After the rail comes up: the AS7341 1.8 V LDOs need to settle and the
// MLX90614 allows 0.25 s after POR before its output is valid.
static void chain_power_up() {
  rail(true);
  delay(50);
  bus_begin();
  delay(300);
  leaf::close_all_switches();
  leaf::veml7700_config(false);
  delay(180);  // first VEML7700 integration window
}

// ------------------------------------------------------------ sensor sleep/wake
static void sensors_sleep() {
  for (uint8_t sw = 0x71; sw <= 0x73; sw++) {
    leaf::switch_select(sw, 0x01);
    leaf::as7341_power(false);
    leaf::switch_select(sw, 0x00);
  }
  leaf::veml7700_config(true);
  leaf::mlx90614_sleep();
  // SHTC3 already sleeps after every read.
}

static void sensors_wake() {
#if defined(LEAF_SDA) && defined(LEAF_SCL)
  leaf::mlx90614_wake(LEAF_SDA, LEAF_SCL);
#else
  leaf::mlx90614_wake(SDA, SCL);
#endif
  bus_begin();
  leaf::veml7700_config(false);
  delay(300);  // MLX90614 Tvalid 0.25 s, VEML7700 first integration
}

// ------------------------------------------------------------ dashboard
static void print_as7341(uint8_t sw_addr) {
  using namespace leaf;
  if (!probe(sw_addr)) {
    snprintf(line, sizeof(line), "  AS7341 spectrum : switch 0x%02X not responding (bank unplugged or unpowered?)", sw_addr);
    Serial.println(line);
    return;
  }
  switch_select(sw_addr, 0x01);
  if (!probe(AS7341_ADDR) || !as7341_id_ok()) {
    snprintf(line, sizeof(line), "  AS7341 spectrum : no reply behind switch 0x%02X (1.8 V rail?)", sw_addr);
    Serial.println(line);
    switch_select(sw_addr, 0x00);
    return;
  }
  uint16_t ch[10];
  bool sat;
  float gain = as7341_read_all(ch, sat);
  switch_select(sw_addr, 0x00);
  if (gain < 0) {
    Serial.println("  AS7341 spectrum : measurement timed out");
    return;
  }
  snprintf(line, sizeof(line), "  AS7341 spectrum : 415nm=%-5u 445nm=%-5u 480nm=%-5u 515nm=%-5u 555nm=%-5u",
           ch[0], ch[1], ch[2], ch[3], ch[4]);
  Serial.println(line);
  snprintf(line, sizeof(line), "                    590nm=%-5u 630nm=%-5u 680nm=%-5u Clear=%-5u NIR=%-5u  (gain %gx, 50 ms, full scale %u)%s",
           ch[5], ch[6], ch[7], ch[8], ch[9], (double) gain, AS7341_FULL_SCALE, sat ? "  SATURATED" : "");
  Serial.println(line);
}

static void dashboard() {
  using namespace leaf;
  close_all_switches();
  Serial.println("================== LEAF SENSOR v2 r2  live readings ==================");
  if (selftest_failed == 0)
    Serial.println("(boot self-test: all 31 checks passed)");
  else if (selftest_failed > 0) {
    snprintf(line, sizeof(line), "(boot self-test: %d check(s) FAILED; power-cycle with a monitor open for details)", selftest_failed);
    Serial.println(line);
  }

  Serial.println("Bank A  (top arm, faces sky)");
  float lux; uint16_t raw;
  if (veml7700_read(lux, raw)) {
    snprintf(line, sizeof(line), "  VEML7700 light  : %.1f lux  (raw %u%s)", (double) lux, raw, raw == 0xFFFF ? ", SATURATED" : "");
    Serial.println(line);
  } else
    Serial.println("  VEML7700 light  : not responding");
  print_as7341(0x71);

  Serial.println("Bank B  (under leaf)");
  float t_obj, t_amb;
  bool ok_o = mlx90614_read(0x07, t_obj);
  bool ok_a = mlx90614_read(0x06, t_amb);
  if (ok_o && ok_a) {
    snprintf(line, sizeof(line), "  MLX90614 IR temp: leaf %.2f C   sensor body %.2f C", (double) t_obj, (double) t_amb);
    Serial.println(line);
  } else
    Serial.println("  MLX90614 IR temp: not responding / checksum error");
  print_as7341(0x72);

  Serial.println("Bank C  (45 deg arm, faces leaf top)");
  float t_air, rh;
  if (shtc3_read(t_air, rh)) {
    snprintf(line, sizeof(line), "  SHTC3 air       : %.2f C   %.1f %%RH%s", (double) t_air, (double) rh,
             rh > 95 ? "  (pegged: optics may be fogged)" : "");
    Serial.println(line);
  } else
    Serial.println("  SHTC3 air       : not responding / checksum error");
  print_as7341(0x73);
  Serial.println();
}

// ------------------------------------------------------------ sleep between readings
static void wait_between_readings() {
#if POWER_MODE == POWER_ALWAYS_ON
  delay(READ_INTERVAL_S * 1000UL);

#elif POWER_MODE == POWER_SENSOR_SLEEP
  sensors_sleep();
  delay(READ_INTERVAL_S * 1000UL);
  sensors_wake();

#elif POWER_MODE == POWER_RAIL_CYCLE
  bus_release();
  rail(false);
  #if LEAF_HAS_DEEP_SLEEP
  Serial.flush();
  gpio_hold_en((gpio_num_t) LEAF_RAIL_PIN);   // keep the rail off through deep sleep
  gpio_deep_sleep_hold_en();
  esp_sleep_enable_timer_wakeup((uint64_t) READ_INTERVAL_S * 1000000ULL);
  esp_deep_sleep_start();                     // execution resumes in setup()
  #else
  delay(READ_INTERVAL_S * 1000UL);            // no deep sleep on this core: rail off, MCU waits
  chain_power_up();
  #endif
#endif
}

static bool cold_boot() {
#if LEAF_HAS_DEEP_SLEEP
  return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_UNDEFINED;
#else
  return true;
#endif
}

// ------------------------------------------------------------ arduino
void setup() {
  Serial.begin(115200);
  if (cold_boot()) {
    // Give a serial monitor time to attach so the banner and self-test are
    // seen. Boards with a USB-UART bridge (Feather ESP32 V2) never report a
    // host, so this is a plain wait rather than a check of Serial.
    uint32_t t0 = millis();
    while (millis() - t0 < SERIAL_WAIT_MS) delay(10);
  }

  chain_power_up();

  if (cold_boot()) {
    snprintf(line, sizeof(line), "leaf_firmware on %s, power mode %s, interval %u s", BOARD_NAME,
             POWER_MODE == POWER_ALWAYS_ON ? "always-on" : POWER_MODE == POWER_SENSOR_SLEEP ? "sensor-sleep" : "rail-cycle",
             (unsigned) READ_INTERVAL_S);
    Serial.println(line);
#if LEAF_HAS_RAIL_SWITCH
    Serial.println("rail switch: yes");
#else
    Serial.println("rail switch: none on this board (POWER_RAIL_CYCLE would leave the rail on)");
#endif
#if SELFTEST_AT_BOOT
    selftest::run();
    selftest_failed = selftest::fail_count;
#endif
  }

#if POWER_MODE == POWER_RAIL_CYCLE && LEAF_HAS_DEEP_SLEEP
  // Each wake from deep sleep runs setup() again: read once, then sleep.
  dashboard();
  wait_between_readings();
#endif
}

void loop() {
  dashboard();
  wait_between_readings();
}
