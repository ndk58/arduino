# Arduino Projects Collection

A personal collection of Arduino and ESP8266 experiments focused on automotive integration, environmental monitoring, and embedded prototyping.

This repository contains small, self-contained projects built with C++ and the Arduino ecosystem. The projects demonstrate how to interface with Wi-Fi, MQTT, OLED displays, and CAN bus hardware for real-world DIY automation.

## Repository structure

- `Weather_station/` — ESP8266-based weather station that fetches forecast data from OpenWeatherMap, displays it on an SSD1306 OLED screen, and publishes metrics over MQTT.
- `e46_bluetooth/` — BMW E46 Bluetooth hands-free interface implemented via CAN bus and Arduino digital outputs to emulate steering-wheel button presses.
- `Sandbox/` — quick experimentation and test code for button simulation and hardware control patterns.
- `resources/` — supporting assets and reference materials for the projects.

## Featured projects

### Weather station

Location: `Weather_station/`

This project turns an ESP8266 into a compact weather monitor. It:

- connects to WiFi
- retrieves weather forecast data from OpenWeatherMap
- parses JSON responses
- displays current and later conditions on a 128x64 OLED display
- drives status LEDs for weather categories such as clear, rain, snow, and clouds
- publishes temperature and weather information to MQTT topics
- supports OTA updates via ArduinoOTA

Typical hardware components:

- ESP8266 board
- SSD1306 OLED display
- status LEDs
- WiFi network access

Important: update WiFi credentials, MQTT broker settings, and API key before deploying this project in a real environment.

### BMW E46 Bluetooth interface

Location: `e46_bluetooth/`

This project is designed to integrate a Bluetooth audio receiver with a BMW E46 head unit by simulating steering wheel button presses over a custom hardware interface.

It uses:

- Arduino-based control logic
- MCP2515 CAN bus controller
- custom button emulation for mode, play, next, and previous commands
- decoded CAN messages from the vehicle bus to trigger Bluetooth actions

This is a prototype and hardware-hacking project intended for personal experimentation and automotive integration.

### Sandbox

Location: `Sandbox/`

A small test area for button-press simulation and low-level Arduino experimentation. It is useful for validating control sequences before applying them to larger projects.

## Hardware and libraries

The code is written in C++ for the Arduino ecosystem and depends on libraries such as:

- ESP8266WiFi
- ArduinoOTA
- ArduinoJson
- PubSubClient
- Adafruit_GFX
- Adafruit_SSD1306
- MCP_CAN_lib
- SPI
- Wire

## Getting started

### Prerequisites

- Arduino IDE or VS Code with PlatformIO
- Relevant board packages:
  - ESP8266 for the weather station
  - Arduino-compatible board for the E46 project
- Required Arduino libraries installed via the Library Manager

### Basic workflow

1. Open the project folder in Arduino IDE.
2. Install any missing dependencies.
3. Update the configuration values in the source code, especially:
   - WiFi SSID and password
   - MQTT broker address and credentials
   - OpenWeatherMap API key
   - CAN bus pin mappings and board-specific settings
4. Compile and upload the sketch to the target board.
5. Monitor serial output for debugging and validation.

## Notes

- This repository is intended for personal/experimental use.
- Some sketches include hardcoded credentials and local network settings. These should be replaced before use on another device or network.
- The projects are intentionally compact and focused on proof-of-concept functionality rather than production-ready software.

## License

This repository does not currently declare an explicit license. If you intend to reuse or distribute any of these files, confirm the licensing status before doing so.

## Status

Experimental / hobbyist embedded projects for learning, testing, and custom hardware interfacing.
