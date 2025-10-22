// Visual Micro is in vMicro>General>Tutorial Mode
// 
/*
    Name:       96X32_switch_message.ino
    Created:	27/9/2023 8:01:45 μμ
    Author:     ROUSIS_FACTORY\user
*/
#include <DMD32_B.h>       
#include "fonts/SystemFont5x7_greek.h"
#include "fonts/Droid_Sans_24.h"
#include "fonts/Verdana_Greek.h"
//Fire up the DMD library as dmd
#define SWITCH_PIN 36
#define INIT_BRIGHTNESS 255
#define DISPLAYS_ACROSS 3
#define DISPLAYS_DOWN 2
DMD dmd(DISPLAYS_ACROSS, DISPLAYS_DOWN, PROTOCOL_QIANGLI);
#define PIXELS_X (DISPLAYS_ACROSS * 32)
#define PIXELS_Y (DISPLAYS_DOWN * 16)

const char Company[] = { "Rousis Systems" };
const char Device[] = { "Shwitch display" };
const char Version[] = { "V.1.1" };

//Timer setup
//create a hardware timer  of ESP32
hw_timer_t* timer = NULL;
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;

/*--------------------------------------------------------------------------------------
  Interrupt handler for Timer1 (TimerOne) driven DMD refresh scanning, this gets
  called at the period set in Timer1.initialize();
--------------------------------------------------------------------------------------*/
void IRAM_ATTR triggerScan()
{
    portENTER_CRITICAL_ISR(&timerMux);
    dmd.scanDisplayBySPI();
    portEXIT_CRITICAL_ISR(&timerMux);
}

void IRAM_ATTR switch_ISR() {
    Serial.println();
    Serial.println("Switch interupt triggered..");

    if (digitalRead(SWITCH_PIN))
    {
        display_open();
        Serial.println("Switch ON");
    }
    else
    {
        display_close();
        Serial.println("Switch OFF");
    }
    delay(30);
}

// The setup() function runs once each time the micro-controller starts
void setup()
{
    Serial.begin(115200);
    delay(100);
    Serial.println("Start initializing...");

    pinMode(SWITCH_PIN, INPUT_PULLUP);
    attachInterrupt(SWITCH_PIN, switch_ISR, CHANGE);

    uint8_t cpuClock = ESP.getCpuFreqMHz();
    timer = timerBegin(0, cpuClock, true);
    timerAttachInterrupt(timer, &triggerScan, true);
    timerAlarmWrite(timer, 300, true);
    timerAlarmEnable(timer);

    dmd.setBrightness(INIT_BRIGHTNESS);
    dmd.clearScreen(true);   //true is normal (all pixels off), false is negative (all pixels on)
    dmd.selectFont(SystemFont5x7_greek);
    dmd.drawString(0, 0, Company, sizeof(Company) - 1, GRAPHICS_NORMAL, 1);
    dmd.drawString(0, 8, Device, sizeof(Device) - 1, GRAPHICS_NORMAL, 1);
    delay(2000);

    dmd.clearScreen(true);
    dmd.drawString(0, 0, "Software Version", 16, GRAPHICS_NORMAL, 1);
    dmd.drawString(0, 8, Version, sizeof(Version) - 1, GRAPHICS_NORMAL, 1);
    delay(2000);

    dmd.selectFont(Verdana_Greek);

    if (digitalRead(SWITCH_PIN))
    {
        display_open();
    }
    else 
    {
        display_close();
    }
}

// Add the main program code into the continuous loop() function
void loop()
{


}

void display_open() {
    //dmd.selectFont(Verdana_Greek);
    dmd.selectFont(Droid_Sans_24);
    dmd.clearScreen(true);    
    dmd.drawString(2, 5, "EAEY0EP0", 8, GRAPHICS_NORMAL, 1);

    dmd.drawFilledBox(16, 17, 21, 18, GRAPHICS_INVERSE);
    dmd.drawFilledBox(52, 14, 58, 15, GRAPHICS_NORMAL);
}

void display_close() {
    dmd.selectFont(Droid_Sans_24);
    dmd.clearScreen(true);
    dmd.drawString(12, 5, "HAHPEE", 6, GRAPHICS_NORMAL, 1);

    dmd.drawFilledBox(14, 7, 21, 8, GRAPHICS_NORMAL);
    dmd.drawFilledBox(14, 14, 21, 15, GRAPHICS_INVERSE);

    dmd.drawFilledBox(29, 17, 34, 18, GRAPHICS_INVERSE);

    dmd.drawFilledBox(74, 9, 82, 21, GRAPHICS_INVERSE);
    dmd.drawLine(74, 9, 80, 15, GRAPHICS_NORMAL);
    dmd.drawLine(75, 9, 81, 15, GRAPHICS_NORMAL);
    dmd.drawLine(79, 16, 74, 21, GRAPHICS_NORMAL);
    dmd.drawLine(80, 16, 75, 21, GRAPHICS_NORMAL);
}
