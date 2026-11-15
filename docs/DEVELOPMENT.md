# Development & Operation

[Back to the project](../README.md)

## Toolchain & Dependencies

The project was developed in C++ using VS Code and PlatformIO with the Arduino framework. The existing [configuration](../platformio.ini) targets `atmelmegaavr` / `nano_every` and declares:

- Adafruit PWM Servo Driver Library
- Adafruit RTClib
- mathertel RotaryEncoder
- mathertel OneButton

Platform and library versions are not pinned. Record resolved versions when reproducing a build. Use the dependencies declared by PlatformIO; the older library bundled in the supplier ZIP is an archival reference and lacks APIs used by this firmware.

| Environment | Selected source | Purpose |
|---|---|---|
| `nano_every_uhr` (default) | [Uhr_V2.cpp](../src/Uhr_V2.cpp) | Clock with incremental four-servo movement and encoder menu |
| `nano_every_uhr_v1` | [Uhr_V1.cpp](../src/Uhr_V1.cpp) | Earlier clock implementation with sequential blocking movement |
| `nano_every_test` | [testprogramm.cpp](../src/testprogramm.cpp) | Potentiometer-based calibration of one selected servo |

[MCUTest.cpp](../src/MCUTest.cpp) is a minimal pin-direction experiment, excluded from all three environments. Source filters select one program at a time because each contains its own `setup()` and `loop()`.

## Build, Upload & Monitor

Open the repository root in PlatformIO. Build V2 with:

```sh
pio run -e nano_every_uhr
```

The committed configuration contains the author's Linux USB device path for both upload and monitoring. Replace `upload_port` and `monitor_port` locally, or override them explicitly:

```sh
pio run -e nano_every_uhr -t upload --upload-port /dev/ttyACM0
pio device monitor --port /dev/ttyACM0 --baud 57600
```

`/dev/ttyACM0` is only an example; Windows and other machines use different port names. Substitute `nano_every_test` for the calibration program. Read its [procedure](SERVO_CALIBRATION.md) before enabling servo power.

The documentation revision was checked against the source but not compiled: PlatformIO is not installed in the documentation environment. No connected clock was available for upload, motion tests, or new measurements.

## V2 Startup & Clock Flow

1. Drive OE HIGH to disable PWM outputs, initialize the button and serial output, and wait 1.5 seconds.
2. Run GPIO-based I²C bus recovery before the libraries initialize Wire.
3. Attempt PCA9685 initialization up to five times, then RTC initialization up to five times, with 500 ms between failed attempts.
4. Set I²C to 100 kHz and configure the PCA9685 oscillator estimate to `26134940` Hz, followed by the requested 50 Hz PWM frequency.
5. Enable PWM outputs by setting OE LOW.

Failures handled by the startup checks enter an infinite wait with outputs disabled. The retry loops do not guarantee a timeout if a library call itself blocks.

In automatic mode, `GetTime()` splits the RTC hours and minutes into four decimal digits. The lookup table converts those digits into pulse widths for channels 12–15. `DriveServos()` accepts a new target set when the preceding movement completes, then updates active servos with a `millis()` interval. The first commanded positions are sent directly because no measured starting positions are available.

“Finished” means that the target pulse widths have been sent. There is no position feedback confirming physical arrival, and I²C calls can still block. The incremental schedule therefore does not establish a fully non-blocking or fault-tolerant system.

## Setting the Time

The V2 menu operates through **double-clicks**:

| Double-click count | Action |
|---|---|
| 1 | Enter manual mode; the stored setting digits start at zero; select hour tens |
| 2 | Select hour units |
| 3 | Select minute tens |
| 4 | Select minute units |
| 5 | Write the selected time to the RTC and return to automatic mode |

Rotate the encoder to change the selected digit. The firmware uses a threshold of five library position counts per adjustment; this is not necessarily five physical detents. Encoder changes are accepted when the commanded movement has completed. Increments are limited to valid hours and minutes; decrementing below zero resets that digit to zero rather than wrapping to its maximum.

Saving preserves the RTC's current date and resets seconds to zero. The menu does not set the date. For initial date/time provisioning, the source contains a commented `rtc.adjust(DateTime(F(__DATE__), F(__TIME__)))` line: enabling it for one upload sets build time on startup; disable it and upload again to avoid resetting time at every boot. Build time includes upload delay and is not precision synchronization.

## Development History & Remaining Work

The [original notes](../NOTIZEN.md) show the progression from pulse calculations and per-digit measurements to coordinated motion and an encoder menu. Some entries are plans rather than implemented behavior: there is no EEPROM-based first-configuration flag or automatic first-boot setup in V2. The RTC module's external EEPROM is unused.

V1 uses a fixed-step blocking movement loop and has no V2 encoder menu. Its loop can fail to reach a target when the pulse-width difference is not divisible by its 5 µs step. It is retained as development history, not recommended as the starting point.

V2's calibration table differs from the earlier notes and V1, including several minute-unit positions; those differences were preserved. Use the actual V2 table and remeasure your build. Runtime RTC data validation, oscillator-stop/lost-power handling, communication timeouts, and recovery during operation remain areas for future improvement. The [rapid-reset I²C limitation](I2C_TROUBLESHOOTING.md) is still open.
