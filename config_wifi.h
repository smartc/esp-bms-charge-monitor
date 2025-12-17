/*
 * WiFi Configuration
 *
 */

//#include <ESP8266WiFi.h>
//#include <ESP8266WiFiMulti.h>   // Enable pre-defined list of Access Points
#include "Debug.h"
#include <WiFiUdp.h>            // Needed for Arduino OTA updates
#include <ArduinoOTA.h>         // Enables firmware updates Over-The-Air
#include <WiFiManager.h>        //https://github.com/tzapu/WiFiManager WiFi Configuration Magic
#include <ElegantOTA.h>         // Web-based OTA firmware updates

#define WIFI_TIMEOUT  120000              // Attempt to connect to predefined AP's for this long
#define OTA_PORT      8266                // Port number for OTA updates
#define NODENAME      "BMS-BANK-01"      // Used as Network Name when connecting to wifi

/*
// Define list of default Access Points here:
char APS[][25] = {
  "YOUR_SSID"
};

char PWS[][30] = {
  "YOUR_WIFI_PASSWORD"
};
*/

/*
 * **********************************************************************************************************
 * WiFi Connection Management
 *
 * See TODO list re WiFi Manager for cases where we don't have pre-defined Access Point 
 *
 * ********************************************************************************************************** 
 */

bool connectWiFi() {
  
  WiFiManager wifiManager;

  // Uncomment and run it once, if you want to erase all the stored information 
  //wifiManager.resetSettings();

  wifiManager.setDebugOutput(false); // this will print debug info to Serial if true

  //set custom ip for portal
  wifiManager.setAPStaticIPConfig(IPAddress(10,0,50,1), IPAddress(10,0,50,1), IPAddress(255,255,255,0));

  // fetches ssid and pass from eeprom and tries to connect
  // if it does not connect it starts an access point with the specified name
  // and goes into a blocking loop awaiting configuration
  wifiManager.autoConnect(NODENAME);

  // if you get here you have connected to the WiFi
  Debug::println("Connected to WiFi");

  // Report status on successful connect
  if (WiFi.status() == WL_CONNECTED) {
    Debug::println("Access Point: " + WiFi.SSID());
    return true;
  } else {
    Debug::println("Failed to connect to WiFi.");
    return false;
  }
}
