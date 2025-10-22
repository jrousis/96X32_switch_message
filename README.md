# 96x32 Switch Display (ESP32)

Short description
-----------------
ESP32 sketch to drive a 96x32 dot-matrix display (3 × 32 × 2 × 16 modules) using the DMD32_B library. The display shows a simple "open" or "close" message depending on a hardware switch (GPIO36). Designed for small signage or status indicators.

Repository contents
-------------------
- 96X32_switch_message.ino — Main Arduino/ESP32 sketch
- fonts/ — Font files used by the sketch (SystemFont5x7_greek.h, Droid_Sans_24.h, Verdana_Greek.h)
- README.md — This file

Pseudocode / Plan used to create this README
--------------------------------------------
1. Identify purpose: describe what the project does and which hardware it targets.
2. Enumerate required hardware and the minimal wiring (switch pin + display power/GND).
3. List software dependencies (DMD32_B + Arduino/PlatformIO).
4. Provide build and upload instructions for Arduino IDE and PlatformIO.
5. Explain runtime behavior and how to change key constants in code (SWITCH_PIN, brightness).
6. Add troubleshooting tips and license information.
7. Provide contact/credits and version.

Hardware
--------
- ESP32 development board (any common dev board)
- 96x32 LED matrix composed of 3 displays across × 2 down (each module 32×16)
- Momentary switch (or toggle) for input
- 5V (or required DMD voltage) power supply for matrix
- Common ground between ESP32 and display power supply

Recommended wiring
------------------
- SWITCH:
  - Connect one side of the switch to GPIO36 (defined in code as `SWITCH_PIN`).
  - Connect the other side to GND.
  - The sketch uses `pinMode(SWITCH_PIN, INPUT_PULLUP)` so the switch should pull the pin to GND when closed.
- DISPLAY:
  - Power: VCC and GND to appropriate supply (check your matrix voltage).
  - Signal pins: the DMD32_B library and the particular DMD hardware determine the SPI/data pins — consult the library docs/examples if you need to change wiring. (Avoid assumptions here; follow your DMD module's wiring doc.)

Software dependencies
---------------------
- Arduino IDE (or PlatformIO)
- ESP32 board support package (Espressif)
- DMD32_B library (install via Library Manager or place into `libraries/`)
- Font headers stored in `fonts/` (already included in this workspace)

Key constants in code
--------------------
- SWITCH_PIN — currently defined as `36`. Change to another input pin if needed.
- INIT_BRIGHTNESS — initial brightness (0–255)
- DISPLAYS_ACROSS / DISPLAYS_DOWN — change if your physical arrangement differs

Build & flash (Arduino IDE)
---------------------------
1. Open `96X32_switch_message.ino` in Arduino IDE.
2. Install the DMD32_B library and make sure the `fonts/` directory is available in the sketch or libraries path.
3. Select the correct ESP32 board (e.g., "ESP32 Dev Module"), select proper Flash settings and COM port.
4. Compile and Upload.
5. Open Serial Monitor at 115200 baud to see debug messages.

Build & flash (PlatformIO)
--------------------------
Example `platformio.ini` snippet:
Place the sketch code under `src/` and fonts under `lib/` or `data/`, then run `pio run -t upload`.

Runtime behavior
----------------
- On boot the sketch initializes the DMD and displays company and version screens.
- A hardware timer is used to refresh the matrix (via `triggerScan()`).
- The attached switch (CHANGE interrupt) toggles between `display_open()` and `display_close()` and prints status to Serial.
- `display_open()` / `display_close()` draw different static graphics and text.

Troubleshooting
---------------
- If the display is blank: check power rails and common ground first.
- Verify the DMD library is compatible with your hardware protocol (PROTOCOL_QIANGLI is used in the sketch).
- If interrupts or timers conflict with other code, check other libraries using hardware timers.
- If the switch reads inverted logic, confirm it is wired to GND and pulled up by `INPUT_PULLUP`.

Customization ideas
-------------------
- Change text strings (Company, Device, Version).
- Add debounce logic if switch bounces cause multiple toggles.
- Implement animated transitions instead of static screens.
- Use Wi-Fi / OTA to update messages remotely (ESP32 feature).

License
-------
MIT License — see LICENSE file if included. Free to use and modify; attribute the original author if you redistribute.

Author & Version
----------------
- Author: Rousis Systems
- Device: Shwitch display
- Version: V.1.1

Contact / References
--------------------
- DMD32_B library repository / documentation (check the library source for wiring and API details)
- ESP32 Arduino core documentation
