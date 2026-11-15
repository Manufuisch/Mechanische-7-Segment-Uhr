#include <Arduino.h>
#include <Wire.h>
#include <RTClib.h>
#include <Adafruit_PWMServoDriver.h>
#include <RotaryEncoder.h>
#include <OneButton.h>

Adafruit_PWMServoDriver PCA9685 = Adafruit_PWMServoDriver();

RTC_DS3231 rtc;

constexpr int SERVO_FREQ = 50; // Analog servos run at ~50 Hz updates

constexpr int OE_PIN = 7; //Output Enable Pin for Servo driver

constexpr int DelayDriveTime = 2; // Delay in milliseconds between servo steps
constexpr int Mikroseconds = 5; // Step size in microseconds for servo movement

constexpr int PIN_INPUT = 2; // Encoder push-button input pin

constexpr int PIN_A = 4; //Encoder Pin A
constexpr int PIN_B = 3; // Encoder Pin B

constexpr int StepsEncoder = 5; // Encoder steps required for one digit adjustment

constexpr int NotDefined = -1;

OneButton button(PIN_INPUT, true);

RotaryEncoder encoder(PIN_A, PIN_B, RotaryEncoder::LatchMode::TWO03);

bool firstRun = true;

bool Enable = true;

bool Mode = false; // false = automatic mode / true = manual mode

int lastPosition[4] = {NotDefined, NotDefined, NotDefined, NotDefined};

byte TimesButtonPressed = 0;


// Enter the calibrated values from testprogramm.cpp
int ServoData[10][4] =
{
// Minute units digits (12), minute tens (13), hour units digits (14), hour tens (15)
{1579, 1685, 1363, 1102},
{1579, 1807, 1542, 1308},
{1717, 2021, 1655, 1407},
{2237, 2199, 1899, 1638},
{2400, 2293, 2012, 1783},
{ 851,  801, 2181, 2035},
{1030,  904, 2396, 2171},
{1180, 1148,  801, 2311},
{2147, 1308, 1064,  800},
{1914, 1477, 1130,  859}
};

// Function declarations
bool I2CBusRecovery();

void GetTime(int* );

bool DriveServos(int Goal[4], int Delay, int Steps);

bool SetupTime();

void ManuellPositioning(int Data[4], int TimesButtonPressed,  int PositionEncoder, int MinSteps, int OE);

/*
Function doubleClick():

- is called after every double-click
- increments the counter that tracks the number of double-clicks
- enables manual mode
*/
void doubleClick() {
Mode = true;
TimesButtonPressed ++;
}

void setup()
{
    // Disable servo PWM outputs to prevent uncontrolled movement
    digitalWrite(OE_PIN, HIGH);
    pinMode(OE_PIN, OUTPUT);
    
    button.attachDoubleClick(doubleClick);

    Serial.begin(57600);
    delay(1500);

    Serial.println("========== INIT START ==========");
    Serial.flush();

    // =====================================
    // 1. I2C bus recovery
    // =====================================

    Serial.println("Start I2C Bus Recovery...");

    if (!I2CBusRecovery())
    {
        Serial.println("ERROR: I2C bus blocked!");
        Serial.flush();

        // Do not enable servo outputs
        while (true)
        {
            delay(1000);
        }
    }

    Serial.println("I2C bus free!");

    // The Adafruit libraries subsequently initialize Wire via Wire.begin().

    // =====================================
    // 2. PCA9685 initialisation
    // =====================================

    bool PCAfound = false;
    
    // Try to initialize the PCA9685 up to five times
    for (int attempt = 1; attempt <= 5; attempt++)
    {
        Serial.print("PCA9685 attempt: ");
        Serial.println(attempt);
        Serial.flush();

        if (PCA9685.begin())
        {
            PCAfound = true;
            Serial.println("PCA9685 recognized!");
            break;
        }

        Serial.println("PCA9685 Init failed");
        delay(500);
    }

    if (!PCAfound)
    {
        Serial.println("Error: PCA9685 not reachable!");
        Serial.flush();

        while (true)
        {
            delay(1000);
        }
    }

    // =====================================
    // 3. RTC initialisation
    // =====================================

    bool RTCfound = false;
    // Try to initialize the RTC up to five times
    for (int attempt = 1; attempt <= 5; attempt++)
    {
        Serial.print("RTC attempt: ");
        Serial.println(attempt);
        Serial.flush();

        if (rtc.begin())
        {
            RTCfound = true;
            Serial.println("RTC recognized!");
            break;
        }

        Serial.println("RTC Init failed");
        delay(500);
    }

    if (!RTCfound)
    {
        Serial.println("Error: RTC not reachable!");
        Serial.flush();

        while (true)
        {
            delay(1000);
        }
    }

    // Set I2C speed
    Wire.setClock(100000);

    // =====================================
    // 4. Configure the PCA9685
    // =====================================

    // Calibrated using an oscilloscope
    PCA9685.setOscillatorFrequency(26134940);
    PCA9685.setPWMFreq(SERVO_FREQ);

    delay(100);

    Serial.println("PWM configrued!");


    // =====================================
    // 6. Enable servo outputs
    // =====================================

    delay(100);
    digitalWrite(OE_PIN, LOW);

    Serial.println("========== INIT successful ==========");
    Serial.flush();

    /*
    To set the date and time automatically, uncomment the line below for the first upload.
    Then comment it out again and upload the code a second time.
    */

    //rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));

}

void loop(){

button.tick();

// Array containing the four digits to display
int Data[4];

switch(Mode){

case false: //automatic mode

GetTime(Data);

break;

case true: // manual mode

encoder.tick();

ManuellPositioning(Data, TimesButtonPressed, encoder.getPosition(), StepsEncoder, Enable);

break;
}

/*
- looks up the calibrated target position for each digit and servo
- produces the target pulse widths in microseconds for the servo driver
*/
int Goals[4] = {
    ServoData[Data[3]][0],  // Minute units digit               , channel 12
    ServoData[Data[2]][1],  // tens digit of the minutes , channel 13
    ServoData[Data[1]][2],  // hour units digit                 , channel 14
    ServoData[Data[0]][3]   // tens digit of the hours   , channel 15
};

Enable = DriveServos(Goals, DelayDriveTime, Mikroseconds);

}
/*
Function I2CBusRecovery():

- checks whether another I2C device is holding SCL or SDA LOW (see README.md for more information)
- if SDA is held LOW, generates up to nine clock pulses to let the device complete its transfer
- generates a STOP condition to release the bus
- returns true if both SCL and SDA are HIGH
*/

bool I2CBusRecovery()
{   // SDA and SCL are automatically detected by the Arduino framework
    // SDA and SCL are set to a high-impedance state (released)
    // External pull-ups ensure a HIGH level
    digitalWrite(SDA, LOW);
    digitalWrite(SCL, LOW);

    pinMode(SDA, INPUT);
    pinMode(SCL, INPUT);

    delayMicroseconds(20);

    // SCL must be HIGH
    if (digitalRead(SCL) == LOW)
    {
        Serial.println("Error: SCL blocked!");
        return false;
    }

    //If SDA is LOW: initiate recovery
    if (digitalRead(SDA) == LOW)
    {
        Serial.println("SDA blocked - starting Recovery");

        for (uint8_t i = 0; i < 9; i++)
        {
            // Pull SCL LOW
            digitalWrite(SCL, LOW);
            pinMode(SCL, OUTPUT);
            delayMicroseconds(10);

            // Release SCL (pull-up pulls it HIGH)
            pinMode(SCL, INPUT);

            // Wait a maximum of 2 ms for a HIGH signal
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

            // Check whether SDA has been released
            if (digitalRead(SDA) == HIGH)
            {
                Serial.println("SDA wieder HIGH!");
                break;
            }
        }
    }

    // SDA still LOW after recovery?
    if (digitalRead(SDA) == LOW)
    {
        Serial.println("FEHLER: SDA weiterhin LOW!");
        return false;
    }

    // Generate I2C STOP condition
    // First, set SCL and SDA to LOW
    digitalWrite(SCL, LOW);
    pinMode(SCL, OUTPUT);

    digitalWrite(SDA, LOW);
    pinMode(SDA, OUTPUT);

    delayMicroseconds(10);

   // Release SCL
    pinMode(SCL, INPUT);

    unsigned long start = micros();

    while (digitalRead(SCL) == LOW)
    {
        if (micros() - start > 2000)
        {
            Serial.println("STOP: SCL blocked again!");
            return false;
        }
    }

    delayMicroseconds(10);

    //Release SDA -> STOP
    pinMode(SDA, INPUT);
    delayMicroseconds(10);

    return (digitalRead(SDA) == HIGH &&
            digitalRead(SCL) == HIGH);
}

/*
Function GetTime():

- reads the current time from the RTC
- splits the hours and minutes into tens and units, respectively
- stores the calculated digits in the provided array
*/

void GetTime(int* Data){

DateTime now = rtc.now();

int Hours = now.hour();

Data[0] = Hours / 10; // Integer division extracts the tens digit
Data[1] = Hours % 10; //Modulo provides the remainder of integer division

int Minutes = now.minute();

Data[2] = Minutes / 10; // Integer division extracts the tens digit
Data[3] = Minutes % 10; //Modulo provides the remainder of integer division

}


unsigned long lastMillis = 0;

int ServosDriven[4] = {1,1,1,1};

int counter[4] = {0,0,0,0};

bool Higher[4] ={true,true,true,true};

byte ServoslefttoDrive = 4;

bool ServosBusy = false;

int newPosition[4] = {NotDefined, NotDefined, NotDefined, NotDefined};

/*
Function DriveServos():

- is responsible for moving the servos to their target positions
- the target position is not approached directly; in each loop, all servos that need to reach a target position are advanced by one step
- uses a non-blocking interval between steps
- checks whether the servos are being positioned for the first time
- returns whether all target positions have been sent to the servo driver
*/

bool DriveServos(int Goal[4], int Delay, int Steps){

//a new position can only be calculated when none of the servos are still active
if(!ServosBusy){

// Calculate the movement parameters
for(int ServoCounter = 3; ServoCounter >= 0; ServoCounter--){

counter[ServoCounter] = 0;

newPosition[ServoCounter] = Goal[ServoCounter];

// Check whether the servo position is still unknown
if(lastPosition[ServoCounter] == NotDefined){firstRun = true;}else{firstRun = false;}

//activates the servo only when it needs to move to a new position
if(newPosition[ServoCounter] == lastPosition[ServoCounter]){ServosDriven[ServoCounter] = 0;}
else{
    ServosDriven[ServoCounter] = 1; 
    if(ServoslefttoDrive < 4)ServoslefttoDrive++;
    }

int Maths = 0;

//determines whether the new value is smaller or larger than the current one and calculates the difference accordingly
if(newPosition[ServoCounter] > lastPosition[ServoCounter]){

Higher[ServoCounter] = true;

Maths = newPosition[ServoCounter] - lastPosition[ServoCounter];

}
else
{
Higher[ServoCounter] =false;

Maths = lastPosition[ServoCounter] - newPosition[ServoCounter];
}
//calculates how many full steps the servo must move to reach the target position
counter[ServoCounter] = Maths / Steps;
}
}

//only if a servo needs to be moved
if(ServoslefttoDrive > 0){

ServosBusy = true;

unsigned long currentTime = millis();
//delay with millis()
if(currentTime - lastMillis >= Delay){
// Calculate the next position for each active servo
for(int ServoCounter =0; ServoCounter < 4; ServoCounter++){
//evaluates whether a given servo needs to be moved
if(ServosDriven[ServoCounter] ==1)
{   
    if(firstRun == false && counter[ServoCounter] != 0){
     //In each loop, the servo moves only one step at a time until the full number of steps has been reached.
     if(Higher[ServoCounter] == true)lastPosition[ServoCounter]+= Steps; else lastPosition[ServoCounter]-= Steps;

     counter[ServoCounter] --;

    }
    else
    {   
        //if it is the first run, the servo must be moved directly to the target position, as the current position is unknown
        // After all full steps, cover the remaining distance by setting the exact target position
        lastPosition[ServoCounter] = newPosition[ServoCounter];
    }
}
}
// drive servo loop
for(int ServoCounter =0; ServoCounter < 4; ServoCounter++){
// Check whether this servo still needs to move
if(ServosDriven[ServoCounter] == 1){
// Once the target value is reached, mark this servo as finished.
if(newPosition[ServoCounter] == lastPosition[ServoCounter]){ServosDriven[ServoCounter] = 0; ServoslefttoDrive--;}
//ServoCounter +12 = channel 12, 13, 14, 15 (connected channels)
PCA9685.writeMicroseconds(ServoCounter +12, lastPosition[ServoCounter]);
}
}
lastMillis = currentTime;
}
}
ServosBusy = (ServoslefttoDrive > 0);
// Return true once all target positions have been sent to the servo driver
return !ServosBusy;
}


int lastPositionEncoder =NotDefined;

int MathsEncoder = 0;

static int lastAdjustmentStep = 0;

int WatchCounter[4] = {0,0,0,0};

/*
Function ManuellPositioning():

- uses the provided encoder data and processes whether a valid rotation has occurred
- manages the manual menu
- evaluates the rotations and calculates the newly set number
- prevents invalid times from being set
- sets the newly configured RTC time when exiting manual mode
*/

void ManuellPositioning(int Data[4], int CounterButtonPressed,  int PositionEncoder, int MinSteps, int OE){

DateTime now = rtc.now();

// Finish manual adjustment and return to automatic mode
if(CounterButtonPressed == 5){

    //converting tens and ones into full numbers
    int hours = WatchCounter[0] * 10 + WatchCounter[1];
    int minutes = WatchCounter[2] * 10 + WatchCounter[3];
    
    // Set the adjusted time while preserving the current date
    rtc.adjust(DateTime(
        now.year(), now.month(), now.day(),
        hours, minutes, 0 // Reset seconds to zero when setting the time
    ));

    for(int i = 0; i < 4; i++){
        // Preserve the adjusted digits for this loop iteration, then reset the stored settings
        Data[i] = WatchCounter[i];
        WatchCounter[i] = 0;
    }
    // set back to automatic mode
    TimesButtonPressed = 0;
    Mode = false;
    return;
}

int currentServo = CounterButtonPressed -1;

int newPositionEncoder =  NotDefined;

// Accept new encoder positions only when no servo movement is in progress
if(OE) newPositionEncoder =PositionEncoder;

// Initialize or reset the encoder reference so the servos can first move to their zero positions
if(lastPositionEncoder == NotDefined || newPositionEncoder == NotDefined)lastPositionEncoder = newPositionEncoder;

//reset the position variables to ensure that no earlier step is carried over when button is pressed
if (CounterButtonPressed != lastAdjustmentStep) {
    lastPositionEncoder = PositionEncoder;
    lastAdjustmentStep = CounterButtonPressed;
}

if(OE && newPositionEncoder != lastPositionEncoder){

MathsEncoder = newPositionEncoder - lastPositionEncoder;

// If the positive encoder movement reaches the required step threshold
if(MathsEncoder >= MinSteps)
{

switch (currentServo) {
    case 0: // tens digit of the hour: 0–2
        if (WatchCounter[0] < 2) {
            WatchCounter[0]++;
        }
        // Limit the hours to 23 when the tens digit is 2.
        if (WatchCounter[0] == 2 && WatchCounter[1] > 3) {
            WatchCounter[1] = 3;
        }
        break;

    case 1: // Hour units digit
        // Allow units up to 3 when the hour tens digit is 2; otherwise allow up to 9
        if (WatchCounter[1] < (WatchCounter[0] == 2 ? 3 : 9)) {
            WatchCounter[1]++;
        }
        break;

    case 2: //tens digit of the minutes: 0–5
        if (WatchCounter[2] < 5) {
            WatchCounter[2]++;
        }
        break;

    case 3: //Minute units digits: 0–9
        if (WatchCounter[3] < 9) {
            WatchCounter[3]++;
        }
        break;
}

lastPositionEncoder = newPositionEncoder;

// If the negative encoder movement reaches the required step threshold
}else if(MathsEncoder <= -MinSteps){WatchCounter[currentServo]--;lastPositionEncoder = newPositionEncoder;} // The lower limit is enforced below

// Reset out-of-range digits to zero 
if(WatchCounter[currentServo] == 10 || WatchCounter[currentServo] < 0) WatchCounter[currentServo] = 0;

//can be used for debugging
/*
Serial.print("Position: ");
Serial.print(currentServo);
Serial.print(" | Digit: ");
Serial.print(WatchCounter[currentServo]);
Serial.print(" | Encoder: ");
Serial.println(PositionEncoder);
*/

switch(CounterButtonPressed){

case 1:

Data[0] = WatchCounter[currentServo]; // tens digit of the hours   , channel 15
break;

case 2:

Data[1] = WatchCounter[currentServo]; // hour units digit                 , channel 14
break;

case 3:

Data[2] = WatchCounter[currentServo]; // tens digit of the minutes , channel 13
break;

case 4:

Data[3] = WatchCounter[currentServo]; // Minute units digit               , channel 12
break;

}
}
// Copy the stored digits, even when no new movement has been detected
for (int i = 0; i < 4; i++) {
    Data[i] = WatchCounter[i];
}
}

