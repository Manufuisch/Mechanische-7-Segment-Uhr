
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver PCA9685(0x40);

void setup()
{

    pinMode(7,OUTPUT);
    digitalWrite(7,HIGH);
    Serial.begin(57600);
    delay(1500);

    Serial.println("1 - Vor Wire.begin()");
    Serial.flush();

    Wire.begin();

    Serial.println("2 - Nach Wire.begin()");
    Serial.flush();

    Wire.setClock(100000);

    // PCA9685 direkt ueber I2C pruefen
    Serial.println("3 - Vor PCA9685 I2C-Test");
    Serial.flush();

    Wire.beginTransmission(0x40);
    byte statusPCA = Wire.endTransmission();

    Serial.print("4 - PCA9685 I2C-Status: ");
    Serial.println(statusPCA);
    Serial.flush();

    // DS3231 direkt ueber I2C pruefen
    Serial.println("5 - Vor DS3231 I2C-Test");
    Serial.flush();

    Wire.beginTransmission(0x68);
    byte statusRTC = Wire.endTransmission();

    Serial.print("6 - DS3231 I2C-Status: ");
    Serial.println(statusRTC);
    Serial.flush();

    // Adafruit-Bibliothek initialisieren
    Serial.println("7 - Vor PCA9685.begin()");
    Serial.flush();

    bool erfolg = PCA9685.begin();

    Serial.print("8 - PCA9685.begin(): ");
    Serial.println(erfolg ? "ERFOLG" : "FEHLER");

    Serial.println("9 - Vor PWM-Konfiguration");
Serial.flush();

PCA9685.setOscillatorFrequency(26134940);
PCA9685.setPWMFreq(50);

Serial.println("10 - PWM-Konfiguration erfolgreich");
Serial.flush();

Serial.println("11 - Vor Servoausgabe");
Serial.flush();
digitalWrite(7,LOW);
PCA9685.writeMicroseconds(14, 1500);

Serial.println("12 - Servoausgabe abgeschlossen");
Serial.flush();

}

void loop()
{
    digitalWrite(LED_BUILTIN, HIGH);
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);
    delay(500);
}
