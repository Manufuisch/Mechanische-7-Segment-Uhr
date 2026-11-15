# Hardware & Build

[Back to the project](../README.md)

## Components

| Component | Role | Project evidence |
|---|---|---|
| Arduino Nano Every | Clock controller | `board = nano_every`; ATmega4809 board |
| PCA9685 breakout | Four servo control signals | Default address `0x40`, channels 12–15 |
| DS3231 RTC module | Battery-backed date/time | `RTC_DS3231`, address `0x68` |
| Four servos | One digit mechanism each | Four calibration columns; notes reference Corona DS-939MG |
| Rotary encoder with push-button | V2 time-setting interface | D4/D3 quadrature inputs, D2 button |
| Optional potentiometer | Manual servo calibration | Wiper to A1 in `testprogramm.cpp` |
| Printed display mechanisms | Mechanical digit selection | Original projects credited in the main README |

The RTC module originally included an AT24C32 EEPROM, commonly configured at `0x57` on this module type. It was removed during fault isolation. The clock firmware does not use that EEPROM. Exact servo identity is supported by the notes' model link rather than a legible photograph of all four labels.

## Connections Used by the Firmware

| Nano Every | Connection |
|---|---|
| A4 / SDA | PCA9685 SDA and RTC SDA in parallel |
| A5 / SCL | PCA9685 SCL and RTC SCL in parallel |
| D7 | PCA9685 OE; HIGH disables outputs, LOW enables them |
| D4 | Encoder A |
| D3 | Encoder B |
| D2 | Active-LOW encoder push-button, switching to GND |
| A1 | Optional calibration potentiometer wiper |
| GND | Common logic, RTC, driver, servo supply, and control ground |

Use the board labels and [Arduino pin documentation](REFERENCES.md#primary-technical-sources), rather than copying physical pin positions from a photograph. Encoder inputs use the RotaryEncoder library configuration; confirm your encoder's common connection and any breakout pull-ups. The button is constructed as `OneButton(PIN_INPUT, true)`.

| PCA9685 channel | Display position | V2 table column |
|---|---|---|
| 15 | Hour tens | 3 |
| 14 | Hour units | 2 |
| 13 | Minute tens | 1 |
| 12 | Minute units | 0 |

## Power & Signal Design

The Nano Every is a 5 V logic board. Connect the PCA9685 **VCC** logic supply separately from its servo **V+** rail as required by the actual breakout. Select the servo rail voltage and supply capacity from the installed servos' specifications and simultaneous movement/stall load. The repository does not establish a verified supply rating or measured peak current, so this page is not a complete power schematic. Do not power four servos from a GPIO or assume the Nano's USB/regulator path can supply them.

SDA and SCL require pull-ups to a compatible logic supply. The investigation reports approximately 4.7 kΩ resistors on a breakout; resistors on multiple boards act in parallel. Two 4.7 kΩ pull-ups give 2.35 kΩ. Suitability depends on bus capacitance, rise time, and sink current, rather than resistor value alone. The clock selects 100 kHz after module initialization.

The PCA9685 was retained as a dedicated PWM source. Direct MCU servo control is a possible alternative, but ordinary `analogWrite()` PWM outputs are not a substitute for servo pulse generation; timer and library compatibility would need verification. No direct-drive variant is implemented here.

## Build Photographs

These photographs document the author's build and test setup, rather than a complete wiring diagram.

| Mechanism | Driver |
|---|---|
| ![Servo installed behind one printed digit](images/single-digit-servo.jpg) | ![PCA9685 breakout with connected servo leads](images/pca9685-servo-driver.jpg) |

| Controller | Bench setup |
|---|---|
| ![Nano Every with temporary debug connections](images/nano-every-debug-connections.jpg) | ![Electronics connected for bench testing](images/electronics-test-setup.jpg) |

| Encoder | Encoder wiring |
|---|---|
| ![Rotary encoder module](images/rotary-encoder.jpg) | ![Encoder and attached leads](images/rotary-encoder-wiring.jpg) |

| RTC module | Battery side |
|---|---|
| ![RTC module with attached wiring](images/rtc-module-wiring.jpg) | ![Battery side of RTC breakout](images/rtc-battery-side.jpg) |

The remaining rear assembly photograph is shown in the [main README](../README.md). Image names and original-file provenance are documented in [References](REFERENCES.md#photographs).
