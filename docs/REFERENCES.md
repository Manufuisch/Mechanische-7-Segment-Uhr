# References & Preserved Material

[Back to the project](../README.md)

## Project Sources

Technical descriptions were checked against all four project source files, `platformio.ini`, the original `NOTIZEN.md`, and the supplied German I²C investigation. The original files are evidence of development history; plans and ambiguous units are not automatically treated as implemented or validated specifications.

The [SpaceMouse Calibration Utility](https://github.com/Manufuisch/SpaceMouse-Calibration-Utility) provided the documentation model: project overview, motivation, illustrated hardware, setup, technical explanation, AI transparency, and original-project credits.

## Original Mechanical Projects

- [Thingiverse 5066794](https://www.thingiverse.com/thing:5066794) — original mechanical reference supplied by the author. Full title, creator, and license could not be independently verified through the available automated access.
- [Digital clock with mechanical 7-segment display units, by shiura — Thingiverse 5437453](https://www.thingiverse.com/thing:5437453) — clock assembly reference supplied by the author; title and creator were available in the listing metadata. Full license text could not be verified.

Use the original listings for printable parts, assembly guidance, and applicable terms. No mechanical design files are claimed as original work in this repository.

## Primary Technical Sources

| Source | Used to check |
|---|---|
| [Arduino Nano Every datasheet](https://docs.arduino.cc/resources/datasheets/ABX00028-datasheet.pdf) | Board identity, logic compatibility, and pin functions |
| [NXP PCA9685 datasheet](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf) | Internal oscillator, 12-bit period, prescaler, and OE |
| [Analog Devices / Maxim DS3231 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ds3231.pdf) | RTC interface, backup supply, reset behavior, and I²C synchronization |
| [NXP UM10204 I²C specification](https://www.nxp.com/docs/en/user-guide/UM10204.pdf) | Bus idle, pull-ups, and §3.1.16 bus clear |
| [PlatformIO Nano Every board documentation](https://docs.platformio.org/en/latest/boards/atmelmegaavr/nano_every.html) | PlatformIO board identifier |

The [ServoDatabase Corona DS-939MG page](https://servodatabase.com/servo/corona/ds-939mg) is the servo reference linked in the original notes. It is a secondary source, not sufficient evidence that the program's full 700–2400 µs range is manufacturer-approved for the installed mechanism.

## Software Dependencies & Credits

| Dependency | Upstream |
|---|---|
| Arduino megaAVR core / Wire | [arduino/ArduinoCore-megaavr](https://github.com/arduino/ArduinoCore-megaavr) |
| Adafruit PWM Servo Driver Library | [adafruit/Adafruit-PWM-Servo-Driver-Library](https://github.com/adafruit/Adafruit-PWM-Servo-Driver-Library) |
| Adafruit RTClib | [adafruit/RTClib](https://github.com/adafruit/RTClib) |
| RotaryEncoder | [mathertel/RotaryEncoder](https://github.com/mathertel/RotaryEncoder) |
| OneButton | [mathertel/OneButton](https://github.com/mathertel/OneButton) |

Consult each upstream repository for its license and notices. The existing PlatformIO dependencies are unpinned; a current upstream implementation does not establish which version was installed during the original measurements.

## Existing Reference Files

These files were relocated without changing their contents. They are third-party reference material, not project-specific source code.

| Current location | Previous root filename | Contents |
|---|---|---|
| [Nano Every datasheet](reference/nano-every-datasheet.pdf) | `ABX00028-datasheet.pdf` | Arduino board manual |
| [Rotary encoder product sheet](reference/rotary-encoder-4duinoB16.pdf) | `3bf030891416599e95ffdfdf16c33262.pdf` | ALLNET 4duinoB16 product sheet; does not prove the photographed encoder is that exact model |
| [RTC reference archive](reference/CP14003-rtc-reference.zip) | `CP14003.zip` | DS3231/24C32 datasheets, module schematic, and supplier example code |
| [PWM reference archive](reference/QT08015-pwm-reference.zip) | `QT08015.zip` | PCA9685 datasheet, schematic, Adafruit guide, old library, and examples |

The RTC archive contains an Eric Ayars / John Hubert DS3231 library and examples, an AT24C32 Wire example, and an AVR internal-EEPROM wrapper. That wrapper uses `avr/eeprom.h`; its presence in the archive does not mean the clock uses an external EEPROM or that the wrapper controls the AT24C32.

The PWM archive contains an older Adafruit library with `void begin()` and no `setOscillatorFrequency()` or `writeMicroseconds()` methods. It is not a drop-in replacement for the PlatformIO dependency. Preserve its original notices and licenses if extracting it.

## Photographs

Nine JPEG photographs were extracted byte-for-byte from the original [build-photo archive](archive/build-photos-original.zip), previously named `WhatsApp Unknown 2026-11-15 at 22.13.34.zip`. They document the author's personal build. No generated build images or simulated oscilloscope traces were introduced.

All original basenames begin with `WhatsApp Image 2026-11-15 at `:

| Descriptive file under `images/` | Original basename suffix |
|---|---|
| `electronics-test-setup.jpg` | `22.13.24.jpeg` |
| `single-digit-servo.jpg` | `22.13.25.jpeg` |
| `rotary-encoder.jpg` | `22.13.25 (1).jpeg` |
| `rtc-module-wiring.jpg` | `22.13.25 (2).jpeg` |
| `rtc-battery-side.jpg` | `22.13.25 (3).jpeg` |
| `clock-mechanism-rear.jpg` | `22.13.26.jpeg` |
| `rotary-encoder-wiring.jpg` | `22.13.28.jpeg` |
| `nano-every-debug-connections.jpg` | `22.13.32.jpeg` |
| `pca9685-servo-driver.jpg` | `22.13.33.jpeg` |

The source archive is retained to preserve original filenames and provenance. Photographs are not a substitute for a verified wiring schematic.

## Original Investigation & Editorial Boundaries

The uploaded `Eingefügter Text.txt` is preserved unchanged as [I2C_TROUBLESHOOTING_ORIGINAL_DE.txt](archive/I2C_TROUBLESHOOTING_ORIGINAL_DE.txt). The English troubleshooting page consolidates its findings while narrowing claims where the available evidence does not prove a component-level cause or a general reliability rate.

All existing project programs, original working notes, and build configuration remain unchanged. This documentation update adds no repository-wide software license, new hardware test results, or claim of validated firmware correctness.
