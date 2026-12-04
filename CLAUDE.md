# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Battery Management System (BMS) Charge Monitor for ESP32 that monitors solar panel charging systems. The device reads voltage and current data from sensors, publishes telemetry to an MQTT broker, and supports Over-The-Air (OTA) firmware updates.

## Hardware Configuration

This project supports multiple physical deployments (BMS-01, BMS-02) with different hardware configurations documented in `system_notes.txt`. Key hardware differences:
- **Voltage divider resistors** vary between deployments (R1/R2 values for panel and battery monitoring)
- **Shunt specifications** differ (20A vs 100A, both at 75mV)
- Panel max voltages range from 36.3V to 51.7V depending on configuration

## Architecture

### Core Components

**Main Loop Cycle** (BMS_Charge_Monitor.ino):
- **Sensor Reading** (every 5s): Accumulates current and voltage samples for averaging
- **Data Publishing** (every 30s): Computes averages and publishes to MQTT as JSON
- **Connection Management**: Monitors and recovers WiFi/MQTT connections
- **OTA Updates**: Handles firmware updates with watchdog management
- **Watchdog Timer**: 120-second hardware watchdog prevents system hangs

### Configuration Modules (config_*.h)

Each module is self-contained with its own hardware setup and utilities:

**config_storage.h** - Hardware Parameter Storage:
- Stores hardware calibration parameters in ESP32 NVS (Non-Volatile Storage)
- HardwareConfig structure holds all configurable parameters
- Functions: `loadConfig()`, `saveConfig()`, `setDefaultConfig()`, `resetConfig()`
- Configuration persists across reboots and firmware updates
- Default values match original hard-coded values for backward compatibility

**config_webserver.h** - Web Configuration Interface:
- HTTP server on port 80 for runtime parameter configuration
- No authentication required (configure on trusted network only)
- Allows configuration of shunt and voltage divider parameters without recompiling
- Configuration changes take effect immediately
- Functions: `setupWebServer()`, `handleWebServer()` (call in loop)

**config_ads.h** - ADS1115 ADC Management:
- 4-channel 16-bit ADC for high-precision voltage/current measurements
- Voltage divider compensation using values from hwConfig (loaded from storage)
- Shunt current calculation using configurable shunt parameters
- Key functions: `shuntCurrent()`, `inputVolts(chan)`, `shuntVoltage()`, `getVoltageDividerRatio(chan)`, `getShuntCoefficient()`
- Uses two gain settings: GAIN_SIXTEEN for shunt, GAIN_ONE for voltage channels
- Channels 2 and 3 use configurable voltage dividers (R0+R1 in series, R2 to ground)

**config_bme.h** - BME280 Environmental Sensor:
- Optional module (controlled by `#define BME`)
- Provides temperature and pressure readings
- I2C address: 0x76

**config_wifi.h** - WiFi Management:
- Uses WiFiManager library for zero-configuration setup
- Creates captive portal (10.0.50.1) when unable to connect
- Credentials stored in EEPROM for persistence
- Network name (NODENAME) used as AP name during setup
- Includes both ArduinoOTA (port 8266) and ElegantOTA (web-based on port 80)

**config_mqtt.h** - MQTT Telemetry:
- Publishes to two topics: processed data and raw ADC values
- JSON payload structure with Amps, Volts.0, Volts.1, Power, Temperature, Pressure
- Auto-reconnect with 3 retries on connection failure
- QoS 1 for reliable delivery

### Debug System

**Debug namespace** (Debug.h/Debug.cpp):
- Conditional compilation controlled by `#define DEBUG`
- Use `Debug::print()` and `Debug::println()` instead of Serial
- Automatically disabled in production by setting `DEBUG 0`

### Deployment Variants

**BMS_Charge_Monitor.ino** - Standard deployment with WiFi-first initialization
**BMS_Charge_Monitor-dragon.ino** - Alternative variant with sensors initialized before WiFi and includes MPU6050 gyro/accelerometer test code

## Building and Deployment

### Arduino IDE Setup
1. Install ESP32 board support in Arduino IDE
2. Install required libraries:
   - Adafruit ADS1X15
   - Adafruit BME280 (if using BME sensor)
   - Adafruit MPU6050 (for -dragon variant)
   - WiFiManager by tzapu
   - Adafruit MQTT Library
   - ArduinoJson
   - ArduinoOTA
   - ElegantOTA (for web-based firmware updates)

### Uploading Firmware
- **Initial upload**: Via USB serial connection
- **OTA Updates** - Two methods available:
  - **Web-based OTA** (recommended): Navigate to `http://<device-ip>/firmware` in a web browser
    - User-friendly interface with drag-and-drop or file selection
    - Shows upload progress and status
    - No additional software required - works from any device with a web browser
    - Integrated with the existing web server on port 80
  - **Arduino IDE OTA**: Use Arduino IDE's network port feature (port 8266)
    - Hostname and password both set to NODENAME value
    - Useful for direct uploads from Arduino IDE during development

### Configuration Steps

**Compile-Time Configuration** (requires firmware upload):
1. Update `config_mqtt.h` with MQTT broker IP, credentials, and topic names
2. Configure `config_wifi.h` NODENAME for the specific deployment (e.g., "BMS-BANK-01")
3. Enable/disable BME280 sensor with `#define BME` at top of .ino file
4. Enable/disable debug output with `#define DEBUG` at top of .ino file

**Runtime Configuration** (via web interface, preferred for hardware calibration):
1. Connect to device WiFi network or access device IP after first boot
2. Navigate to `http://<device-ip>/` in a web browser
3. Configure shunt parameters (current rating in Amps, voltage drop in mV)
4. Configure voltage divider resistors for Channel 2 (Battery Bank) and Channel 3 (Solar Panel)
   - R0: Series resistor before R1 (often 0 for BMS-02, 220k for BMS-01)
   - R1: Upper resistor of voltage divider (typically 470k)
   - R2: Lower resistor to ground (typically 47k)
5. Click "Save Configuration" - changes take effect immediately
6. Configuration persists across reboots and firmware updates

**Note**: Hardware calibration values from system_notes.txt should now be entered via the web interface instead of modifying config_ads.h

## Key Implementation Details

### Timing and Averaging
- Uses millisecond-based timing (`millis()`) to avoid blocking delays
- Averages 6 samples over 30 seconds before publishing (5s interval × 6 readings)
- Heartbeat publishing disabled by default (HEARTBEAT_INTERVAL = 0)

### Watchdog Management
- Watchdog initialized in setup() and reset every loop cycle
- Timeout set with `esp_task_wdt_reconfigure()` because the Arduino core starts the watchdog first (5 seconds)
- OTA progress callbacks feed the watchdog while an upload blocks the loop
- The loop task is unsubscribed while WiFiManager reconnects, since its portal can block indefinitely
- 120-second timeout provides safety net for network operations

### I2C Bus Configuration
- SDA: GPIO21, SCL: GPIO22 (ESP32 default pins)
- All I2C devices share the same bus (ADS1115, BME280, MPU6050)
- Bus initialized with `Wire.begin(SDA_PIN, SCL_PIN)` before device setup
- If the ADS1115 isn't detected at boot, sensor reads and publishing are skipped and the status page shows a warning; the library's conversion wait would otherwise hang the loop

### MQTT Payload Structure
Published data includes both processed and raw values for diagnostics:
- Processed: Averaged and scaled physical units
- Raw: ADC counts and intermediate calculations for calibration verification

### Web Configuration Interface
- Accessible at `http://<device-ip>/` after WiFi connection
- Displays current configuration values at top of page
- Form-based interface for updating all hardware parameters
- Changes saved to NVS (Non-Volatile Storage) and take effect immediately
- "Restart Device" button (POST `/restart`) saves energy totals, then reboots
- No authentication - should only be accessible on trusted networks
- Device continues normal MQTT operation while configuration page is open
- Configuration survives reboots and firmware updates

### WiFi Configuration Page
- Accessible at `http://<device-ip>/wifi`; lists nearby networks via a background scan (`/wifi-scan`)
- New credentials are tried for 15 seconds; on failure the device returns to the previous network and reports it on the page
- If neither network connects the device restarts, and WiFiManager opens its captive portal if the stored network is still unavailable

### Web-Based OTA Updates
- Accessible at `http://<device-ip>/firmware` after WiFi connection, framing ElegantOTA's `/update` page in the site layout
- Modern, user-friendly interface for uploading new firmware
- Drag-and-drop or file browser support for .bin files
- Real-time upload progress indicator
- Feeds the watchdog timer as data arrives to prevent timeouts
- Device automatically reboots after successful update
- Works from any device with a web browser (computer, tablet, phone)
- No additional software or IDE required for updates

## Common Modifications

**Hardware Calibration** (use web interface, no code changes needed):
1. Update voltage divider resistors via web UI at `http://<device-ip>/`
2. Modify shunt parameters for different current sensors via web UI
3. Use "Reset to Defaults" button to restore factory values

**Code Modifications** (requires recompiling and upload):
1. Adjust NODENAME in config_wifi.h for unique device identification
2. Change MQTT topics in config_mqtt.h if monitoring multiple systems
3. Tune SEND_INTERVAL and AVG_INTERVAL in .ino file for different sampling rates
4. Modify default values in config_storage.h `setDefaultConfig()` if needed
