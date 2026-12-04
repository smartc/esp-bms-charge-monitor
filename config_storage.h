#ifndef CONFIG_STORAGE_H
#define CONFIG_STORAGE_H

#include <Preferences.h>
#include "Debug.h"

Preferences preferences;

// Configuration structure for hardware parameters
struct HardwareConfig {
  // Shunt parameters
  float shunt_amps;
  float shunt_volts;

  // Voltage divider resistors for channel 2 (battery)
  float r0_ch2;
  float r1_ch2;
  float r2_ch2;

  // Voltage divider resistors for channel 3 (panel)
  float r0_ch3;
  float r1_ch3;
  float r2_ch3;

  // Battery bank capacity for state of charge calculation
  float battery_capacity;

  // SoC auto-reset thresholds for full charge detection
  float soc_full_voltage;    // Voltage threshold (V) - above this = charging complete
  float soc_full_current;    // Current threshold (A) - below this = charging complete
  uint16_t soc_full_delay;   // Hold time (seconds) before reset to 100%

  // SoC auto-reset thresholds for empty detection
  float soc_empty_voltage;   // Voltage threshold (V) - below this = empty
  uint16_t soc_empty_delay;  // Hold time (seconds) before reset to 0%

  // Battery cell count for voltage-based SoC estimation
  uint8_t battery_cells;     // Number of cells in series (e.g. 4 for 12V LFP, 6 for 12V lead-acid)

  // Battery chemistry, selects the voltage-to-SoC table
  uint8_t battery_chem;      // BATT_CHEM_LFP or BATT_CHEM_LEAD_ACID

  // Configuration validity flag
  bool is_configured;
};

// Energy accumulation structure
struct EnergyAccumulator {
  double wattHours;
  double ampHours;
  unsigned long lastUpdateMillis;
};

#define BATT_CHEM_LFP        0
#define BATT_CHEM_LEAD_ACID  1

HardwareConfig hwConfig;
EnergyAccumulator energyAccum;

// Default values (from current code)
void setDefaultConfig() {
  hwConfig.shunt_amps = 100.0;
  hwConfig.shunt_volts = 75.0;

  // Channel 2 defaults (battery)
  hwConfig.r0_ch2 = 0.0;
  hwConfig.r1_ch2 = 470000.0;
  hwConfig.r2_ch2 = 47000.0;

  // Channel 3 defaults (panel)
  hwConfig.r0_ch3 = 0.0;
  hwConfig.r1_ch3 = 470000.0;
  hwConfig.r2_ch3 = 47000.0;

  // Battery capacity default (Ah)
  hwConfig.battery_capacity = 100.0;

  // SoC auto-reset defaults for full charge (100%)
  hwConfig.soc_full_voltage = 14.2;   // Volts
  hwConfig.soc_full_current = 2.5;    // Amps
  hwConfig.soc_full_delay = 120;      // 2 minutes in seconds

  // SoC auto-reset defaults for empty (0%)
  hwConfig.soc_empty_voltage = 11.0;  // Volts
  hwConfig.soc_empty_delay = 300;     // 5 minutes in seconds

  // Battery cell count default (4S for 12V LFP)
  hwConfig.battery_cells = 4;
  hwConfig.battery_chem = BATT_CHEM_LFP;

  hwConfig.is_configured = false;
}

const char* batteryChemName() {
  return hwConfig.battery_chem == BATT_CHEM_LEAD_ACID ? "Lead-Acid" : "LFP";
}

// Load configuration from NVS
bool loadConfig() {
  preferences.begin("bms-config", false);

  hwConfig.is_configured = preferences.getBool("configured", false);

  if (!hwConfig.is_configured) {
    Debug::println("No saved configuration found, using defaults");
    preferences.end();
    setDefaultConfig();
    return false;
  }

  hwConfig.shunt_amps = preferences.getFloat("shunt_amps", 100.0);
  hwConfig.shunt_volts = preferences.getFloat("shunt_volts", 75.0);

  hwConfig.r0_ch2 = preferences.getFloat("r0_ch2", 0.0);
  hwConfig.r1_ch2 = preferences.getFloat("r1_ch2", 470000.0);
  hwConfig.r2_ch2 = preferences.getFloat("r2_ch2", 47000.0);

  hwConfig.r0_ch3 = preferences.getFloat("r0_ch3", 0.0);
  hwConfig.r1_ch3 = preferences.getFloat("r1_ch3", 470000.0);
  hwConfig.r2_ch3 = preferences.getFloat("r2_ch3", 47000.0);

  hwConfig.battery_capacity = preferences.getFloat("batt_cap", 100.0);

  hwConfig.soc_full_voltage = preferences.getFloat("soc_full_v", 14.2);
  hwConfig.soc_full_current = preferences.getFloat("soc_full_i", 2.5);
  hwConfig.soc_full_delay = preferences.getUShort("soc_full_t", 120);

  hwConfig.soc_empty_voltage = preferences.getFloat("soc_empty_v", 11.0);
  hwConfig.soc_empty_delay = preferences.getUShort("soc_empty_t", 300);

  hwConfig.battery_cells = preferences.getUChar("batt_cells", 4);
  hwConfig.battery_chem = preferences.getUChar("batt_chem", BATT_CHEM_LFP);

  preferences.end();

  Debug::println("Configuration loaded from storage");
  Debug::println("Shunt: " + String(hwConfig.shunt_amps) + "A @ " + String(hwConfig.shunt_volts) + "mV");
  Debug::println("CH2 (Battery): R0=" + String(hwConfig.r0_ch2/1000) + "k, R1=" + String(hwConfig.r1_ch2/1000) + "k, R2=" + String(hwConfig.r2_ch2/1000) + "k");
  Debug::println("CH3 (Panel): R0=" + String(hwConfig.r0_ch3/1000) + "k, R1=" + String(hwConfig.r1_ch3/1000) + "k, R2=" + String(hwConfig.r2_ch3/1000) + "k");
  Debug::println("Battery Capacity: " + String(hwConfig.battery_capacity) + " Ah, " + String(hwConfig.battery_cells) + "S " + batteryChemName());
  Debug::println("SoC Full Reset: " + String(hwConfig.soc_full_voltage) + "V, <" + String(hwConfig.soc_full_current) + "A, " + String(hwConfig.soc_full_delay) + "s");
  Debug::println("SoC Empty Reset: <" + String(hwConfig.soc_empty_voltage) + "V, " + String(hwConfig.soc_empty_delay) + "s");

  return true;
}

// Save configuration to NVS
bool saveConfig() {
  preferences.begin("bms-config", false);

  preferences.putBool("configured", true);
  preferences.putFloat("shunt_amps", hwConfig.shunt_amps);
  preferences.putFloat("shunt_volts", hwConfig.shunt_volts);

  preferences.putFloat("r0_ch2", hwConfig.r0_ch2);
  preferences.putFloat("r1_ch2", hwConfig.r1_ch2);
  preferences.putFloat("r2_ch2", hwConfig.r2_ch2);

  preferences.putFloat("r0_ch3", hwConfig.r0_ch3);
  preferences.putFloat("r1_ch3", hwConfig.r1_ch3);
  preferences.putFloat("r2_ch3", hwConfig.r2_ch3);

  preferences.putFloat("batt_cap", hwConfig.battery_capacity);

  preferences.putFloat("soc_full_v", hwConfig.soc_full_voltage);
  preferences.putFloat("soc_full_i", hwConfig.soc_full_current);
  preferences.putUShort("soc_full_t", hwConfig.soc_full_delay);

  preferences.putFloat("soc_empty_v", hwConfig.soc_empty_voltage);
  preferences.putUShort("soc_empty_t", hwConfig.soc_empty_delay);

  preferences.putUChar("batt_cells", hwConfig.battery_cells);
  preferences.putUChar("batt_chem", hwConfig.battery_chem);

  preferences.end();

  Debug::println("Configuration saved to storage");
  return true;
}

// Reset to factory defaults
void resetConfig() {
  preferences.begin("bms-config", false);
  preferences.clear();
  preferences.end();

  setDefaultConfig();
  Debug::println("Configuration reset to defaults");
}

// Initialize energy accumulator to zero
void initEnergyAccum() {
  energyAccum.wattHours = 0.0;
  energyAccum.ampHours = 0.0;
  energyAccum.lastUpdateMillis = millis();
}

// Load energy accumulator from NVS
bool loadEnergyAccum() {
  preferences.begin("bms-energy", false);

  energyAccum.wattHours = preferences.getDouble("wattHours", 0.0);
  energyAccum.ampHours = preferences.getDouble("ampHours", 0.0);
  energyAccum.lastUpdateMillis = millis();

  preferences.end();

  Debug::println("Energy accumulator loaded from storage");
  Debug::println("Watt-hours: " + String(energyAccum.wattHours, 3) + " Wh");
  Debug::println("Amp-hours: " + String(energyAccum.ampHours, 3) + " Ah");

  return true;
}

// Save energy accumulator to NVS
bool saveEnergyAccum() {
  preferences.begin("bms-energy", false);

  preferences.putDouble("wattHours", energyAccum.wattHours);
  preferences.putDouble("ampHours", energyAccum.ampHours);

  preferences.end();

  Debug::println("Energy accumulator saved to storage");
  return true;
}

// Reset energy accumulator to full capacity (100% SOC)
void resetEnergyAccum() {
  preferences.begin("bms-energy", false);
  preferences.clear();
  preferences.end();

  energyAccum.wattHours = 0.0;
  energyAccum.ampHours = hwConfig.battery_capacity;  // Full capacity = 100% SOC
  energyAccum.lastUpdateMillis = millis();
  saveEnergyAccum();
  Debug::println("Energy accumulator reset to full capacity");
}

// LFP per-cell voltage to SoC lookup table (voltage descending)
// Based on typical LiFePO4 discharge curve at rest
struct VoltSocPoint {
  float voltage;  // Per-cell voltage
  float soc;      // State of charge (0-100)
};

const VoltSocPoint lfpSocTable[] = {
  {3.65, 100.0},
  {3.40,  99.0},
  {3.35,  90.0},
  {3.33,  80.0},
  {3.30,  70.0},
  {3.28,  60.0},
  {3.25,  50.0},
  {3.22,  40.0},
  {3.20,  30.0},
  {3.15,  20.0},
  {3.10,  14.0},
  {3.00,   9.0},
  {2.80,   5.0},
  {2.50,   0.0}
};
const int lfpSocTableSize = sizeof(lfpSocTable) / sizeof(lfpSocTable[0]);

// Lead-acid per-cell resting voltage to SoC (12V battery / 6 cells, voltage descending)
// Based on typical flooded/AGM open-circuit voltage at 25C
const VoltSocPoint leadAcidSocTable[] = {
  {2.122, 100.0},
  {2.103,  90.0},
  {2.083,  80.0},
  {2.062,  70.0},
  {2.040,  60.0},
  {2.017,  50.0},
  {1.993,  40.0},
  {1.968,  30.0},
  {1.943,  20.0},
  {1.918,  10.0},
  {1.885,   0.0}
};
const int leadAcidSocTableSize = sizeof(leadAcidSocTable) / sizeof(leadAcidSocTable[0]);

// Estimate SoC from battery voltage using the lookup table for the configured chemistry
// Returns SoC as percentage (0-100)
float estimateSocFromVoltage(float batteryVoltage) {
  if (hwConfig.battery_cells == 0) return -1.0;

  const VoltSocPoint* table = lfpSocTable;
  int tableSize = lfpSocTableSize;
  if (hwConfig.battery_chem == BATT_CHEM_LEAD_ACID) {
    table = leadAcidSocTable;
    tableSize = leadAcidSocTableSize;
  }

  float cellVoltage = batteryVoltage / hwConfig.battery_cells;

  // Above table max
  if (cellVoltage >= table[0].voltage) return 100.0;
  // Below table min
  if (cellVoltage <= table[tableSize - 1].voltage) return 0.0;

  // Linear interpolation between table points
  for (int i = 0; i < tableSize - 1; i++) {
    if (cellVoltage <= table[i].voltage && cellVoltage >= table[i + 1].voltage) {
      float vRange = table[i].voltage - table[i + 1].voltage;
      float sRange = table[i].soc - table[i + 1].soc;
      float ratio = (cellVoltage - table[i + 1].voltage) / vRange;
      return table[i + 1].soc + (ratio * sRange);
    }
  }
  return 0.0;
}

// Set SoC to a specific percentage (0-100)
void setSocPercent(float percent) {
  if (percent < 0.0) percent = 0.0;
  if (percent > 100.0) percent = 100.0;
  energyAccum.ampHours = hwConfig.battery_capacity * (percent / 100.0);
  energyAccum.wattHours = 0.0;
  saveEnergyAccum();
  Debug::println("SoC manually set to " + String(percent, 1) + "%");
}

#endif
