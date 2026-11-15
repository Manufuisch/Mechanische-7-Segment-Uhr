# Mechanical 7-Segment Clock

Independent C++ firmware and build documentation for a four-digit, servo-driven mechanical clock using an Arduino Nano Every, a PCA9685 PWM controller, and a DS3231 real-time clock.

![Rear view of the assembled mechanical digit mechanisms](docs/images/clock-mechanism-rear.jpg)

## Project Overview

This personal build combines 3D-printed mechanical seven-segment display units with four servos, one per digit. The RTC supplies the time; individually calibrated servo positions select the visible digits. The display shows hours and minutes in 24-hour format.

The mechanical design comes from the original Thingiverse projects linked under [Credits](#credits--licensing). My contribution is the electronics integration, independently written clock firmware, calibration workflow, and practical troubleshooting documented here.

## Motivation

I built this clock using components I already had and printed the mechanical parts on a Bambu printer. Rather than keep the supplied software, I wrote my own implementation in C++ while learning VS Code and PlatformIO. The project developed from a potentiometer-based servo test into a clock with coordinated movement and an encoder-operated time-setting menu.

An intermittent startup problem also became an opportunity to investigate I²C electrically with an oscilloscope, rather than rely only on serial debugging.

## Features & Current Status

- Four calibrated digit mechanisms on PCA9685 channels 12–15.
- DS3231-backed timekeeping and a rotary encoder with a push-button for setting hours and minutes.
- Incremental servo commands scheduled with `millis()` in V2: nominally 5 µs every 2 ms.
- Startup bus recovery and output-enable control during initialization.
- Separate PlatformIO environments for V2, V1, and manual servo calibration.

**Known limitation:** rapid, repeated MCU resets can still leave the I²C bus blocked. Startup recovery improved normal power-on behavior in the author's tests; this is not a complete fix or a quantified reliability guarantee. See the [measurement-based investigation](docs/I2C_TROUBLESHOOTING.md).

## Getting Started

1. Review the [hardware connections and power requirements](docs/HARDWARE.md).
2. Install VS Code with PlatformIO, then open the repository folder containing `platformio.ini`.
3. Replace the author-specific upload and monitor ports for your machine, or override them as described in [Development](docs/DEVELOPMENT.md).
4. [Calibrate each servo](docs/SERVO_CALIBRATION.md) for your own mechanism. The supplied positions and oscillator estimate belong to this build.
5. Build and upload the default `nano_every_uhr` environment, which selects `src/Uhr_V2.cpp`. Open the serial monitor at **57600 baud**.
6. Set a valid RTC date/time initially, then use the encoder menu to adjust the displayed time. Follow the [operating instructions](docs/DEVELOPMENT.md#setting-the-time).

Compilation and hardware operation were not rerun during this documentation update. Existing program files and build configuration have been preserved unchanged.

## Technical Documentation

| Document | Contents |
|---|---|
| [Hardware](docs/HARDWARE.md) | Components, wiring, servo channels, power, and build photographs |
| [Development & Operation](docs/DEVELOPMENT.md) | Build environments, firmware flow, encoder menu, and implementation limits |
| [Servo Calibration](docs/SERVO_CALIBRATION.md) | Oscillator measurement, pulse widths, and V2 calibration table |
| [I²C Oscilloscope Troubleshooting](docs/I2C_TROUBLESHOOTING.md) | Isolation tests, EEPROM removal, recovery, evidence, and remaining uncertainty |
| [Sources & Repository Archive](docs/REFERENCES.md) | Datasheets, upstream software, preserved archives, and image provenance |
| [Original Development Notes](NOTIZEN.md) | Working calculations and early design plans, preserved verbatim |

## Repository Layout

```text
src/                    Original clock and calibration programs
platformio.ini          Existing PlatformIO environments and dependencies
NOTIZEN.md              Original working notes
docs/                   English technical documentation
  images/               Individually accessible build photographs
  reference/            Existing datasheets and supplier archives
  archive/              Original photo ZIP and German I²C investigation
```

The standard `include/`, `lib/`, and `test/` README files are PlatformIO scaffolding; they do not contain project-specific libraries or automated tests.

## AI-Assisted Development & Transparency

I developed the clock firmware, electronics integration, calibration process, and practical tests myself. AI was used primarily to support debugging and understanding errors during development.

AI also assisted with organizing this documentation, translating it into technical English, and checking explanations against the code, my notes, my troubleshooting report, and component documentation. This documentation update did not alter the original program files. Reported hardware measurements originate from my investigation; they were not independently repeated for this update.

## Credits & Licensing

The mechanical build is based on the original projects supplied as references:

- [Thingiverse project 5066794](https://www.thingiverse.com/thing:5066794).
- [Digital clock with mechanical 7-segment display units — shiura, project 5437453](https://www.thingiverse.com/thing:5437453).

Please obtain printable files and assembly instructions from those original pages and respect their licensing terms. Automated access did not allow complete verification of both listings' metadata and licenses; no unverified license or creator attribution has been added for project 5066794.

The firmware uses Arduino/Wire, Adafruit PWM Servo Driver Library, Adafruit RTClib, mathertel RotaryEncoder, and mathertel OneButton. Their authors and upstream links are listed in [References](docs/REFERENCES.md).

No repository-wide license file is currently supplied. Public availability alone does not grant a general reuse license. Original mechanical designs, third-party libraries, supplier documents, and photographs retain their respective rights; this documentation update does not relicense them.
