//=====[Libraries]=============================================================
#include "mbed.h"
#include "arm_book_lib.h"
#include <stdio.h>
#include <string.h>


//=====[Defines]===============================================================
#define SYSTEM_DELAY_MS 1000 // 1-second delay 

//=====[Declaration and initialization of public global objects]===============
UnbufferedSerial uartUsb(USBTX, USBRX, 115200);

AnalogIn potentiometer(A0);
AnalogIn lm35(A1);         // Temperature sensor
DigitalIn mq2(PE_12);      // Gas sensor
DigitalInOut sirenPin(PE_10); // Buzzer

//=====[Declaration and initialization of public global variables]=============
float thresholdValue = 0.0;
float lm35TempC = 0.0;

bool tempWarning = false;
bool gasWarning = false;

//=====[Declarations (prototypes) of public functions]=========================
void inputsInit();
void outputsInit();
void evaluateSensors();
void reportStatus();
float getTemperatureC();

//=====[Main function]=========================================================
int main()
{
    inputsInit();
    outputsInit();
    
    while (true) {
        evaluateSensors();
        reportStatus();
        delay(SYSTEM_DELAY_MS);
    }
}

//=====[Implementations of public functions]===================================

void inputsInit()
{
    sirenPin.mode(OpenDrain);
    sirenPin.input(); // Initialize buzzer as off
}

void outputsInit()
{

}

float getTemperatureC()
{
    // (analogReading * 330)
    float analogReading = lm35.read();
    return (analogReading * 330);
}

void evaluateSensors()
{
    //potentiometer (0.0 - 1.0) to (0 - 100)
    thresholdValue = potentiometer.read() * 100.0;

    //  Read temperature
    lm35TempC = getTemperatureC();

    // Temperature Warning
    if (lm35TempC > thresholdValue) {
        tempWarning = true;
    } else {
        tempWarning = false;
    }

    // Gas Warning (mq2 is active LOW)
    if (!mq2) {
        gasWarning = true;
    } else {
        gasWarning = false;
    }

    // Activate or Deactivate Buzzer
    if (tempWarning || gasWarning) {
        sirenPin.output();
        sirenPin = LOW; // Turn on buzzer
    } else {
        sirenPin.input(); // Turn off buzzer
    }
}

void reportStatus()
{
    char str[100];
    int stringLength;

    if (tempWarning || gasWarning) {
        // Warning State
        if (tempWarning && gasWarning) {
            sprintf(str, "Buzzer ON - Cause: Temperature AND Gas!\r\n");
        } else if (tempWarning) {
            sprintf(str, "Buzzer ON - Cause: Temperature (%.2f \xB0 C > %.2f threshold)\r\n", lm35TempC, thresholdValue);
        } else if (gasWarning) {
            sprintf(str, "Buzzer ON - Cause: Gas Detected!\r\n");
        }
    } else {
        // Normal State
        sprintf(str, "System Normal | Temp: %.2f \xB0 C | Threshold: %.2f | Gas: Clear\r\n", lm35TempC, thresholdValue);
    }

    stringLength = strlen(str);
    uartUsb.write(str, stringLength);
}
