#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver PCA9685 = Adafruit_PWMServoDriver();

RTC_DS3231 rtc;

constexpr int USMIN = 700;
constexpr int USMAX = 2400;
constexpr int SERVO_FREQ = 50; // Analog servos run at ~50 Hz updates

constexpr int ServoHZehner = 15;
constexpr int ServoHEiner = 14;
constexpr int ServoMZehner = 13;
constexpr int ServoMEiner = 12;

constexpr int OE = 7;

constexpr int DelayDriveTime = 2; // Delay in milliseconds between servo steps
constexpr int Mikroseconds = 5; // Step size in microseconds for servo movement

bool firstRun = true;

constexpr int NotDefined = -1;

int lastPosition[4] = {NotDefined, NotDefined, NotDefined, NotDefined};

int ServoDaten[10][4] =
{
// E12   Z13   E14   Z15
{1717, 1685, 1363, 1102},
{1914, 1807, 1542, 1308},
{2147, 2021, 1655, 1407},
{2237, 2199, 1899, 1638},
{2400, 2293, 2012, 1783},
{851, 801, 2181, 2035},
{1030, 904, 2396, 2171},
{1180, 1148, 801, 2311},
{1409, 1308, 1064, 800},
{1579, 1477, 1130, 859}
};

bool I2CBusRecovery();

void GetTime(int Data[4]);

bool DriveServos(int newPosition[4], int Delay, int Steps);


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

    // Wire wird anschliessend von den (Wire.begin)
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
    // 6. Servoausgaenge freigeben
    // =====================================

    delay(100);
    digitalWrite(OE, LOW);

    Serial.println("========== INIT ERFOLGREICH ==========");
    Serial.flush();

    // RTC Modul neu konfigurieren
    //rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

}

void loop(){

int Data[4];

GetTime(Data);

int Ziele[4] = {
    ServoDaten[Data[3]][0],  // Minuteneiner, Kanal 12
    ServoDaten[Data[2]][1],  // Minutenzehner, Kanal 13
    ServoDaten[Data[1]][2],  // Stundeneiner, Kanal 14
    ServoDaten[Data[0]][3]   // Stundenzehner, Kanal 15
};

DriveServos(Ziele, DelayDriveTime, Mikroseconds);


}


bool I2CBusRecovery()
{   // SDA und SCL werden automatisch durch Arduino framework erkannt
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

void GetTime(int Data[4]){

DateTime now = rtc.now();

int Hours = now.minute();

Data[0]= Hours / 10; // int = Ganzzahldivision
Data[1] = Hours % 10; //Modulo liefert den rest der Ganzzahl Division

int Minutes = now.second();

Data[2] = Minutes / 10;
Data[3] = Minutes % 10;

}

unsigned long lastMillis = 0;

bool DriveServos(int newPosition[4], int Delay, int Steps){

bool firstRun = false;

int ServosDriven[4] = {1,1,1,1};

int counter[4] = {0,0,0,0};

bool Higher[4] ={true,true,true,true};

byte ServoslefttoDrive = 4;

//Wertet aus ob erster Run, Wertet aus ob neue PositionAngefahren werden muss, counter Berechnen
for(int ServoCounter = 3; ServoCounter >= 0; ServoCounter--){

if(lastPosition[ServoCounter] == NotDefined){firstRun = true;}else{firstRun = false;}

if(newPosition[ServoCounter] == lastPosition[ServoCounter]){ServosDriven[ServoCounter] = 0; ServoslefttoDrive--;}

int Maths = 0;

if(newPosition[ServoCounter] > lastPosition[ServoCounter]){

Higher[ServoCounter] = true;

Maths = newPosition[ServoCounter] - lastPosition[ServoCounter];

}
else
{
Higher[ServoCounter] =false;

Maths = lastPosition[ServoCounter] - newPosition[ServoCounter];
}

counter[ServoCounter] = Maths / Steps;

}

while(ServoslefttoDrive > 0){

unsigned long currentTime = millis();

if(currentTime - lastMillis >= Delay){

for(int ServoCounter =0; ServoCounter < 4; ServoCounter++){
if(ServosDriven[ServoCounter] ==1)
{
    if(firstRun == false && counter[ServoCounter] != 0){
     
     if(Higher[ServoCounter] == true)lastPosition[ServoCounter]+= Steps; else lastPosition[ServoCounter]-= Steps;

     counter[ServoCounter] --;

    }
    else
    {
        lastPosition[ServoCounter] = newPosition[ServoCounter];
    }
}
}

for(int ServoCounter =0; ServoCounter < 4; ServoCounter++){

if(ServosDriven[ServoCounter] == 1){

if(newPosition[ServoCounter] == lastPosition[ServoCounter]){ServosDriven[ServoCounter] = 0; ServoslefttoDrive--;}

PCA9685.writeMicroseconds(ServoCounter +12, lastPosition[ServoCounter]);
}
}
lastMillis = currentTime;
}
}
if(ServoslefttoDrive == 0){return true;}else{return false;}
}