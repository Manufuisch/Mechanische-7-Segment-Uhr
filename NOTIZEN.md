PCA9685: a 12-bit PWM controller

i.e. 4096 possible combinations 

PWM signal = 50 Hz

T = 1 / f 
T = 1 / 50 HZ
T = 0.02 s 

Tstep = 0.02 s / 4096

At 50 Hz, one counter increment corresponds to 4.88 µs

Servo datasheet:
https://servodatabase.com/servo/corona/ds-939mg

Minimum pulse width (1100 µs):

1100 µs/ 4.88 µs =

SERVOMIN = 225

Maximum pulse width (1900 µs):

1900 µs/ 4.88 µs =

SERVOMAX = 389

Neutral pulse width (1500 µs):

1500 µs/ 4.88 µs = 

SERVOMID = 307

--------------------------------------

fpwm_uncalibrated = 52.30 Hz
prescale = 121

The internal oscillator generates a frequency of 25 MHz.
A prescale value of 121 divides this frequency by 122.
This produces a counter frequency of approximately 204,918 Hz.
The PWM counter counts from 0 to 4095, then starts again at 0.
This complete cycle repeats approximately 50 times per second.

f_oscillator = f_pwm * 4096 * (prescale + 1)

f_oscillator = 52.30 Hz * 4096 * (121 + 1)

REAL_f_oscillator = 26134937.6 Hz

---------------------------------------

REAL_MIDPULSWIDTH = 1439 ms  - 1519 ms

REAL_MAXPULSWIDTH = 1840 ms - 1919 ms

REAL_MINPULSWIDTH = 1040 ms - 1121 ms

---------------------------------------

Data:

Port 15:  Port 14:  Port 13:  Port 12:

0: 1102   0: 1363   0: 1685   0: 1717
1: 1308   1: 1542   1: 1807   1: 1914
2: 1407   2: 1655   2: 2021   2: 2147
3: 1638   3: 1899   3: 2199   3: 2237
4: 1783   4: 2012   4: 2293   4: 2400
5: 2035   5: 2181   5:  801   5:  851
6: 2171   6: 2396   6:  904   6: 1030
7: 2311   7:  801   7: 1148   7: 1180
8:  800   8: 1064   8: 1308   8: 1409
9:  859   9: 1130   9: 1477   9: 1579

---------------------------------------

New program to-do list:
/

---------------------------------------

void DriveServos:

On the first movement, go directly to newPosition without a gradual transition
Read the new positions
Check whether a new position needs to be reached
If not, mark the servo as inactive in the array and skip it
If so, enter the while loop -> advance all four servos by 10 µs per iteration with a 10 ms delay -> target positions reached -> exit the while loop
Store the commanded position in lastPositions

---------------------------------------

Settings menu:

Button double-clicked -> all servos move to their zero positions -> once all servos are at zero
-> wait for encoder rotation, starting with the hours (further adjustment is allowed only after the target position has been reached) -> remain in hour adjustment mode until the button is double-clicked -> minute adjustment mode until the button is double-clicked ... On the final double-click, exit adjustment mode and save the new time to the RTC. Store in EEPROM whether the clock has been configured before; if it has not, start directly in adjustment mode. Once adjustment mode ends, normal operation resumes.
