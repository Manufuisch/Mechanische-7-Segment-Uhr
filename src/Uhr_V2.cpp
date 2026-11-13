#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <Adafruit_PWMServoDriver.h>
#include <RotaryEncoder.h>
#include <OneButton.h>

Adafruit_PWMServoDriver PCA9685 = Adafruit_PWMServoDriver();

RTC_DS3231 rtc;

constexpr int USMIN = 700;
constexpr int USMAX = 2400;
constexpr int SERVO_FREQ = 50; // Analog servos run at ~50 Hz updates

constexpr int ServoHZehner = 15;
constexpr int ServoHEiner = 14;
constexpr int ServoMZehner = 13;
constexpr int ServoMEiner = 12;

constexpr int OE_PIN = 7;

constexpr int DelayDriveTime = 2; // Delay in milliseconds between servo steps
constexpr int Mikroseconds = 5; // Step size in microseconds for servo movement

constexpr int PIN_INPUT = 2; // Pin for button input

constexpr int PIN_A = 4;
constexpr int PIN_B = 3;

constexpr int StepsEncoder = 5;

OneButton button(PIN_INPUT, true);

RotaryEncoder encoder(PIN_A, PIN_B, RotaryEncoder::LatchMode::TWO03);

bool firstRun = true;

bool Mode = 0;

bool Enable = true;

constexpr int NotDefined = -1;

int lastPosition[4] = {NotDefined, NotDefined, NotDefined, NotDefined};

int ServoDaten[10][4] =
{
// E12   Z13   E14   Z15
{1579, 1685, 1363, 1102},
{1579, 1807, 1542, 1308},
{1717, 2021, 1655, 1407},
{2237, 2199, 1899, 1638},
{2400, 2293, 2012, 1783},
{851, 801, 2181, 2035},
{1030, 904, 2396, 2171},
{1180, 1148, 801, 2311},
{2147, 1308, 1064, 800},
{1914, 1477, 1130, 859}
};

bool I2CBusRecovery();

void GetTime(int* );

bool DriveServos(int Ziel[4], int Delay, int Steps);

bool SetupTime();

void ManuellPositioning(int Data[4], int TimesButtonPressed,  int PositionEncoder, int MinSteps, int OE);

byte TimesButtonPressed = 0;

void doubleClick() {
Mode = true;
TimesButtonPressed ++;
}

void setup()
{
    // Servoausgaenge deaktivieren
    digitalWrite(OE_PIN, HIGH);
    pinMode(OE_PIN, OUTPUT);

    button.attachDoubleClick(doubleClick);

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
    digitalWrite(OE_PIN, LOW);

    Serial.println("========== INIT ERFOLGREICH ==========");
    Serial.flush();

    //RTC Modul neu konfigurieren
    //rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

}

void loop(){

button.tick();

int Data[4];

switch(Mode){

case false:

GetTime(Data);
break;

case true:

encoder.tick();

ManuellPositioning(Data, TimesButtonPressed, encoder.getPosition(), StepsEncoder, Enable);

break;
}

int Ziele[4] = {
    ServoDaten[Data[3]][0],  // Minuteneiner, Kanal 12
    ServoDaten[Data[2]][1],  // Minutenzehner, Kanal 13
    ServoDaten[Data[1]][2],  // Stundeneiner, Kanal 14
    ServoDaten[Data[0]][3]   // Stundenzehner, Kanal 15
};

Enable = DriveServos(Ziele, DelayDriveTime, Mikroseconds);

}

int lastPositionEncoder =NotDefined;

int MathsEncoder = 0;

static int letzterEinstellSchritt = 0;

int WatchCounter[4] = {0,0,0,0};

void ManuellPositioning(int Data[4], int CounterButtonPressed,  int PositionEncoder, int MinSteps, int OE){

DateTime now = rtc.now();

// Abschliessen, bevor aus dem Einstellschritt ein Arrayindex entsteht.
if(CounterButtonPressed == 5){
    int Stunden = WatchCounter[0] * 10 + WatchCounter[1];
    int Minuten = WatchCounter[2] * 10 + WatchCounter[3];

    rtc.adjust(DateTime(
        now.year(), now.month(), now.day(),
        Stunden, Minuten, 0
    ));

    for(int i = 0; i < 4; i++){
        // Fuer den Servobefehl dieses loop()-Durchlaufs erhalten.
        Data[i] = WatchCounter[i];
        WatchCounter[i] = 0;
    }

    TimesButtonPressed = 0;
    Mode = false;
    return;
}

int currentServo = CounterButtonPressed -1;

int newPositionEncoder =  NotDefined;

if(OE) newPositionEncoder =PositionEncoder;

if(lastPositionEncoder == NotDefined || newPositionEncoder == NotDefined)lastPositionEncoder = newPositionEncoder;

if (CounterButtonPressed != letzterEinstellSchritt) {
    lastPositionEncoder = PositionEncoder;
    letzterEinstellSchritt = CounterButtonPressed;
}

if(OE && newPositionEncoder != lastPositionEncoder){

MathsEncoder = newPositionEncoder - lastPositionEncoder;

if(MathsEncoder >= MinSteps)
{

switch (currentServo) {
    case 0: // Stundenzehner: 0–2
        if (WatchCounter[0] < 2) {
            WatchCounter[0]++;
        }
        if (WatchCounter[0] == 2 && WatchCounter[1] > 3) {
            WatchCounter[1] = 3;
        }
        break;

    case 1: // Stundeneiner
        if (WatchCounter[1] < (WatchCounter[0] == 2 ? 3 : 9)) {
            WatchCounter[1]++;
        }
        break;

    case 2: // Minutenzehner: 0–5
        if (WatchCounter[2] < 5) {
            WatchCounter[2]++;
        }
        break;

    case 3: // Minuteneiner: 0–9
        if (WatchCounter[3] < 9) {
            WatchCounter[3]++;
        }
        break;
}

lastPositionEncoder = newPositionEncoder;

}else if(MathsEncoder <= -MinSteps){WatchCounter[currentServo]--;lastPositionEncoder = newPositionEncoder;}

if(WatchCounter[currentServo] == 10 || WatchCounter[currentServo] < 0) WatchCounter[currentServo] = 0;

Serial.print("Stelle: ");
Serial.print(currentServo);
Serial.print(" | Ziffer: ");
Serial.print(WatchCounter[currentServo]);
Serial.print(" | Encoder: ");
Serial.println(PositionEncoder);


switch(CounterButtonPressed){

case 1:
Data[0] = WatchCounter[currentServo];
break;

case 2:

Data[1] = WatchCounter[currentServo];
break;

case 3:

Data[2] = WatchCounter[currentServo];
break;

case 4:

Data[3] = WatchCounter[currentServo];
break;

}

}

for (int i = 0; i < 4; i++) {
    Data[i] = WatchCounter[i];
}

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

void GetTime(int* Data){

DateTime now = rtc.now();

int Hours = now.hour();

Data[0]= Hours / 10; // int = Ganzzahldivision
Data[1] = Hours % 10; //Modulo liefert den rest der Ganzzahl Division

int Minutes = now.minute();

Data[2] = Minutes / 10;
Data[3] = Minutes % 10;

}

unsigned long lastMillis = 0;

int ServosDriven[4] = {1,1,1,1};

int counter[4] = {0,0,0,0};

bool Higher[4] ={true,true,true,true};

byte ServoslefttoDrive = 4;

bool ServosBusy = false;

int newPosition[4] = {NotDefined, NotDefined, NotDefined, NotDefined};

bool DriveServos(int Ziel[4], int Delay, int Steps){

if(!ServosBusy){

//Wertet aus ob erster Run, Wertet aus ob neue PositionAngefahren werden muss, counter Berechnen
for(int ServoCounter = 3; ServoCounter >= 0; ServoCounter--){

counter[ServoCounter] = 0;

newPosition[ServoCounter] = Ziel[ServoCounter];

if(lastPosition[ServoCounter] == NotDefined){firstRun = true;}else{firstRun = false;}

if(newPosition[ServoCounter] == lastPosition[ServoCounter]){ServosDriven[ServoCounter] = 0;}
else{
    ServosDriven[ServoCounter] = 1; 
    if(ServoslefttoDrive < 4)ServoslefttoDrive++;
    }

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
}

if(ServoslefttoDrive > 0){

ServosBusy = true;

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
ServosBusy = (ServoslefttoDrive > 0);
return !ServosBusy;
}
