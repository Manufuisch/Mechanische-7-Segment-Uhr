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

int aktuellePosition[4]= {0,0,0,0};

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

void setup() 
{
pinMode(OE,OUTPUT);

digitalWrite(OE,HIGH);

Serial.begin(57600);

Wire.begin();

PCA9685.begin();

if (! rtc.begin()) {
Serial.println("Couldn't find RTC");
Serial.flush();
while (1) delay(10);
}

//rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

PCA9685.setOscillatorFrequency(26134940);

PCA9685.setPWMFreq( SERVO_FREQ );
delay(100);
digitalWrite(OE,LOW);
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

Serial.println(Data[2]);
Serial.println(Data[3]);

for( int i =0 ; i < 4; i++){

if(Data[i] != aktuellePosition[i]){

PCA9685.writeMicroseconds(ServoAuswaehlen(i), ServoDaten[Data[i]][i]);
}
aktuellePosition[i]=Data[i];
}

}
