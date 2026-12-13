# Leaf sensor v2 r2

Three small sensor boards (banks A, B and C) chained together over Qwiic
cables and read by a microcontroller with a Qwiic / STEMMA QT port. The
Adafruit ESP32 Feather V2 in the box already has the firmware on it: plug it
into USB, open a serial monitor, and you get readings.

What's in this folder:

- `code/arduino/leaf_firmware/` is the firmware, a plain Arduino sketch. It prints
  readings, runs a 31-check self-test at power-up, and has two power
  configurations described below. It builds for the Feather ESP32 V2 and the
  Metro RP2350 and should port to anything else with Wire and a Qwiic port.
- `code/arduino/build.sh` plus three double-clickable `.command` files compile
  and flash it using the `arduino-cli` that ships inside Arduino IDE 2.
- `WEATHERPROOFING.md` covers coating and protecting the boards outdoors.
  Read it before spraying anything; the sensors can't be coated.
- `code/leaf_demo/` and `code/sensortest/` are the earlier ESPHome versions of the
  same firmware and self-test. They still work but need ESPHome installed;
  the Arduino sketch replaces both.
- `PCB/` is the KiCad 9 project for the three bank boards: schematic
  (`leaf_sensor_v2.kicad_sch` with one sheet per bank), board file, the
  project's own symbol and footprint libraries, and the ERC/DRC reports.
  Every part carries an `LCSC` field.
- `PCB/production/` is what JLCPCB needs to make and assemble more boards:
  the BOM with LCSC part numbers, the pick-and-place file, the panelized
  gerbers, and the ordering options used for the first run. See "Making
  more boards" at the end.

## Just looking at readings

1. Plug the sensor chain into the board's STEMMA QT connector. Either end of
   the chain works, it's a daisy chain.
2. Plug the board into USB.
3. Open a serial monitor at 115200 baud. On a Mac or Linux box,
   `screen /dev/cu.usbserial-XXXX 115200` does it (find the name with
   `ls /dev/cu.*`; on Linux it's `/dev/ttyUSB0`; quit screen with Ctrl-A then
   K). The Arduino IDE's serial monitor works too.

On power-up you get a banner naming the board and power mode, then the
self-test (see below), then a block of readings every 10 seconds:

```
================== LEAF SENSOR v2 r2  live readings ==================
Bank A  (top arm, faces sky)
  VEML7700 light  : 231.8 lux  (raw 4024)
  AS7341 spectrum : 415nm=38    445nm=79    480nm=96    515nm=267   555nm=334
                    590nm=671   630nm=974   680nm=403   Clear=1908  NIR=141    (gain 64x, 50 ms, full scale 18000)
Bank B  (under leaf)
  MLX90614 IR temp: leaf 25.43 C   sensor body 25.09 C
  AS7341 spectrum : ...
Bank C  (45 deg arm, faces leaf top)
  SHTC3 air       : 25.27 C   25.1 %RH
  AS7341 spectrum : ...
```

If a bank is unplugged or unpowered, its lines say so and the rest keeps
printing. In the low-power configuration the board resets between readings,
so you'll also see the ESP32's boot messages scroll past each time; that's
normal.

## The sensors

Bank A sits on the top arm facing the sky. It has a VEML7700 ambient light
sensor (address 0x10) and an AS7341 spectral sensor. The VEML7700 is set to
gain 1x and a 100 ms integration, which works out to 0.0576 lux per count and
tops out around 3770 lux before `raw` pegs at 65535 (the firmware marks that
SATURATED). That's fine indoors and in shade. Direct sun needs a lower gain,
see "Changing things" below.

Bank B is underneath the leaf. It has an MLX90614 infrared thermometer
(0x5A) and an AS7341 looking at the underside of the leaf. The MLX90614 line
shows two numbers: `leaf` is the object temperature it sees through its
window, `sensor body` is the sensor's own die. It assumes an emissivity of
1.0; leaves are roughly 0.95 to 0.98, so the leaf reading comes out slightly
low when the leaf is warmer than its surroundings.

Bank C is on the 45 degree arm, aimed at the top of the leaf. It has an SHTC3
(0x70) for air temperature and humidity, and an AS7341. If the humidity
reads above 95% the firmware adds a note, because inside a closed box that
usually means there's dew on the optics too.

The three AS7341s all have the same fixed address, 0x39, so each one sits
behind a TCA9543A I2C switch (0x71, 0x72, 0x73 for banks A, B, C). The
firmware opens one switch at a time. You don't have to think about this
unless you're writing your own code.

AS7341 channels, left to right: F1 415 nm (violet), F2 445, F3 480 (blue),
F4 515 (green), F5 555, F6 590 (yellow), F7 630 (orange), F8 680 nm (red),
Clear (no filter), NIR (about 910 nm). These are raw ADC counts, not
calibrated irradiance. To compare readings taken at different gains, divide
by the gain. The firmware starts at 64x and steps down through 8x, 1x and
0.5x whenever the Clear channel pegs, so outdoor lines will show a different
gain than indoor ones. Full scale is 18000 counts at the 50 ms integration
time used here.

## The two power configurations

The sensor chain draws roughly 1.6 to 2 mA when left on, almost all of it
the MLX90614 (about 1.4 mA by its datasheet) plus the three 1.8 V regulators
feeding the AS7341s (about 55 µA each, and they can't be told to sleep).
That's 40 to 50 mAh a day, which matters on a battery and not at all on
mains. So there are two ways to run the firmware, picked by `POWER_MODE` at
the top of `leaf_firmware.ino` (or by which `.command` file you double-click).

**Portable** (`POWER_SENSOR_SLEEP`, the default). The Qwiic rail stays on.
Between readings the firmware puts the AS7341s, the VEML7700 and the MLX90614
to sleep over I2C; the SHTC3 sleeps on its own. No special hardware, so this
runs on any board with a Qwiic port. The regulators' quiescent current is the
only thing left, around 10% of always-on.

**Low power** (`POWER_RAIL_CYCLE`). The firmware cuts the Qwiic 3.3 V rail
between readings and the microcontroller deep-sleeps; each wake-up powers the
chain, waits for it to settle, reads everything once, and goes back to sleep.
The chain's average draw becomes microamps. This needs two things: a GPIO
that switches the rail, and a core with deep sleep. The Feather ESP32 V2 has
both (GPIO2 gates its STEMMA QT power). On a board with no rail switch, such
as the Metro RP2350, add a load-switch breakout or a P-channel MOSFET inline
on the Qwiic VCC wire, drive its enable from a spare pin, and name that pin
as `LEAF_RAIL_PIN` in `board.h`. Without deep sleep the firmware still cuts
the rail but the MCU just waits, which saves far less; the MCU awake draws
more than the whole sensor chain does.

Which to present: low power if the deployment is on a battery and the
controller is the Feather; portable for everything else. The sensor saving
only counts when the controller sleeps too.

There's also `POWER_ALWAYS_ON`, which does nothing clever. Useful on the
bench.

## Building and flashing

You need Arduino IDE 2 (for its bundled `arduino-cli`) or `arduino-cli` on
its own, plus the board core: "esp32" by Espressif for the Feather, and
"Raspberry Pi Pico/RP2040/RP2350" by Earle Philhower for the Metro. Both are
installed through Boards Manager in the IDE.

On a Mac, double-click one of these in `code/arduino/`:

- `flash_feather_portable.command`: compile the portable configuration,
  flash the Feather, open a monitor.
- `flash_feather_lowpower.command`: same, low-power configuration.
- `compile_metro.command`: compile-check both configurations for the Metro
  RP2350 without flashing.

Each one writes a log next to itself. If macOS refuses to open a `.command`
file because it arrived as a download, right-click it and pick Open once.

From a terminal on any OS:

```sh
cd code/arduino
./build.sh feather flash 1    # portable
./build.sh feather flash 2    # low power
./build.sh metro flash 1      # Metro RP2350 (needs a rail switch for mode 2)
./build.sh all                # compile both boards, flash nothing
```

Or open `code/arduino/leaf_firmware/leaf_firmware.ino` in the Arduino IDE, pick
the board, set `POWER_MODE` at the top of the file, and press Upload.

One thing to know about the Metro: arduino-pico cores older than the Metro
RP2350 (4.4.x and earlier) have no entry for it. `build.sh` notices and
compiles for the generic RP2350 target with the Metro's pins forced instead.
That's fine for a compile check and will most likely run, but update the
core before flashing a Metro you care about. The Metro build has been
compiled, not run on hardware; the Feather build has been run in all three
modes.

## Changing things

All in `code/arduino/leaf_firmware/`:

- Power mode and read interval: `POWER_MODE` and `READ_INTERVAL_S` at the
  top of `leaf_firmware.ino`. `SELFTEST_AT_BOOT` turns the self-test off if
  you don't want it.
- A new board: add a block to `board.h` with its Qwiic SDA/SCL pins and, if
  it has one, its rail-switch pin.
- AS7341 integration time or gain ladder: `AS7341_ATIME`, `AS7341_ASTEP` and
  `AS7341_GAIN_LADDER` near the top of `leaf_sensors.h`.
- VEML7700 for bright sun: in `leaf_sensors.h`, `veml7700_config()` sets gain
  and integration time, and the lux-per-count factor in `veml7700_read()` has
  to change to match. The table is in Vishay's VEML7700 application note.
- Logging somewhere other than USB serial: everything that reads a sensor
  returns plain numbers, so WiFi, SD card or LoRa is a matter of replacing
  the `Serial.println` calls in `dashboard()`.

## The self-test

At power-up (not on wake from deep sleep) the firmware runs 31 checks
against the schematic and prints PASS or FAIL for each: all the expected
addresses present and nothing unexpected on the bus, each switch selects and
reads back, each AS7341 answers with the right chip ID and completes a
measurement, the spare switch channel is empty, each AS7341 disappears again
when its switch closes, and the three trunk sensors return checksum-clean
data in sane ranges. The last line is either `ALL 31 CHECKS PASSED` or
`N FAILED / M passed`. Power-cycle the board to run it again, for instance
after rework, recabling or conformal coating.

It checks that the boards are built and wired right. It does not check
calibration. The end of `WEATHERPROOFING.md` has a few cheap reference points
if you ever need those.

## When something's wrong

Every sensor reports "not responding": the chain isn't plugged into the
STEMMA QT port, or (Feather) the rail pin isn't being driven high.

A whole bank missing, switch and all: the cable between that bank and the one
before it, or that bank's 3.3 V. Everything downstream of a bad cable
disappears too.

A switch answers but the AS7341 behind it doesn't: that bank's 1.8 V
regulator (the AP2112K), or the AS7341 itself.

Readings fine, then intermittent checksum errors once it's outdoors:
condensation or corrosion on the I2C traces. This is exactly what the
conformal coating in `WEATHERPROOFING.md` is for.

SHTC3 pegged near 100% RH: dew. Don't trust the optical readings from that
pass.

The flash tool says the serial port is busy: another serial monitor is still
attached to it. Close that one.

Flashing the Feather fails with "Unable to verify flash chip connection":
the upload speed is too high for your USB cable or hub. `build.sh` already
uses 230400; drop it to 115200 in the `fqbn_for` line if it still happens.

## Making more boards

`PCB/production/` has everything for a JLCPCB PCBA order of the three-bank set:

- `leaf_sensor_v2_r2_bom_jlcpcb.csv`: the BOM in JLCPCB's column layout
  (Designator, Footprint, Quantity, Value, LCSC Part #). Every one of the
  44 placed parts has an LCSC number; test pads and the two pull-up solder
  jumpers are deliberately left out.
- `leaf_sensor_v2_r2_cpl_jlcpcb.csv`: pick-and-place positions, top side,
  same designators as the BOM.
- `leaf_sensor_v2_r2_gerbers_panelized.zip`: one 3-bank set with production
  rails, 101.35 x 117.48 mm.
- `ordering_instructions.txt`: the board options from the first order (2
  layers, 1.6 mm, lead-free HASL, red mask).
- `lcsc_stock_check_<date>.log`: the last live check of every part against
  JLCPCB's catalog. Re-check before ordering; stock moves.

Things to know when you order:

- All 12 part numbers were in stock on 2026-12-09. The MLX90614
  (C3663353) was the thin one at 153 units; it's one per set, but check it
  first if you're ordering more than a handful of sets.
- Three parts are JLCPCB "Basic" (the 100 nF caps and both resistor values),
  nine are "Extended". Extended parts carry a per-part loading fee on top of
  the component price. If that matters, the 1 µF cap (C59782) is the one
  Extended part that almost certainly has a Basic equivalent; swap it in
  the schematic's LCSC field and re-export.
- The Qwiic connectors are C3029343, a XUNPU 1 mm pitch right-angle
  connector that mates with standard Qwiic/STEMMA QT cables. It is not the
  JST-branded SM04B-SRSS-TB, though the footprint is the same.
- Part numbers live in the schematic as an `LCSC` field on every symbol, so
  any BOM you export from KiCad carries them. The KiCad project is in
  `PCB/`; open `PCB/leaf_sensor_v2.kicad_pro`.

## References

- Schematic and PCB: `PCB/leaf_sensor_v2.kicad_pro` (KiCad 9).
- [Adafruit ESP32 Feather V2 pinout](https://learn.adafruit.com/adafruit-esp32-feather-v2/pinouts)
- [Adafruit Metro RP2350 guide](https://learn.adafruit.com/adafruit-metro-rp2350)
- Datasheets: ams AS7341, Vishay VEML7700, Melexis MLX90614, Sensirion
  SHTC3, TI TCA9543A, Diodes AP2112K.
