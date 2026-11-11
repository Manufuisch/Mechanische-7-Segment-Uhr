#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver PCA9685 = Adafruit_PWMServoDriver();

RTC_DS3231 rtc;

#define USMIN      700 
#define USMAX     2400
#define SERVO_FREQ  50 // Analog servos run at ~50 Hz updates

#define ServoHZehner 15
#define ServoHEiner  14
#define ServoMZehner 13
#define ServoMEiner  12

#define OE 7

int ServoDaten[10][4] =
{
//Z15   E14   Z13   E12
{1102, 1363, 1685, 1717},
{1308, 1542, 1807, 1914}, 
{1407, 1655, 2021, 2147},
{1638, 1899, 2199, 2237 },
{1783, 2012, 2293, 2400},
{2035, 2181, 801, 851 },
{2171, 2396, 904, 1030},
{2311, 801, 1148, 1180 },
{800, 1064, 1308 , 1409},
{859, 1130, 1477, 1579}
};

int NotDefinded = -1;

int aktuellePosition[4]= {NotDefinded,NotDefinded,NotDefinded,NotDefinded};

int Data[4] = {0,0,0,0};

int ServoAuswaehlen(byte ServoNumber)
{
byte ND = 4;
int GetNumber = ND;
switch(ServoNumber){
case 0:
GetNumber = ServoHZehner;
break;

case 1:
GetNumber = ServoHEiner;
break;

case 2:
GetNumber = ServoMZehner;
break;

case 3:
GetNumber = ServoMEiner;
break;
}
return GetNumber;

}

bool I2CBusRecovery()
{
    // SDA und SCL freigeben
    // Externe Pull-ups sorgen fuer HIGH
    digitalWrite(SDA, LOW);
    digitalWrite(SCL, LOW);

    pinMode(SDA, INPUT);
    pinMode(SCL, INPUT);

    delayMicroseconds(20);

    // SCL muss HIGH sein
    if (digitalRead(SCL) == LOW)
    {
        Serial.println("FEHLER: SCL blockiert!");
        return false;
    }

    // Falls SDA LOW ist: Recovery starten
    if (digitalRead(SDA) == LOW)
    {
        Serial.println("SDA blockiert - starte Recovery");

        for (uint8_t i = 0; i < 9; i++)
        {
            // SCL auf LOW ziehen
            digitalWrite(SCL, LOW);
            pinMode(SCL, OUTPUT);
            delayMicroseconds(10);

            // SCL freigeben (Pull-up zieht HIGH)
            pinMode(SCL, INPUT);

            // Maximal 2 ms auf HIGH warten
            unsigned long start = micros();

            while (digitalRead(SCL) == LOW)
            {
                if (micros() - start > 2000)
                {
                    Serial.println("SCL bleibt LOW!");
                    return false;
                }
            }

            delayMicroseconds(10);

            // Pruefen, ob SDA freigegeben wurde
            if (digitalRead(SDA) == HIGH)
            {
                Serial.println("SDA wieder HIGH!");
                break;
            }
        }
    }

    // SDA nach Recovery immer noch LOW?
    if (digitalRead(SDA) == LOW)
    {
        Serial.println("FEHLER: SDA weiterhin LOW!");
        return false;
    }

    // I2C STOP-Bedingung erzeugen
    // Zuerst SCL und SDA auf LOW
    digitalWrite(SCL, LOW);
    pinMode(SCL, OUTPUT);

    digitalWrite(SDA, LOW);
    pinMode(SDA, OUTPUT);

    delayMicroseconds(10);

    // SCL freigeben
    pinMode(SCL, INPUT);

    unsigned long start = micros();

    while (digitalRead(SCL) == LOW)
    {
        if (micros() - start > 2000)
        {
            Serial.println("STOP: SCL blockiert!");
            return false;
        }
    }

    delayMicroseconds(10);

    // SDA freigeben -> STOP
    pinMode(SDA, INPUT);
    delayMicroseconds(10);

    return (digitalRead(SDA) == HIGH &&
            digitalRead(SCL) == HIGH);
}
void setup()
{
    // Servoausgaenge deaktivieren
    digitalWrite(OE, HIGH);
    pinMode(OE, OUTPUT);

    Serial.begin(57600);
    delay(1500);

    Serial.println("========== INIT START ==========");
    Serial.flush();

    // =====================================
    // 1. I2C-Bus-Recovery
    // =====================================

    Serial.println("Starte I2C Bus Recovery...");

    if (!I2CBusRecovery())
    {
        Serial.println("FEHLER: I2C Bus blockiert!");
        Serial.flush();

        // Keine Servoausgaenge freigeben
        while (true)
        {
            delay(1000);
        }
    }

    Serial.println("I2C Bus frei!");

    // Wire wird anschliessend von den
    // Adafruit-Bibliotheken initialisiert.

    // =====================================
    // 2. PCA9685 initialisieren
    // =====================================

    bool PCAgefunden = false;

    for (int Versuch = 1; Versuch <= 5; Versuch++)
    {
        Serial.print("PCA9685 Versuch: ");
        Serial.println(Versuch);
        Serial.flush();

        if (PCA9685.begin())
        {
            PCAgefunden = true;
            Serial.println("PCA9685 erkannt!");
            break;
        }

        Serial.println("PCA9685 Init fehlgeschlagen");
        delay(500);
    }

    if (!PCAgefunden)
    {
        Serial.println("FEHLER: PCA9685 nicht erreichbar!");
        Serial.flush();

        while (true)
        {
            delay(1000);
        }
    }

    // =====================================
    // 3. RTC initialisieren
    // =====================================

    bool RTCgefunden = false;

    for (int Versuch = 1; Versuch <= 5; Versuch++)
    {
        Serial.print("RTC Versuch: ");
        Serial.println(Versuch);
        Serial.flush();

        if (rtc.begin())
        {
            RTCgefunden = true;
            Serial.println("RTC erkannt!");
            break;
        }

        Serial.println("RTC Init fehlgeschlagen");
        delay(500);
    }

    if (!RTCgefunden)
    {
        Serial.println("FEHLER: RTC nicht erreichbar!");
        Serial.flush();

        while (true)
        {
            delay(1000);
        }
    }

    // I2C-Geschwindigkeit festlegen
    Wire.setClock(100000);

    // =====================================
    // 4. PCA9685 konfigurieren
    // =====================================

    PCA9685.setOscillatorFrequency(26134940);
    PCA9685.setPWMFreq(SERVO_FREQ);

    delay(100);

    Serial.println("PWM konfiguriert!");

    // =====================================
    // 5. Startpositionen einstellen
    // =====================================

    DateTime now = rtc.now();

    if (now.hour() > 23 || now.minute() > 59)
    {
        Serial.println("FEHLER: Uhrzeit ungueltig!");

        while (true)
        {
            delay(1000);
        }
    }

    int StartDaten[4] =
    {
        now.hour() / 10,
        now.hour() % 10,
        now.minute() / 10,
        now.minute() % 10
    };

    for (int i = 0; i < 4; i++)
    {
        int Pulsbreite = ServoDaten[StartDaten[i]][i];

        if (Pulsbreite < USMIN || Pulsbreite > USMAX)
        {
            Serial.println("FEHLER: Servowert ungueltig!");

            while (true)
            {
                delay(1000);
            }
        }

        PCA9685.writeMicroseconds(
            ServoAuswaehlen(i),
            Pulsbreite
        );

        aktuellePosition[i] = StartDaten[i];
    }

    // =====================================
    // 6. Servoausgaenge freigeben
    // =====================================

    delay(100);
    digitalWrite(OE, LOW);

    Serial.println("========== INIT ERFOLGREICH ==========");
    Serial.flush();


//rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
}


void loop() 
{
DateTime now = rtc.now();
 
int Hours = now.hour();

Data[0]= Hours / 10; // int = Ganzzahldivision
Data[1] = Hours % 10; //Module liefert den rest der Ganzzahl Division

int Minutes = now.minute();

Data[2] = Minutes / 10;
Data[3] = Minutes % 10;

for( int i =0 ; i < 4; i++){

if(Data[i] != aktuellePosition[i]){

PCA9685.writeMicroseconds(ServoAuswaehlen(i), ServoDaten[Data[i]][i]);

}
aktuellePosition[i]=Data[i];
}

}
