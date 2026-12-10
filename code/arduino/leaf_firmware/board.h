// Board-specific pins for the leaf sensor firmware.
//
// Two things vary between controllers:
//   1. Which pins the Qwiic / STEMMA QT connector is on.
//   2. Whether there is a GPIO that switches the connector's 3.3 V rail.
//      The Adafruit Feather ESP32 V2 has one built in (GPIO2). Boards
//      without one can add a P-channel MOSFET or a load-switch breakout
//      inline on the Qwiic VCC wire and name its control pin here.
//
// Add a block for a new board by copying one of these. If the board isn't
// recognised, the sketch falls back to Wire's default pins and no rail switch,
// which is the "portable" configuration.
#pragma once

#if defined(ARDUINO_ADAFRUIT_FEATHER_ESP32_V2)
  #define BOARD_NAME        "Adafruit Feather ESP32 V2"
  #define LEAF_SDA          22
  #define LEAF_SCL          20
  #define LEAF_RAIL_PIN     2        // gates 3.3 V to STEMMA QT (and the NeoPixel)
  #define LEAF_RAIL_ON      HIGH
  #define LEAF_HAS_DEEP_SLEEP 1

#elif defined(LEAF_BOARD_METRO_RP2350) || defined(ARDUINO_ADAFRUIT_METRO_RP2350) || defined(ARDUINO_ADAFRUIT_METRO_RP2350_PSRAM)
  // LEAF_BOARD_METRO_RP2350 is passed by build.sh when the installed arduino-pico
  // core is too old to know the Metro RP2350 and it compiles for generic_rp2350.
  #define BOARD_NAME        "Adafruit Metro RP2350"
  #define LEAF_SDA          20       // STEMMA QT shares the SDA/SCL header pins, I2C0
  #define LEAF_SCL          21
  // No built-in switch. If you add a load switch on the Qwiic VCC wire,
  // set its control pin here and the sketch will drive it.
  // #define LEAF_RAIL_PIN  5
  // #define LEAF_RAIL_ON   HIGH
  #define LEAF_HAS_DEEP_SLEEP 0

#elif defined(ARDUINO_ADAFRUIT_FEATHER_RP2350_HSTX)
  #define BOARD_NAME        "Adafruit Feather RP2350"
  #define LEAF_SDA          PIN_WIRE0_SDA
  #define LEAF_SCL          PIN_WIRE0_SCL
  #define LEAF_HAS_DEEP_SLEEP 0

#else
  #define BOARD_NAME        "generic (Wire default pins, no rail switch)"
  #define LEAF_HAS_DEEP_SLEEP 0
#endif

#if defined(LEAF_RAIL_PIN)
  #define LEAF_HAS_RAIL_SWITCH 1
#else
  #define LEAF_HAS_RAIL_SWITCH 0
#endif
