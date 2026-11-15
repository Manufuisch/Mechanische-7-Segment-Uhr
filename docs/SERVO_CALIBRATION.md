# Servo & PWM Calibration

[Back to the project](../README.md)

Two separate calibrations matter: the PCA9685 timing estimate and the pulse width that selects each digit mechanically. Neither is an RTC accuracy adjustment.

## 1. Measure the PWM Timebase

The PCA9685 uses an internal oscillator, nominally 25 MHz, and a prescaler feeding a 4096-count PWM cycle. Its internal oscillator is not an external quartz crystal. The output relation is:

```text
f_PWM = f_osc / (4096 × (PRE_SCALE + 1))
f_osc = f_PWM × 4096 × (PRE_SCALE + 1)
```

The [working notes](../NOTIZEN.md) record an uncalibrated output of **52.30 Hz** with prescale **121**:

```text
52.30 × 4096 × 122 = 26,134,937.6 Hz
```

The firmware uses the rounded estimate:

```cpp
PCA9685.setOscillatorFrequency(26134940);
PCA9685.setPWMFreq(50);
```

`setOscillatorFrequency()` changes the library's timing model; it does not physically tune the oscillator. Call it after `begin()` and before `setPWMFreq()`. The prescale is an integer, so output frequency is quantized. Confirm the actual prescale and library version when deriving an oscillator estimate; a value inferred with the wrong prescale is misleading.

Measure a PWM output relative to GND with the oscilloscope. Measure between consecutive rising edges, then calculate `f = 1 / T`. A 50 Hz signal has a 20 ms period. The author's separate troubleshooting report records approximately **49.6–49.8 Hz** during calibration; it does not provide a final trace tied to a specific prescale and software version. Treat this as a reported observation, not a verified final accuracy specification. For illustration only, 20.12 ms would correspond to about 49.70 Hz.

The register model is described in the [PCA9685 datasheet](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf); the software behavior is visible in the [Adafruit implementation](https://github.com/adafruit/Adafruit-PWM-Servo-Driver-Library/blob/master/Adafruit_PWMServoDriver.cpp).

## 2. Understand Pulse Widths

At exactly 50 Hz:

```text
PWM period = 20,000 µs
One counter step = 20,000 / 4096 ≈ 4.883 µs
```

The notes' approximate tick examples are 1100 µs → 225 counts, 1500 µs → 307 counts, and 1900 µs → 389 counts. The clock uses **`writeMicroseconds()`**, so table entries are microseconds, not raw counts or degrees. The calibration program's `SERVOMIN` and `SERVOMAX` tick constants are not its active mapping limits.

The `REAL_*PULSWIDTH` entries in the original notes are labeled “ms”; the numerical scale and surrounding calculations indicate **µs** was intended. Those entries also do not establish safe travel limits. The notes remain unchanged as historical material.

## 3. Calibrate Each Mechanical Digit

The [calibration program](../src/testprogramm.cpp) maps A1 readings from 0–1023 to **700–2400 µs**. This is the program's range, not a manufacturer-verified safe range for every servo or linkage. Begin near the center with the mechanism unloaded or disengaged and establish safe limits before approaching the ends. Stop if the servo stalls or the linkage binds.

1. Connect the potentiometer ends to logic supply and GND, and its wiper to A1. Select a known-safe starting position before enabling servo power.
2. Disconnect the RTC for this calibration workflow, as recommended in the original program comments after the bus problems. Change wiring with power removed. The calibration program has no startup bus-recovery routine.
3. Select `Chanel` in `testprogramm.cpp` for the required output: 12, 13, 14, or 15. Its default is 12.
4. Build/upload `nano_every_test` and monitor at 57600 baud. The program enables OE on D7 and prints a new pulse width when the ADC changes by more than five counts. Move the potentiometer enough to trigger an update; it does not continuously print a value at rest.
5. For each digit 0–9, adjust the mechanism until the intended segments align, then record the printed width. Approach consistently and check repeatability.
6. Repeat for all four channels. Put your measurements in V2's `ServoData[10][4]`, ordered **12, 13, 14, 15** across the columns. Rebuild/upload V2 and check transitions, not only stationary digits.

The procedure describes changes a builder makes locally; the documentation update preserved the committed programs.

## Current V2 Table

These values are transcribed from `Uhr_V2.cpp`, not reconstructed from the older notes. Rows are displayed digits; all values are in µs.

| Digit | Ch. 12: minute units | Ch. 13: minute tens | Ch. 14: hour units | Ch. 15: hour tens |
|---|---:|---:|---:|---:|
| 0 | 1579 | 1685 | 1363 | 1102 |
| 1 | 1579 | 1807 | 1542 | 1308 |
| 2 | 1717 | 2021 | 1655 | 1407 |
| 3 | 2237 | 2199 | 1899 | 1638 |
| 4 | 2400 | 2293 | 2012 | 1783 |
| 5 | 851 | 801 | 2181 | 2035 |
| 6 | 1030 | 904 | 2396 | 2171 |
| 7 | 1180 | 1148 | 801 | 2311 |
| 8 | 2147 | 1308 | 1064 | 800 |
| 9 | 1914 | 1477 | 1130 | 859 |

**Verify channel 12 before reuse:** digits 0 and 1 currently share 1579 µs. A position-controlled mechanism cannot distinguish those digits using that identical command alone. The older notes contain different values for several channel-12 digits. The documentation does not silently correct the table or assume which values are right.

V1 orders its columns in the opposite direction, **15, 14, 13, 12**. Copying its table straight into V2 would assign values to the wrong servos.
