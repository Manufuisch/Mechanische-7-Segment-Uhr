#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver PCA9685 = Adafruit_PWMServoDriver();

#define SERVOMIN   225 
#define SERVOMAX   389
#define USMIN     1100 
#define USMAX     1900 
#define SERVO_FREQ  50 // Analog servos run at ~50 Hz updates

#define Poti A1

int Counter =0;

int LastAnalogInput = 0;

void setup() 
{
Serial.begin(57600);

Wire.begin();

PCA9685.begin();

// Angenommene Oszillatorfrequenz
PCA9685.setOscillatorFrequency(26134940);
pinMode(7,OUTPUT);
digitalWrite(7,LOW);
// Gewuenschte PWM-Frequenz
PCA9685.setPWMFreq( SERVO_FREQ );
delay(10);

}

void loop() {

int Toleranzen = 5;

int AnalogInput = analogRead(Poti);

if ( AnalogInput > LastAnalogInput + Toleranzen || AnalogInput < LastAnalogInput - Toleranzen) 
{
    Counter = map(AnalogInput, 0, 1023, 700, 2400);
    LastAnalogInput = AnalogInput;
    PCA9685.writeMicroseconds(12, Counter);
    Serial.println(Counter);
}
}

