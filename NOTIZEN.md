PCA9685 ein 12-Bit-PWM-Controller

d.h 4096 mögliche kombinationen 

PWM Signal = 50 Hz

T = 1 / f 
T = 1 / 50 HZ
T = 0,02 s 

Tschritt = 0,02 s / 4096

Ein Zählschritt entspricht bei 50 Hz, 4,88 µs

Datasheet Servos:
https://servodatabase.com/servo/corona/ds-939mg

Minimale Pulsbreite (1100 µs):

1100 µs/ 4,88 µs =

SERVOMIN = 225

Maximale Pulsbreite (1900 µs):

1900 µs/ 4,88 µs =

SERVOMAX = 389

Neutrale Puslbreite (1500 µs):

1500 µs/ 4,88 µs = 

SERVOMID = 307

--------------------------------------

fpwm_unkalibriert = 52,30 Hz
prescale = 121

Der interne Oszillator erzeugt 25 MHz.
Der Prescale-Wert von 121 teilt diese Frequenz durch 122.
Dadurch entsteht eine Zählerfrequenz von ungefähr 204.918 Hz.
Der PWM-Zähler zählt von 0 bis 4095 und beginnt anschließend wieder bei 0.
Dieser vollständige Durchlauf wiederholt sich ungefähr 50-mal pro Sekunde.

f_oszillator = f_pwm * 4096 * (prescale + 1)

f_oszillator = 52,30 Hz * 4096 * (121 + 1)

REAL_f_oszillator = 26134937,6 Hz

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
5: 2035   5: 2181   5: 801    5: 851
6: 2171   6: 2396   6: 904    6: 1030
7: 2311   7: 801    7: 1148   7: 1180
8: 800    8: 1064   8: 1308   8: 1409
9: 859    9: 1130   9: 1477   9: 1579

Neues Programm:

Code schöner gestallten

void DriveServos:

Wenn erste fahrt, direkt in newPosition ohne transition
new Positions auslesen
überprüfen ob neue Position angefahren werden muss
wenn nein Servo in array deaktivieren überspringen
wenn ja while schleife -> 4 Servos pro loop um 10us anfahren mit 10ms delay -> Endposition erreicht -> while schleife beendet
Angefahrene Position in lastPositions speichern

Menü einstellung:

Button wurde doppelt gedrückt -> Servos fahren alle auf null -> wenn alle Servos auf 0 gesetzt
-> Warte auf Encoder dreht Startet bei Stunden (erst wenn position angefahren kann weiter eingestellt werden)-> bleibt im Stunden Modus bis knopf doppelt gedrückt -> Minuten modus bis knopf doppelt gedrückt ... wenn knopf letztes mal doppelt gedrückt Modus beendet, neue zeit wird in rtc gespeichert und im EEPROM wird gespeichert ob die uhr schonmal eingestellt wurde wenn nicht startet sie sofort im einstellungsmodus. Modus beendet normaler betrieb geht weiter