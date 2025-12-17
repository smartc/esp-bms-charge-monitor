/*
 * MQTT Configuration Template
 * ===========================
 *
 * SETUP INSTRUCTIONS:
 * 1. Copy this file to 'config_mqtt.h' in the same directory
 * 2. Replace all placeholder values with your actual MQTT broker settings
 * 3. Save the file
 * 4. config_mqtt.h is ignored by git to protect your credentials
 *
 * DO NOT commit config_mqtt.h to version control!
 * DO NOT put real credentials in this template file!
 */

#ifndef CONFIG_MQTT_H
#define CONFIG_MQTT_H

#include "Debug.h"
#define MQTT_MAX_PACKET_SIZE 512

#include <Adafruit_MQTT.h>
#include <Adafruit_MQTT_Client.h>
#include <ArduinoJson.h>

// =============================================================================
// MQTT BROKER CONFIGURATION - UPDATE THESE VALUES
// =============================================================================

#define MSQ_USERNAME      "your_mqtt_username"    // MQTT broker username
#define MSQ_KEY           "your_mqtt_password"    // MQTT broker password
#define MSQ_SERVER        "192.168.1.100"         // MQTT broker IP address
#define MSQ_PORT          1883                    // MQTT broker port (default: 1883)

// =============================================================================
// MQTT TOPICS - UPDATE THESE FOR YOUR SETUP
// =============================================================================

#define PUB_1         "home/power/solar1"         // Main telemetry data topic
#define PUB_2         "home/power/solar1.raw"     // Raw ADC values topic
#define SUB_1         "home/power/solar1.calibration"  // Calibration subscription (reserved)
#define HEARTBEAT     "heartbeat/bms1"            // Heartbeat topic

// =============================================================================
// DO NOT MODIFY BELOW THIS LINE
// =============================================================================

WiFiClient client;
Adafruit_MQTT_Client mqtt(&client, MSQ_SERVER, MSQ_PORT, MSQ_USERNAME, MSQ_KEY);

Adafruit_MQTT_Publish   solarData = Adafruit_MQTT_Publish(&mqtt, PUB_1, 1);
Adafruit_MQTT_Publish   solarRaw = Adafruit_MQTT_Publish(&mqtt, PUB_2, 1);
Adafruit_MQTT_Subscribe voltageCal = Adafruit_MQTT_Subscribe(&mqtt, SUB_1);
Adafruit_MQTT_Publish   heartbeat = Adafruit_MQTT_Publish(&mqtt, HEARTBEAT, 1);

// Track last successful publish time
unsigned long lastPublishTime = 0;


void MQTT_connect() {
  int8_t ret;

  if (mqtt.connected()) {
    return;
  }

  Debug::println("MQTT Broker: " + String(MSQ_SERVER));
  Debug::println("Connecting to MQTT... ");

  uint8_t retries = 3;
  while ((ret = mqtt.connect()) != 0) {
       Debug::println(mqtt.connectErrorString(ret));
       Debug::println("Retrying MQTT connection in 5 seconds...");
       mqtt.disconnect();
       delay(5000);
       retries--;
       if (retries == 0) {
         Debug::println("Failed to connect to MQTT server after 3 retries. Entering infinite loop.");
         while (1);
       }
  }
  Debug::println("MQTT Connected!");
}

// Helper function to publish Home Assistant discovery config
void publishHADiscovery(const char* component, const char* objectId, const char* name,
                       const char* deviceClass, const char* unitOfMeasurement,
                       const char* valueTemplate, const char* icon = nullptr) {
  char topic[128];
  snprintf(topic, sizeof(topic), "homeassistant/%s/%s/%s/config", component, NODENAME, objectId);

  DynamicJsonDocument doc(1024);

  // Sensor configuration
  doc["name"] = name;
  doc["state_topic"] = PUB_1;
  doc["value_template"] = valueTemplate;
  doc["unique_id"] = String(NODENAME) + "_" + objectId;

  if (deviceClass != nullptr && strlen(deviceClass) > 0) {
    doc["device_class"] = deviceClass;
  }

  if (unitOfMeasurement != nullptr && strlen(unitOfMeasurement) > 0) {
    doc["unit_of_measurement"] = unitOfMeasurement;
  }

  if (icon != nullptr && strlen(icon) > 0) {
    doc["icon"] = icon;
  }

  // Device information
  JsonObject device = doc.createNestedObject("device");
  device["identifiers"][0] = NODENAME;
  device["name"] = String(NODENAME) + " BMS Monitor";
  device["model"] = "ESP32 BMS Charge Monitor";
  device["manufacturer"] = "DIY";
  device["sw_version"] = "4.0";

  char payload[1024];
  serializeJson(doc, payload);

  Adafruit_MQTT_Publish discovery(&mqtt, topic, 1);
  if (discovery.publish(payload, true)) {
    Debug::println("Published HA discovery for: " + String(name));
  } else {
    Debug::println("Failed to publish HA discovery for: " + String(name));
  }

  delay(100); // Small delay between discovery messages
}

// Publish all Home Assistant autodiscovery configurations
void setupHomeAssistantDiscovery() {
  if (!mqtt.connected()) {
    Debug::println("MQTT not connected, skipping HA discovery");
    return;
  }

  Debug::println("Publishing Home Assistant autodiscovery configs...");

  // Current sensor
  publishHADiscovery("sensor", "current", "Solar Current", "current", "A",
                    "{{ value_json.Amps }}", "mdi:current-dc");

  // Solar Panel Voltage (Volts.0)
  publishHADiscovery("sensor", "panel_voltage", "Solar Panel Voltage", "voltage", "V",
                    "{{ value_json['Volts.0'] }}", "mdi:solar-panel");

  // Battery Bank Voltage (Volts.1)
  publishHADiscovery("sensor", "battery_voltage", "Battery Voltage", "voltage", "V",
                    "{{ value_json['Volts.1'] }}", "mdi:battery");

  // Power sensor
  publishHADiscovery("sensor", "power", "Solar Power", "power", "W",
                    "{{ value_json.Power }}", "mdi:flash");

  // Energy sensor (Watt-hours)
  publishHADiscovery("sensor", "energy", "Net Energy", "energy", "Wh",
                    "{{ value_json.WattHours }}", "mdi:lightning-bolt");

  // Remaining Capacity sensor (Amp-hours)
  publishHADiscovery("sensor", "remaining_capacity", "Remaining Capacity", "", "Ah",
                    "{{ value_json.AmpHours }}", "mdi:battery-charging");

  // Battery Capacity sensor (Amp-hours)
  publishHADiscovery("sensor", "battery_capacity", "Battery Capacity", "", "Ah",
                    "{{ value_json.Capacity }}", "mdi:battery");

  // State of Charge sensor (percentage)
  publishHADiscovery("sensor", "state_of_charge", "State of Charge", "battery", "%",
                    "{{ value_json.SOC }}", "mdi:battery-heart-variant");

#ifdef BME
  // Temperature sensor
  publishHADiscovery("sensor", "temperature", "BMS Temperature", "temperature", "°C",
                    "{{ value_json.Temperature }}", "mdi:thermometer");

  // Pressure sensor
  publishHADiscovery("sensor", "pressure", "BMS Pressure", "pressure", "hPa",
                    "{{ value_json.Pressure }}", "mdi:gauge");
#endif

  Debug::println("Home Assistant autodiscovery complete!");
}

#endif
