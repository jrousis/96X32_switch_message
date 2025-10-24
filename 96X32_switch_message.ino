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
#include "fonts/Big_font.h"
#include <EEPROM.h>
#include <tinyxml2.h>
#include "BluetoothSerial.h"
String device_name = "ROUSIS_LED_disp.";
//Fire up the DMD library as dmd
#define LED_PIN 15
#define AUTO_BRIGHTNESS 0
#define INIT_BRIGHTNESS 255
#define DISPLAYS_ACROSS 3
#define DISPLAYS_DOWN 1
DMD dmd(DISPLAYS_ACROSS, DISPLAYS_DOWN, PROTOCOL_QIANGLI);
#define PIXELS_X (DISPLAYS_ACROSS * 32)
#define PIXELS_Y (DISPLAYS_DOWN * 16)

// variable for photo sensor brightness
#define SAMPLES_MAX 60
#define PHOTO_SAMPLE_TIME 3000
unsigned long photo_delay = 0;
const int photoPin = 36;
uint8_t photoValue = 0;
uint8_t Brightness = 255;
int8_t samples_metter = -1;
uint16_t page_center = 0;
uint8_t photo_samples[SAMPLES_MAX];

const int InputPin_1 = 39;
const int InputPin_2 = 34;
const int InputPin_3 = 15;
const int InputPin_4 = 18;
byte switch_state = 0;
byte last_switch_state = 0;

//EEPROM data ADDRESSER
#define EEP_PAGE_1 0
#define EEP_PAGE_2 32
#define EEP_PAGE_3 64
#define EEP_PAGE_4 96
#define EEP_PAGE_5 128
#define EEP_INITIAL 150

// Check if Bluetooth is available
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif

// Check Serial Port Profile
#if !defined(CONFIG_BT_SPP_ENABLED)
#error Serial Port Profile for Bluetooth is not available or not enabled. It is only available for the ESP32 chip.
#endif

BluetoothSerial SerialBT; // 

const char Company[] = { "Rousis Systems" };
const char Device[] = { "Shwitch display" };
const char Version[] = { "V.2.1" };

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

//----------------------------------------------------------------------------------------
void writeString(char add, String data, uint8_t length)
{
    int _size = length; // data.length();
    int i;
    for (i = 0; i < _size; i++)
    {
        EEPROM.write(add + i, data[i]);
    }
    EEPROM.write(add + _size, '\0');   //Add termination null character for String Data
    EEPROM.commit();
}

String read_String(char add, uint8_t length)
{
    int i;
    char data[100]; //Max 100 Bytes
    int len = 0;
    unsigned char k;
    k = EEPROM.read(add);
    while (k != '\0' && len < length)   //Read until null character
    {
        k = EEPROM.read(add + len);
        data[len] = k;
        len++;
    }
    data[len] = '\0';
    return String(data);
}

void read_pages_EEP()
{
    uint8_t check_eep = EEPROM.read(EEP_INITIAL);
    if (check_eep)
    {
		// Message: "ΔΙΑΧΩΡΙΣΤΗΡΑΣ" in Greek Windows-1253 encoding
        // C4,C9,C1,D7,D9,D1,C9,D3,D4,C7,D1,C1,D3
		char textA[] = { 0xC4, 0xC9, 0xC1, 0xD7, 0xD9, 0xD1, 0xC9, 0xD3, 0xD4, 0xC7, 0xD1, 0xC1, 0xD3 ,0X5C,
            //D3,C5,20,C1,CD,C1,CC,CF,CD,C7
						0xD3, 0xC5, 0x20, 0xC1, 0xCD, 0xC1, 0xCC, 0xCF, 0xCD, 0xC7, 0x00 }; // ΤΕ ΑΝΑΛΟΓΗΣ
        writeString(EEP_PAGE_1, textA, 32);

        // Message: "ΝΕΟΣ ΠΕΛΑΤΗΣ" = CD,C5,CF,D3,5C,D0,C5,CB,C1,D4,C7,D3
		char textB[] = { 0xCD, 0xC5, 0xCF, 0xD3, 0X5C, 0xD0, 0xC5, 0xCB, 0xC1, 0xD4, 0xC7, 0xD3, 0x00 }; // ΝΕΟΣ ΠΕΛΑΤΗΣ
		writeString(EEP_PAGE_2, textB, 32);

		// Message: "ΤΕΛΟΣ ΠΕΛΑΤΗ" = D4,C5,CB,CF,D3,5C,D0,C5,CB,C1,D4,C7
		char textC[] = { 0xD4, 0xC5, 0xCB, 0xCF, 0xD3, 0X5C, 0xD0, 0xC5, 0xCB, 0xC1, 0xD4, 0xC7, 0x00 }; // ΤΕΛΟΣ ΠΕΛΑΤΗ
		writeString(EEP_PAGE_3, textC, 32);

		// Message: "ΔΙΑΔΙΚΑΣΙΑ ΑΠΟΛΑΣΠΩΣΗΣ" = C4,C9,C1,C4,C9,CA,C1,D3,C9,C1,5C,C1,D0,CF,CB,C1,D3,D0,D9,D3,C7,D3
        char textD[] = { 0xC4, 0xC9, 0xC1, 0xC4, 0xC9, 0xCA, 0xC1, 0xD3, 0xC9, 0xC1, 0X5C,
			0xC1, 0xD0, 0xCF, 0xCB, 0xC1, 0xD3, 0xD0, 0xD9, 0xD3, 0xC7, 0xD3, 0x00 }; // ΔΙΑΔΙΚΑΣΙΑ ΑΠΟΛΑΣΠΩΣΗΣ
		writeString(EEP_PAGE_4, textD, 32);

		// Default Message: "--"
		char text_default[] = { '-', '-', 0x00 };
        writeString(EEP_PAGE_5, text_default, 32);
        EEPROM.write(EEP_INITIAL, 0);
        EEPROM.commit();

        Serial.println("Initial EEprom settings");

    }
}

// The setup() function runs once each time the micro-controller starts
void setup()
{
    Serial.begin(115200);
    while (!Serial);
    delay(100);
    Serial.println(__FILE__);
    Serial.println(__DATE__ " " __TIME__);
    Serial.println("Start initializing...");

    //set LED pin as output
    pinMode(LED_PIN, OUTPUT);
    //LED ON
    digitalWrite(LED_PIN, LOW);
    EEPROM.begin(256);

    read_pages_EEP();
    // --- Bluetooth Setup ---
    //   Replaces temporary with Serial0 ?????
    //SerialBT.setPin("1234");              // ΠΡΕΠΕΙ να είναι πριν το begin()
    //SerialBT.enableSSP();                 // Ενεργοποιεί Secure Simple Pairing

    //if (!SerialBT.begin(device_name)) {
    //    Serial.println("❌ Bluetooth initialization failed!");
    //}
    //else {
    //    Serial.printf("✅ Bluetooth \"%s\" started.\n", device_name.c_str());
    //    Serial.println("🔐 PIN code: 1234");
    //}
    //delay(2000);

    pinMode(InputPin_1, INPUT_PULLUP);
    pinMode(InputPin_2, INPUT_PULLUP);
    pinMode(InputPin_3, INPUT_PULLUP);
    pinMode(InputPin_4, INPUT_PULLUP);
    //attachInterrupt(SWITCH_PIN, switch_ISR, CHANGE);

    uint8_t cpuClock = ESP.getCpuFreqMHz();
    timer = timerBegin(0, cpuClock, true);
    timerAttachInterrupt(timer, &triggerScan, true);
    timerAlarmWrite(timer, 500, true);
    timerAlarmEnable(timer);    

	dmd.setBrightness(Brightness);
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
   
}

// Add the main program code into the continuous loop() function
void loop()
{
    String Page_str;

    if (!digitalRead(InputPin_1)) // If is low show message 1
    {
        Page_str = read_String(EEP_PAGE_1, 32);
        switch_state = 1;
    }
    else if (!digitalRead(InputPin_2)) // If is low show message 2
    {
        Page_str = read_String(EEP_PAGE_2, 32);
        switch_state = 2;
    }
    else if (!digitalRead(InputPin_3)) // If is low show message 3
    {
        Page_str = read_String(EEP_PAGE_3, 32);
        switch_state = 3;
    }
    else if (!digitalRead(InputPin_4)) // If is low show message 4
    {
        Page_str = read_String(EEP_PAGE_4, 32);
        switch_state = 4;
    }
    else
    {                                   // If no input low show default message
        Page_str = read_String(EEP_PAGE_5, 32);
        switch_state = 5;
    }

    if (switch_state != last_switch_state)
    {
		dmd.clearScreen(true);
        Serial.print("Switch state changed: "); Serial.println(switch_state);
        last_switch_state = switch_state;
    }

    
    int splitPos = Page_str.indexOf(0x5C);
    // Αν βρεθεί ο χαρακτήρας '\'
    if (splitPos != -1) {
		dmd.selectFont(SystemFont5x7_greek);
        // Χωρίζει το String σε δύο μέρη
        String line1 = Page_str.substring(0, splitPos);
        String line2 = Page_str.substring(splitPos + 1);
        char line_arr1[17] = { 0 };
        char line_arr2[17] = { 0 };
        line1.toCharArray(line_arr1, sizeof(line_arr1));
        line2.toCharArray(line_arr2, sizeof(line_arr2));

        uint8_t line1_len = get_len(line_arr1, sizeof(line_arr1));
        uint8_t line2_len = get_len(line_arr2, sizeof(line_arr2));
        int center1 = find_center(line_arr1, line1_len, 1);
        int center2 = find_center(line_arr2, line2_len, 1);

		/*Serial.println();
        Serial.print("Line 1 center: "); Serial.println(center1);
        Serial.print("Line 2 center: "); Serial.println(center2);
        Serial.println("-------------------------------------");*/

		dmd.drawString(center1, 0, line_arr1, line1_len, GRAPHICS_NORMAL, 1);
        dmd.drawString(center2, 9, line_arr2, line2_len, GRAPHICS_NORMAL, 1);

        //delay(3000);
    }
    else {
        // Αν δεν βρεθεί ο χαρακτήρας '\', εκτυπώνει το ίδιο το String
        char page_arr[17] = { 0 };
        Page_str.toCharArray(page_arr, sizeof(page_arr));

        /*if (cent < 28)
        {
            dmd.selectFont(Big_font);
            cent = get_center(page_arr, sizeof(page_arr), 1);
            dmd.drawString((PIXELS_X - cent) / 2, 0, page_arr, line_len, GRAPHICS_NORMAL, 1);
        }
        else {
            dmd.drawString((PIXELS_X - cent) / 2, 4, page_arr, line_len, GRAPHICS_NORMAL, 1);
        }*/
		dmd.selectFont(Big_font);
        uint8_t line_len = get_len(page_arr, sizeof(page_arr));
        int cent = find_center(page_arr, line_len, 1);

		// Print the message and the center it
		//Serial.println("-------------------------------------");
		//Serial.print("Center: "); Serial.println(cent);
		//Serial.print("Len: "); Serial.println(line_len);
		//// Print the page_arr
		//Serial.print("Message: "); Serial.println(page_arr);
  //      Serial.println();



        if (cent == -1) {
			dmd.scrollingString(0, 0, page_arr, line_len, 2, 4);
        }
        else {
            dmd.drawString(cent, 0, page_arr, line_len, GRAPHICS_NORMAL, 1);
            delay(500);
        }
        
		//delay(3000);
    }


    if (Serial.available() > 0) {
        // Read characters from Serial until a newline character is received
        String xmlData = Serial.readStringUntil('\n');

        // Create a tinyxml2 document
        tinyxml2::XMLDocument doc;

        // Parse the XML string
        tinyxml2::XMLError error = doc.Parse(xmlData.c_str());

        // Check for parsing errors
        if (error == tinyxml2::XML_SUCCESS) {
            // Get the root element
            tinyxml2::XMLElement* root = doc.RootElement();

            // Check if the root element exists
            if (root) {
                const char* elementValue;
                // Get the 'element' element
                tinyxml2::XMLElement* page1 = root->FirstChildElement("p1");
                tinyxml2::XMLElement* page2 = root->FirstChildElement("p2");
                tinyxml2::XMLElement* page3 = root->FirstChildElement("p3");
                tinyxml2::XMLElement* page4 = root->FirstChildElement("p4");
                tinyxml2::XMLElement* page5 = root->FirstChildElement("p5");

                if (page1) {
                    // Get the text value inside the 'element' element
                    elementValue = page1->GetText();
                    // Print the result
                    Serial.print("Page 1: ");
                    Serial.println(elementValue);
                    writeString(EEP_PAGE_1, elementValue, 30);
                }
                if (page2) {
                    // Get the text value inside the 'element' element
                    elementValue = page2->GetText();
                    // Print the result
                    Serial.print("Page 2: ");
                    Serial.println(elementValue);
                    writeString(EEP_PAGE_2, elementValue, 30);
                }
                if (page3) {
                    // Get the text value inside the 'element' element
                    elementValue = page3->GetText();
                    // Print the result
                    Serial.print("Page 3: ");
                    Serial.println(elementValue);
                    writeString(EEP_PAGE_3, elementValue, 30);
                }
                if (page4) {
                    // Get the text value inside the 'element' element
                    elementValue = page4->GetText();
                    // Print the result
                    Serial.print("Page 4: ");
                    Serial.println(elementValue);
                    writeString(EEP_PAGE_4, elementValue, 30);
                }
                if (page5) {
                    // Get the text value inside the 'element' element
                    elementValue = page5->GetText();
                    // Print the result
                    Serial.print("Page 5: ");
                    Serial.println(elementValue);
                    writeString(EEP_PAGE_5, elementValue, 30);
                }
                EEPROM.commit();

            }
            else {
                Serial.println("Error: Root element not found");
            }
        }
        else {
            Serial.print("Error parsing XML. Error code: ");
            Serial.println(error);
        }
    }

    if (millis() - photo_delay > PHOTO_SAMPLE_TIME)
    {
        photo_sample();
        photo_delay = millis();
    }

    delay(100);
}

uint8_t get_len(String arr, uint8_t len)
{
    uint8_t count = 0;

    for (size_t i = 0; i < len; i++)
    {
        if (arr[i] == 0)
            break;
        count++;
    }
    //Serial.print("Characters: "); Serial.println(count);
    return count;
}

void photo_sample(void) {
    // Reading potentiometer value
    if (!AUTO_BRIGHTNESS) { return; }

    photoValue = analogRead(photoPin);
    if (photoValue < 200) { photoValue = 1; }
    photoValue = (4095 - photoValue);
    photoValue = 0.06 * photoValue; //(255 / 4095) = 0.06
    if (photoValue > 240) { photoValue = 255; }
    Brightness = photoValue;
    if (Brightness < 20) { Brightness = 20; }

    if (samples_metter == -1) {
        samples_metter = 0;
        dmd.setBrightness(Brightness);
        Serial.print("First Sensor value = ");
        Serial.println(Brightness);
    }
    photo_samples[samples_metter] = Brightness;
    samples_metter++;

    /*Serial.print("Sample metter nummber = ");
    Serial.println(samples_metter);
    Serial.print("Sensor value =  ");
    Serial.println(Brightness);*/

    if (samples_metter >= SAMPLES_MAX)
    {
        uint16_t A = 0;
        uint8_t i;
        for (i = 0; i < SAMPLES_MAX; i++) { A += photo_samples[i]; }
        samples_metter = 0;
        Brightness = A / SAMPLES_MAX;
        //uint8_t digits = eeprom_read_byte((uint8_t*)FAV_eep + DISPLAY_DIGITS);
        //TLC_config_byte(sram_brigt,digits);
        dmd.setBrightness(Brightness);
        Serial.print("Average Sensor value to brightness = ");
        Serial.println(Brightness);
    }
}

// Subrutine Get center position of message
int find_center(String arr, uint8_t len, uint8_t space) {
    uint16_t Legth_page = 0;
    uint8_t count = 0;

    for (size_t i = 0; i < len; i++)
    {
        if (arr[i] == 0)
            break;
        count++;
        Legth_page += dmd.charWidth(arr[i]) + space;
    }
	// if the length is more than display width return -1
	if (Legth_page > PIXELS_X) {
		return -1;
	}
    //Calculate center position
    Legth_page = (PIXELS_X - (Legth_page - 1)) / 2;

    return Legth_page;
}