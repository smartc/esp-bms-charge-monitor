// Debug namespace
#define DEBUG 1

//#define BME 1   // BMS-BANK-02 has no BME280

#include "Debug.h"
#include "config_storage.h"
#include "config_ads.h"

#ifdef BME
#include "config_bme.h"
#endif

#include "config_wifi.h"
#include "config_mqtt.h"
#include "config_webserver.h"

#include <esp_task_wdt.h>
esp_task_wdt_config_t wdtConfig = {
    .timeout_ms = 120 * 1000,  // Convert seconds to milliseconds
    .idle_core_mask = 0b01,    // Also watch core 0's idle task (the core's default)
    .trigger_panic = true      // Reset the device on timeout
};


uint32_t  lastSend;
uint32_t  lastRead;
uint32_t  lastHeartbeat;
uint32_t  lastEnergySave;

#define SEND_INTERVAL       30000
#define AVG_INTERVAL        5000
#define HEARTBEAT_INTERVAL  0
#define ENERGY_SAVE_INTERVAL 300000  // Save energy totals every 5 minutes

#define SDA_PIN 21  // GPIO21 for ESP32
#define SCL_PIN 22  // GPIO22 for ESP32

static float ampsTotal = 0.0;
static float v0Total = 0.0;
static float v1Total = 0.0;
static int   avgCount = 0;

// Global variables for current readings (for web status page)
double currentAmps = 0.0;
double currentV0 = 0.0;  // Solar Panel voltage
double currentV1 = 0.0;  // Battery voltage
double currentPower = 0.0;
double currentTemp = 0.0;
double currentPressure = 0.0;

// The ADS1115 library waits forever for a chip that isn't there, so reads are skipped without one
bool adsFound = false;

// SoC auto-reset state tracking
unsigned long socFullConditionStart = 0;   // When full charge condition started (0 = not met)
unsigned long socEmptyConditionStart = 0;  // When empty condition started (0 = not met)

double roundVal(double in, int dec = 2) {
  double roundBy = pow(10,dec);
  double out = round(roundBy * in) / roundBy;
  return out;
}

void setup() {
  Serial.begin(115200);
  delay(10);


  Serial.println("Serial port started...");
  Debug::println("Debugging started...");

  // Load hardware configuration from storage
  setDefaultConfig();  // Set defaults first
  loadConfig();        // Then load from storage (if available)

  // Load energy accumulator from storage
  loadEnergyAccum();

  while (! connectWiFi() ) {
    delay( WIFI_TIMEOUT );
    Debug::println("Connecting to WiFi...");
  }

  Debug::println("Connected to WiFi!");

  // Start web server for configuration
  setupWebServer();

  // Initialize ElegantOTA for web-based firmware updates
  ElegantOTA.begin(&server);    // Start ElegantOTA on the existing web server

  // ElegantOTA callbacks for watchdog management
  ElegantOTA.onStart([]() {
    Debug::println("ElegantOTA: Starting firmware update...");
    delay(100);  // Give system time to clean up
  });

  // The upload blocks the main loop, so feed the watchdog as data arrives
  ElegantOTA.onProgress([](size_t current, size_t final) {
    esp_task_wdt_reset();
  });

  ElegantOTA.onEnd([](bool success) {
    if (success) {
      saveEnergyAccum();  // ElegantOTA reboots shortly after this
      Debug::println("ElegantOTA: Update successful! Rebooting...");
    } else {
      Debug::println("ElegantOTA: Update failed!");
    }
  });

  Wire.begin(SDA_PIN, SCL_PIN);
  adsFound = ads.begin();
  if (!adsFound) {
    Debug::println("Unable to connect to ADS device");
  } else {
    Debug::println("Connected to ADS1115");
  }

#ifdef BME
  if (!bme.begin(0x76)) {
       Debug::println("Unable to connect to BME device");
  } else {
    Debug::println("Connected to BME device");
  } 
#endif

  ArduinoOTA.setPort(OTA_PORT);
  ArduinoOTA.setHostname(NODENAME);
  ArduinoOTA.setPassword(NODENAME);

  Debug::println("ArduinoOTA configured - Host: " + String(NODENAME) + ", Port: " + String(OTA_PORT));

  ArduinoOTA.onStart([]() {
    String type;
    if (ArduinoOTA.getCommand() == U_FLASH) {
      type = "sketch";
    } else { // U_FS
      type = "filesystem";
    }
    Debug::println("Start updating " + type);
  });

  ArduinoOTA.onEnd([]() {
    Debug::println("\nEnd");
    esp_task_wdt_reset();
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    esp_task_wdt_reset();
    Debug::print("Progress: ");
    Debug::print(String(progress / (total / 100)));
    Debug::println("%");
  });

  ArduinoOTA.onError([](ota_error_t error) {
    String errMsg = "OTA Error[" + String(error) + "]: ";
    if (error == OTA_AUTH_ERROR) {
      errMsg += "Auth Failed - check password matches: " + String(NODENAME);
    } else if (error == OTA_BEGIN_ERROR) {
      errMsg += "Begin Failed - not enough space?";
    } else if (error == OTA_CONNECT_ERROR) {
      errMsg += "Connect Failed";
    } else if (error == OTA_RECEIVE_ERROR) {
      errMsg += "Receive Failed";
    } else if (error == OTA_END_ERROR) {
      errMsg += "End Failed";
    }
    Debug::println(errMsg);
  });

  ArduinoOTA.begin();

  // Start a watchdog to reboot the system if it hangs for some reason
  // The Arduino core has already started it with a 5 second timeout, so reconfigure rather than init
  esp_task_wdt_reconfigure(&wdtConfig);
  esp_task_wdt_add(NULL);                         // Add watchdog to the current task (loop task)

  // Connect to MQTT and setup Home Assistant autodiscovery
  MQTT_connect();
  setupHomeAssistantDiscovery();

  lastSend = millis() - SEND_INTERVAL;
  lastRead = millis() - AVG_INTERVAL;
  lastHeartbeat = millis() - HEARTBEAT_INTERVAL;
  lastEnergySave = millis();
}

void loop() {

  // Check whether wifi has disconnected, re-attempt connection if not connected:
  if (WiFi.status() != WL_CONNECTED) {
    Debug::println("Lost WiFi connection. Trying to reconnect...");
    esp_task_wdt_delete(NULL);  // The configuration portal can legitimately block for a long time
    connectWiFi();
    esp_task_wdt_add(NULL);
  }

  // Handle web server requests (also handles ElegantOTA):
  handleWebServer();
  ElegantOTA.loop();

  // Handle OTA updates (Arduino IDE OTA):
  static unsigned long lastOtaDebug = 0;
  if (millis() - lastOtaDebug > 30000) {
    Debug::println("OTA ready at " + WiFi.localIP().toString() + ", RSSI: " + String(WiFi.RSSI()) + " dBm");
    lastOtaDebug = millis();
  }
  ArduinoOTA.handle();

  // Connect to MQTT broker:
  MQTT_connect();
  //Debug::println("Loop - Connected to MQTT!");

  if ((HEARTBEAT_INTERVAL > 0) && (millis() - lastHeartbeat >= HEARTBEAT_INTERVAL)) {
      heartbeat.publish( "connected" );
      lastHeartbeat = millis();
  }

  if ( adsFound && millis() - lastRead >= AVG_INTERVAL) {
    ampsTotal += shuntCurrent();
    v0Total += inputVolts(3);
    v1Total += inputVolts(2);
    avgCount++;
    lastRead = millis();
    Debug::println("Reading values...");
  }

  if ( adsFound && millis() - lastSend  >= SEND_INTERVAL ) {
    double solarAmps = roundVal(ampsTotal/( (double)avgCount ));
    double v0 = roundVal(v0Total / (double)avgCount );
    double v1 = roundVal(v1Total / (double)avgCount );
    double p0 = roundVal(solarAmps * v1, 1);

    // Store current values for web status page
    currentAmps = solarAmps;
    currentV0 = v0;
    currentV1 = v1;
    currentPower = p0;

    // Accumulate energy (watt-hours and amp-hours)
    unsigned long currentMillis = millis();
    double timeElapsedHours = (currentMillis - energyAccum.lastUpdateMillis) / 3600000.0;
    energyAccum.wattHours += p0 * timeElapsedHours;
    energyAccum.ampHours += solarAmps * timeElapsedHours;
    energyAccum.lastUpdateMillis = currentMillis;

    // Cap ampHours at battery capacity (prevent exceeding 100% SoC)
    if (energyAccum.ampHours > hwConfig.battery_capacity) {
      energyAccum.ampHours = hwConfig.battery_capacity;
    }
    if (energyAccum.ampHours < 0.0) {
      energyAccum.ampHours = 0.0;
    }

    // SoC auto-reset: Full charge detection (100%)
    // Condition: voltage > threshold AND current < threshold
    if (v1 > hwConfig.soc_full_voltage && solarAmps < hwConfig.soc_full_current) {
      if (socFullConditionStart == 0) {
        socFullConditionStart = currentMillis;
        Debug::println("SoC full charge condition started");
      } else if ((currentMillis - socFullConditionStart) >= (hwConfig.soc_full_delay * 1000UL)) {
        // Condition held for required time - reset to 100% (full capacity)
        energyAccum.ampHours = hwConfig.battery_capacity;
        energyAccum.wattHours = 0.0;
        saveEnergyAccum();
        socFullConditionStart = 0;
        Debug::println("SoC auto-reset: Full charge detected - reset to 100%");
      }
    } else {
      if (socFullConditionStart != 0) {
        Debug::println("SoC full charge condition interrupted");
      }
      socFullConditionStart = 0;
    }

    // SoC auto-reset: Empty detection (0%)
    // Condition: voltage < threshold
    if (v1 < hwConfig.soc_empty_voltage) {
      if (socEmptyConditionStart == 0) {
        socEmptyConditionStart = currentMillis;
        Debug::println("SoC empty condition started");
      } else if ((currentMillis - socEmptyConditionStart) >= (hwConfig.soc_empty_delay * 1000UL)) {
        // Condition held for required time - reset to 0% (empty)
        energyAccum.ampHours = 0.0;
        energyAccum.wattHours = 0.0;
        saveEnergyAccum();
        socEmptyConditionStart = 0;
        Debug::println("SoC auto-reset: Empty detected - reset to 0%");
      }
    } else {
      if (socEmptyConditionStart != 0) {
        Debug::println("SoC empty condition interrupted");
      }
      socEmptyConditionStart = 0;
    }

#ifdef BME
    double T = roundVal(readTemperature());
    double P = roundVal(readPressure());
    currentTemp = T;
    currentPressure = P;
#endif

    int16_t sRaw = shuntRaw();
    float vRaw = shuntVoltage();
    float cRaw = shuntCurrent();
      
    ampsTotal = 0.0;
    avgCount = 0;
    v0Total = 0.0;
    v1Total = 0.0;

    char msg[255];
    DynamicJsonDocument power_data(255);

    char raw[255];
    DynamicJsonDocument raw_data(255);

    power_data["Amps"] = solarAmps;
    power_data["Volts.0"] = v0;
    power_data["Volts.1"] = v1;
    power_data["Power"] = p0;
    power_data["WattHours"] = roundVal(energyAccum.wattHours, 2);
    power_data["AmpHours"] = roundVal(energyAccum.ampHours, 2);
    power_data["Capacity"] = roundVal(hwConfig.battery_capacity, 1);

    // State of Charge: ampHours represents remaining capacity (full = capacity, empty = 0)
    float soc = 100.0;
    if (hwConfig.battery_capacity > 0) {
      soc = (energyAccum.ampHours / hwConfig.battery_capacity) * 100.0;
      if (soc > 100.0) soc = 100.0;
      if (soc < 0.0) soc = 0.0;
    }
    power_data["SOC"] = roundVal(soc, 1);

#ifdef BME
    power_data["Temperature"] = T;
    power_data["Pressure"] = P;
#endif

    raw_data["V0"] = voltsRaw(3);
    raw_data["V0.v"] = inputVolts(3);
    raw_data["V1"] = voltsRaw(2);
    raw_data["V1.v"] = inputVolts(2);

    raw_data["Shunt"] = sRaw;
    raw_data["Shunt.v"] = vRaw;
    raw_data["Shunt.i"] = cRaw;
    
    serializeJson(power_data, msg);
    if (solarData.publish(msg, true)) {
      lastPublishTime = millis(); // Track successful publish
    }

    serializeJson(raw_data, raw);
    solarRaw.publish(raw, true);

    Debug::println("Publishing data to MQTT...");

    lastSend = millis();
  }

  // Periodically save energy accumulator to NVS
  if (millis() - lastEnergySave >= ENERGY_SAVE_INTERVAL) {
    saveEnergyAccum();
    lastEnergySave = millis();
  }

  esp_task_wdt_reset(); // Reset watchdog
  yield();  // Allow background tasks (OTA, WiFi) to process
}