# BMS Charge Monitor

Battery Management System (BMS) Charge Monitor for ESP32 that monitors solar panel charging systems. The device reads voltage and current data from sensors, publishes telemetry to an MQTT broker, provides a web-based configuration interface, and supports Over-The-Air (OTA) firmware updates.

## Features

- **Real-time Monitoring**: Tracks solar panel voltage, battery bank voltage, charging current, and power
- **State of Charge (SOC)**: Calculates and displays remaining battery capacity with auto-reset at full/empty conditions
- **MQTT Integration**: Publishes telemetry data as JSON to configurable MQTT topics
- **Home Assistant Autodiscovery**: Automatically registers sensors in Home Assistant
- **Web Interface**: Browser-based configuration and status monitoring
- **OTA Updates**: Update firmware via web browser or Arduino IDE without physical access
- **Environmental Monitoring**: Optional BME280 sensor support for temperature and pressure
- **Persistent Configuration**: Hardware parameters stored in ESP32 NVS (survives reboots and updates)
- **Watchdog Timer**: Automatic recovery from system hangs

## Hardware Requirements

- ESP32 development board
- ADS1115 16-bit ADC module (I2C)
- Current shunt resistor (e.g., 100A/75mV or 20A/75mV)
- Voltage divider resistors for panel and battery monitoring
- BME280 sensor (optional, for temperature/pressure)

### Pin Configuration

| Function | GPIO Pin |
|----------|----------|
| I2C SDA  | GPIO21   |
| I2C SCL  | GPIO22   |

### I2C Addresses

| Device   | Address |
|----------|---------|
| ADS1115  | 0x48    |
| BME280   | 0x76    |

## Software Dependencies

Install the following libraries via Arduino IDE Library Manager:

- **Adafruit ADS1X15** - ADC driver
- **Adafruit BME280** - Environmental sensor (if using BME)
- **Adafruit MQTT Library** - MQTT client
- **ArduinoJson** - JSON serialization
- **WiFiManager** (by tzapu) - WiFi configuration portal
- **ElegantOTA** - Web-based firmware updates
- **ArduinoOTA** - IDE-based firmware updates

## Installation

1. Clone this repository:
   ```bash
   git clone https://github.com/yourusername/BMS_Charge_Monitor.git
   ```

2. Open `BMS_Charge_Monitor.ino` in Arduino IDE

3. Install ESP32 board support if not already installed:
   - File > Preferences > Additional Board Manager URLs
   - Add: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
   - Tools > Board > Board Manager > Search "ESP32" > Install

4. Install required libraries (see Software Dependencies above)

5. Configure compile-time settings (see Configuration section)

6. Select your ESP32 board and upload

## Configuration

### Compile-Time Settings

Edit these files before uploading:

**config_wifi.h**
```cpp
#define NODENAME "BMS-BANK-01"  // Unique device identifier
```

**config_mqtt.h** (MQTT Credentials)

This file contains your MQTT broker credentials and is **not included in the repository** for security. You must create it from the template:

1. Copy `config_mqtt_template.h` to `config_mqtt.h`:
   ```bash
   cp config_mqtt_template.h config_mqtt.h
   ```

2. Edit `config_mqtt.h` with your MQTT broker settings:
   ```cpp
   #define MSQ_USERNAME  "your_username"       // Your MQTT username
   #define MSQ_KEY       "your_password"       // Your MQTT password
   #define MSQ_SERVER    "192.168.1.100"       // Your MQTT broker IP
   #define MSQ_PORT      1883                  // MQTT port (default: 1883)
   #define PUB_1         "home/power/solar1"   // Main data topic
   #define PUB_2         "home/power/solar1.raw"  // Raw ADC values
   ```

3. Save the file. `config_mqtt.h` is listed in `.gitignore` and will not be committed.

> **Security Note**: Never commit `config_mqtt.h` to version control. The template file `config_mqtt_template.h` contains placeholder values and is safe to commit.

**BMS_Charge_Monitor.ino** (top of file)
```cpp
#define DEBUG 1  // Enable serial debugging (0 to disable)
#define BME 1    // Enable BME280 sensor (comment out to disable)
```

### Runtime Settings (Web Interface)

After first boot, access the web interface at `http://<device-ip>/config` to configure:

- **Shunt Parameters**: Current rating (A) and voltage drop (mV)
- **Battery Capacity**: Total Ah capacity for SOC calculation
- **SOC Auto-Reset Thresholds**: Voltage/current thresholds for automatic 100%/0% reset
- **Voltage Divider Resistors**: R0, R1, R2 values for each measurement channel

## Usage

### First Boot

1. The device creates a WiFi access point named after NODENAME
2. Connect to this network and navigate to `10.0.50.1`
3. Configure your WiFi credentials
4. Device reboots and connects to your network

### Web Interface

| URL | Description |
|-----|-------------|
| `http://<ip>/` | Live status dashboard |
| `http://<ip>/config` | Hardware configuration |
| `http://<ip>/wifi` | WiFi network status, scan, and credentials |
| `http://<ip>/firmware` | Firmware update page |

### MQTT Data Format

Published to the main topic every 30 seconds:

```json
{
  "Amps": 5.2,
  "Volts.0": 36.5,
  "Volts.1": 13.8,
  "Power": 71.8,
  "WattHours": 150.5,
  "AmpHours": 250.0,
  "Capacity": 300.0,
  "SOC": 83.3,
  "Temperature": 25.5,
  "Pressure": 1013.2
}
```

### Home Assistant

Sensors are automatically discovered via MQTT. Entities created:

- `sensor.<nodename>_current` - Solar current (A)
- `sensor.<nodename>_panel_voltage` - Solar panel voltage (V)
- `sensor.<nodename>_battery_voltage` - Battery voltage (V)
- `sensor.<nodename>_power` - Solar power (W)
- `sensor.<nodename>_energy` - Net energy (Wh)
- `sensor.<nodename>_remaining_capacity` - Remaining capacity (Ah)
- `sensor.<nodename>_battery_capacity` - Total capacity (Ah)
- `sensor.<nodename>_state_of_charge` - SOC (%)
- `sensor.<nodename>_temperature` - Temperature (°C) *if BME enabled*
- `sensor.<nodename>_pressure` - Pressure (hPa) *if BME enabled*

### OTA Updates

**Web-based (recommended):**
1. Navigate to `http://<device-ip>/firmware`
2. Select compiled `.bin` file
3. Upload and wait for reboot

**Arduino IDE:**
1. Tools > Port > Select network port (shows device IP)
2. Upload as normal (password = NODENAME)

## State of Charge Logic

The SOC system tracks remaining battery capacity:

- **Full (100%)**: `AmpHours = Capacity` (e.g., 300 Ah)
- **Empty (0%)**: `AmpHours = 0`
- **SOC%**: `(AmpHours / Capacity) × 100`

Auto-reset triggers:
- **Full charge**: Voltage > threshold AND current < threshold for configured duration
- **Empty**: Voltage < threshold for configured duration

## Troubleshooting

| Issue | Solution |
|-------|----------|
| Can't find device on network | Check serial monitor for IP, or reconnect to setup AP |
| MQTT not connecting | Verify broker IP, credentials, and network connectivity |
| Incorrect voltage readings | Recalibrate voltage divider resistors via web interface |
| Incorrect current readings | Verify shunt parameters match your hardware |
| OTA upload fails | Ensure device is on same network, check password matches NODENAME |

## File Structure

```
BMS_Charge_Monitor/
├── BMS_Charge_Monitor.ino     # Main application
├── config_ads.h               # ADS1115 ADC configuration
├── config_bme.h               # BME280 sensor configuration
├── config_mqtt.h              # MQTT config (create from template, not in repo)
├── config_mqtt_template.h     # MQTT config template (copy to config_mqtt.h)
├── config_storage.h           # NVS configuration storage
├── config_webserver.h         # Web interface
├── config_wifi.h              # WiFi and OTA setup
├── Debug.h                    # Debug logging header
├── Debug.cpp                  # Debug logging implementation
├── CLAUDE.md                  # AI assistant instructions
├── README.md                  # This file
└── .gitignore                 # Git ignore rules
```

## License

This project is provided as-is for personal use. Feel free to modify and adapt for your own projects.

## Contributing

Contributions are welcome! Please open an issue or submit a pull request.
