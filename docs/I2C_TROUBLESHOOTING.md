# I²C Oscilloscope Troubleshooting

[Back to the project](../README.md)

## Scope & Evidence

This investigation concerns intermittent startup blocking with a Nano Every, a PCA9685 (`0x40`), and a DS3231 RTC module (`0x68`) sharing SDA and SCL. The RTC board originally also carried an AT24C32 EEPROM, typically `0x57` on the supplied module configuration.

This page is an edited English account of the author's [complete German investigation](archive/I2C_TROUBLESHOOTING_ORIGINAL_DE.txt), cross-checked against the committed recovery code. Voltages and test outcomes below are **reported measurements**. No raw oscilloscope captures, instrument settings, timestamped logs, or statistical test counts were supplied. The photographs show hardware, not scope traces.

**Result:** the RTC-board connection was isolated as a condition associated with the failure, and clock-pulse recovery often freed SDA. The precise component-level cause remains unproven. Rapid repeated MCU resets can still cause a startup hang.

## 1. Locate the Blocking Call

Serial messages before and after `PCA9685.begin()` showed that execution sometimes entered the call without returning. That identified where the failure became visible; it did not prove the PCA9685 itself was defective.

Wiring, module pinouts, supplies, and common ground were checked repeatedly and the wiring was rebuilt. No wiring error was identified in those checks. This is useful negative evidence, rather than proof that every intermittent contact or supply effect was excluded.

## 2. Observe the Bus Electrically

| Condition | Reported observation | Interpretation |
|---|---|---|
| Initialization blocked | SDA approximately 0 V; SCL approximately 5 V | Data line held LOW; bus not idle |
| MCU held in reset during a failing case | SDA remained LOW | Blockage was not dependent only on the running application |
| Successful clock-pulse recovery | SDA returned HIGH | A permanent hard short became less likely |

An idle I²C bus normally has both lines HIGH through pull-ups. A continuously LOW SDA prevents a normal new START sequence. The reset observation suggests an external device or board-level effect, but does not alone identify the transistor holding the line.

## 3. Isolate the RTC-Board Connection

| Experiment | Reported result |
|---|---|
| PCA9685 connected without RTC | Initialization worked |
| RTC added to the same bus | The LOW-SDA failure could recur |
| RTC SDA disconnected during isolation | Blockage disappeared; PCA9685 communication resumed |
| Second RTC module substituted | A comparable failure occurred |
| AT24C32 physically desoldered from RTC board | Failure still occurred |

Removing the EEPROM was a diagnostic experiment, not a required clock modification or a successful fix. Its removal shows that the EEPROM was not necessary for the remaining failure; it does not prove that it could never contribute in other conditions. The second board weakens the explanation of a unique defect on one specimen, without establishing whether shared module design, power behavior, or communication timing is responsible.

## 4. Evaluate Pull-ups & the Working Hypothesis

Approximately 4.7 kΩ pull-ups were reported on a breakout. Additional module pull-ups could reduce the effective resistance. No resistor anomaly was identified, but rise-time, capacitance, and sink-current evidence was not recorded sufficiently to certify the electrical design.

The working hypothesis is that an MCU reset interrupts an I²C transfer while a powered target is driving SDA LOW. The restarted controller expects an idle bus while the target may still be waiting for clocks. Persistent LOW SDA during MCU reset and release after additional clocks are consistent with this explanation. They do not prove whether the DS3231 itself, its breakout circuitry, or a particular power/reset sequence caused the original state.

The [DS3231 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ds3231.pdf), under “I²C Interface,” explicitly discusses loss of synchronization after a microcontroller reset during a transfer and clocking SCL until SDA becomes HIGH, followed by a START condition. The project instead emits a STOP before ordinary initialization. This supports the mechanism as plausible; it is not a diagnosis of this individual board. Its RST pin is not a general-purpose reset input that can simply be assumed to reset the complete RTC state.

## 5. Implement Startup Bus Recovery

Both clock versions contain `I2CBusRecovery()`. In V2 it runs before normal library initialization:

1. Release SDA and SCL as inputs, relying on external pull-ups.
2. Return failure if SCL is initially LOW.
3. If SDA is LOW, drive SCL LOW and release it up to nine times, stopping early when SDA becomes HIGH.
4. Wait up to approximately 2 ms for released SCL to rise during each pulse; fail if it stays LOW.
5. Fail if SDA is still LOW after the pulses.
6. Generate STOP by first pulling both lines LOW, releasing SCL and waiting for HIGH, then releasing SDA.
7. Return success only if both lines are HIGH.

The GPIO implementation actively drives only LOW. It does not drive HIGH against a target. This is consistent with I²C's wired bus behavior. The [NXP I²C specification, §3.1.16 “Bus clear”](https://www.nxp.com/docs/en/user-guide/UM10204.pdf) describes nine clocks for LOW SDA and escalation to reset or power cycling if clearing fails. The project implements a startup attempt, not every recovery strategy in the specification.

The report records this historical serial output:

```text
SDA blockiert - starte Recovery
SDA wieder HIGH!
I2C Bus frei!
```

The current V2 source mixes translated and original messages, so its wording differs. The key observation is that a detected LOW SDA returned HIGH after recovery and normal initialization could follow. The report does not include a waveform proving the exact pulse count or transaction state.

## 6. Remaining Failure & Engineering Decision

Normal manual power cycling reportedly started successfully with recovery in the author's tests. Very fast consecutive MCU resets could still produce another LOW-SDA condition or a blocked initialization after an initially successful recovery. The number of trials and reset timing were not recorded.

For this hobby build, the remaining behavior was accepted temporarily because repeated access to MCU reset is not part of intended operation. This is a scope decision, not evidence that the fault is harmless or technically unfixable. An unintended reset, including one caused by a supply disturbance, remains relevant.

The firmware only runs recovery at startup. Five initialization attempts cannot bound a `begin()` call that never returns, and a free bus immediately after recovery does not guarantee that the next transaction will succeed. There is no implemented continuous recovery or application-level communication timeout.

## Next Measurements

- Capture SDA, SCL, MCU reset, and RTC VCC around a failing reset sequence, including pre-trigger activity.
- Record probe reference, thresholds, sample rate, bus speed, power arrangement, and repeatable reset timing.
- Compare RTC boards and supply sequencing; account for battery backup before assuming a VCC power cycle resets the target.
- Validate suitable Wire timeouts for the actual megaAVR core, then consider coordinated retry/recovery after communication errors. Do not switch to GPIO recovery during an active hardware transaction.
- Measure servo-rail and logic-rail transients during movement to test, rather than assume, a supply-related explanation.

The separate PWM frequency measurements and oscillator estimate are documented in [Servo Calibration](SERVO_CALIBRATION.md). They are not an explanation for a stuck SDA line.
