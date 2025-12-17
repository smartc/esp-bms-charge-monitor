#ifndef CONFIG_BME_H
#define CONFIG_BME_H

#include "Debug.h"
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

#define BME_SCK 13
#define BME_MISO 12
#define BME_MOSI 11
#define BME_CS 10

Adafruit_BME280 bme; // Use I2C interface

void setupBME280() {
  if (!bme.begin(0x76)) { // 0x76 is the I2C address of BME280
    Debug::print("Could not find a valid BME280 sensor, check wiring!");
    while (1);
  }
}

double readTemperature() {
  double temp = bme.readTemperature();
  Debug::print("Temperature = " + String(temp));
  return temp;
}

double readPressure() {
  double pressure = bme.readPressure() / 100.0F;
  Debug::print("Pressure = " + String(pressure));
  return pressure;
}

#endif
