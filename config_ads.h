#include "Debug.h"
#include <Wire.h>
#include <Adafruit_ADS1X15.h>
#include "config_storage.h"

Adafruit_ADS1115 ads;

// Note: Voltage divider calculation uses configurable values from hwConfig
// For channels 2 and 3: R0 and R1 are in series before measurement, R2 to ground
// Vin = Vmeasured * (R0 + R1 + R2) / R2

const float   k_ads_16      =   4.096 / 16 / 32768;
const float   k_ads_1       =   4.096 / 32768;

// Calculate shunt coefficient from stored config
float getShuntCoefficient() {
  return hwConfig.shunt_amps / hwConfig.shunt_volts * 1000;
}

// Calculate voltage divider ratio for a channel
float getVoltageDividerRatio(int chan) {
  if (chan == 2) {
    // Channel 2: Battery bank
    float total = hwConfig.r0_ch2 + hwConfig.r1_ch2 + hwConfig.r2_ch2;
    return total / hwConfig.r2_ch2;
  } else if (chan == 3) {
    // Channel 3: Solar panel
    float total = hwConfig.r0_ch3 + hwConfig.r1_ch3 + hwConfig.r2_ch3;
    return total / hwConfig.r2_ch3;
  } else {
    // Channels 0 and 1: Direct measurement (no divider)
    return 1.0;
  }
}   

int16_t shuntRaw() {
  ads.setGain(GAIN_SIXTEEN);
  int16_t adu = ads.readADC_Differential_0_1();
  Debug::println("shuntRaw: " + String(adu));
  return adu;
}

float shuntVoltage() {
  ads.setGain(GAIN_SIXTEEN);
  float volts = shuntRaw() * k_ads_16;
  Debug::println("shuntVoltage: " + String(volts));
  return volts;
}

float shuntCurrent() {
  float amps = shuntRaw() * k_ads_16 * getShuntCoefficient();
  Debug::println("shuntCurrent: " + String(amps));
  return amps;
}

int16_t voltsRaw(int chan) {
  ads.setGain(GAIN_ONE);
  int16_t adu = ads.readADC_SingleEnded(chan);

  Debug::println("voltsRaw (channel " + String(chan) + "): " + String(adu));
  return adu;
}

float inputVolts(int chan) {
  float volts = voltsRaw(chan) * k_ads_1 * getVoltageDividerRatio(chan);
  Debug::println("inputVolts (channel " + String(chan) + "): " + String(volts));
  return volts;
}
