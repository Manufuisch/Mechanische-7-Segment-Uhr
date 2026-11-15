#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <Adafruit_PWMServoDriver.h>

/*
Manual clock calibration using a potentiometer connected to A1.
Adjust each displayed digit, then record its pulse width from the serial
monitor at 57600 baud to fill the ServoData matrix in Uhr_V2.cpp.
Matrix rows represent digits 0–9; columns represent channels 12–15.
This program controls channel 12. Change the channel
to calibrate the other servos. Calibrate without connected RTC to
prevent upload Error's.
*/

Adafruit_PWMServoDriver PCA9685 = Adafruit_PWMServoDriver();

// Reference limits; the active mapping below uses 700–2400 microseconds.
constexpr int SERVOMIN   =  225; 
constexpr int SERVOMAX   =  389;
constexpr int USMIN      =  700; 
constexpr int USMAX      = 2400;
constexpr int SERVO_FREQ =   50; // Analog servos run at ~50 Hz updates
constexpr int Chanel     =   12;

constexpr byte PotentiometerPin = A1;

int PulseWidthMicroseconds =0;

// Last accepted ADC reading, used to filter small input fluctuations.
int LastAnalogInput = 0;

void setup() 
{
Serial.begin(57600);

Wire.begin();

PCA9685.begin();

// Oscillator frequency used for the PWM timing calculations.
PCA9685.setOscillatorFrequency(26134940);
// Enable the servo driver's outputs through its active-LOW OE input.
pinMode(7,OUTPUT);
digitalWrite(7,LOW);
// Set the desired PWM frequency.
PCA9685.setPWMFreq( SERVO_FREQ );
delay(10);

}

void loop() {

// Update only when the input changes by more than five ADC counts.
int InputTolerance = 5;

int AnalogInput = analogRead(PotentiometerPin);

if ( AnalogInput > LastAnalogInput + InputTolerance || AnalogInput < LastAnalogInput - InputTolerance) 
{
    // Convert the ADC reading to a target pulse width in microseconds.
    PulseWidthMicroseconds = map(AnalogInput, 0, 1023, USMIN, USMAX);
    LastAnalogInput = AnalogInput;
    // Move the selected servo and print the calibration value for recording.
    PCA9685.writeMicroseconds(Chanel, PulseWidthMicroseconds);
    Serial.println(PulseWidthMicroseconds);
}
}

