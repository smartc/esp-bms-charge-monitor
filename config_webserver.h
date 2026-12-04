#ifndef CONFIG_WEBSERVER_H
#define CONFIG_WEBSERVER_H

#include <WebServer.h>
#include "Debug.h"
#include "config_storage.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include <esp_wifi.h>
#include <esp_task_wdt.h>

WebServer server(80);

// External declarations for sensor values from main .ino
extern double currentAmps;
extern double currentV0;
extern double currentV1;
extern double currentPower;
extern double currentTemp;
extern double currentPressure;
extern bool adsFound;

// External declarations from config_mqtt.h
extern Adafruit_MQTT_Client mqtt;
extern unsigned long lastPublishTime;

// External declarations from config_storage.h
extern EnergyAccumulator energyAccum;

// HTML page with CSS styling
const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>BMS Configuration</title><style>body{font-family:Arial,sans-serif;max-width:800px;margin:0 auto;padding:20px;background:#f5f5f5}.c{background:#fff;border-radius:8px;padding:20px;box-shadow:0 2px 4px rgba(0,0,0,.1);margin-bottom:20px}h1{color:#333;border-bottom:2px solid #4CAF50;padding-bottom:10px}h2{color:#555;margin-top:20px}.f{margin-bottom:15px}label{display:block;margin-bottom:5px;color:#666;font-weight:bold}input[type=number]{width:100%;padding:8px;border:1px solid #ddd;border-radius:4px;box-sizing:border-box;font-size:14px}.rg{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-bottom:20px}button{background:#4CAF50;color:#fff;padding:12px 24px;border:none;border-radius:4px;cursor:pointer;font-size:16px;margin-right:10px}button:hover{background:#45a049}.rb{background:#f44336}.rb:hover{background:#da190b}.cv{background:#e8f5e9;padding:15px;border-radius:4px;margin-bottom:20px}.vd{margin:5px 0;color:#2e7d32}.info{background:#fff3cd;border-left:4px solid #ffc107;padding:10px;margin:15px 0;color:#856404}.nt{font-size:12px;color:#999;font-style:italic}.n{background:#333;padding:10px;margin:-20px -20px 20px;border-radius:8px 8px 0 0}.n a{color:#fff;text-decoration:none;padding:8px 16px;margin:0 5px;border-radius:4px;display:inline-block}.n a:hover{background:#555}.n a.a{background:#4CAF50}.it{width:100%;border-collapse:collapse;margin:10px 0}.it td{padding:8px;border-bottom:1px solid #eee}.it td:first-child{font-weight:bold;color:#666;width:40%}</style></head><body><div class="c"><div class="n"><a href="/">Status</a><a href="/config" class="a">Configuration</a><a href="/wifi">WiFi</a><a href="/firmware">Firmware Update</a></div><h1>BMS Charge Monitor Configuration</h1><div class="info"><strong>Note:</strong> Device will continue normal operation while configuring. Changes take effect immediately after saving.</div><div class="cv"><h3 style="margin-top:0">Current Configuration</h3><div class="vd">Shunt: %SHUNT_AMPS%A @ %SHUNT_VOLTS%mV</div><div class="vd">Battery Capacity: %BATT_CAP% Ah (%BATT_CELLS%S %BATT_CHEM%)</div><div class="vd">Full Charge Reset: >%SOC_FULL_V%V AND <%SOC_FULL_I%A for %SOC_FULL_T%s</div><div class="vd">Empty Reset: <%SOC_EMPTY_V%V for %SOC_EMPTY_T%s</div><div class="vd">Channel 2 (Battery): R0=%R0_CH2%Ω, R1=%R1_CH2%Ω, R2=%R2_CH2%Ω</div><div class="vd">Channel 3 (Panel): R0=%R0_CH3%Ω, R1=%R1_CH3%Ω, R2=%R2_CH3%Ω</div></div><form action="/save" method="POST"><h2>Shunt Resistor Configuration</h2><div class="f"><label for="shunt_amps">Shunt Current Rating (A):</label><input type="number" id="shunt_amps" name="shunt_amps" step="0.1" value="%SHUNT_AMPS%" required></div><div class="f"><label for="shunt_volts">Shunt Voltage Drop (mV):</label><input type="number" id="shunt_volts" name="shunt_volts" step="0.1" value="%SHUNT_VOLTS%" required></div><h2>Battery Bank Configuration</h2><div class="rg"><div class="f"><label for="batt_cap">Battery Capacity (Ah):</label><input type="number" id="batt_cap" name="batt_cap" step="0.1" value="%BATT_CAP%" required></div><div class="f"><label for="batt_cells">Cells in Series:</label><input type="number" id="batt_cells" name="batt_cells" step="1" min="1" max="16" value="%BATT_CELLS%" required></div><div class="f"><label for="batt_chem">Chemistry:</label><select id="batt_chem" name="batt_chem" onchange="chemDefaults(this.value)" style="width:100%;padding:8px;border:1px solid #ddd;border-radius:4px;box-sizing:border-box;font-size:14px"><option value="0"%CHEM_SEL_0%>LiFePO4 (LFP)</option><option value="1"%CHEM_SEL_1%>Lead-Acid</option></select></div></div><p class="nt">Capacity is used for SoC calculation. Cell count and chemistry are used for voltage-based SoC estimation (12V = 4 cells LFP or 6 cells lead-acid). Changing the chemistry fills in typical cell count and reset thresholds below; review them, then save.</p><script>function chemDefaults(c){var d=c=="1"?{batt_cells:6,soc_full_v:14.2,soc_full_i:2.0,soc_empty_v:11.8}:{batt_cells:4,soc_full_v:14.2,soc_full_i:2.5,soc_empty_v:11.0};for(var k in d)document.getElementById(k).value=d[k];}</script><h2>SoC Auto-Reset: Full Charge (100%)</h2><p class="nt">When battery voltage is above threshold AND current is below threshold for the specified time, reset to 100% SoC</p><div class="rg"><div class="f"><label for="soc_full_v">Voltage > (V):</label><input type="number" id="soc_full_v" name="soc_full_v" step="0.1" value="%SOC_FULL_V%" required></div><div class="f"><label for="soc_full_i">Current < (A):</label><input type="number" id="soc_full_i" name="soc_full_i" step="0.1" value="%SOC_FULL_I%" required></div><div class="f"><label for="soc_full_t">Hold Time (s):</label><input type="number" id="soc_full_t" name="soc_full_t" step="1" value="%SOC_FULL_T%" required></div></div><h2>SoC Auto-Reset: Empty (0%)</h2><p class="nt">When battery voltage is below threshold for the specified time, reset to 0% SoC</p><div class="rg"><div class="f"><label for="soc_empty_v">Voltage < (V):</label><input type="number" id="soc_empty_v" name="soc_empty_v" step="0.1" value="%SOC_EMPTY_V%" required></div><div class="f"><label for="soc_empty_t">Hold Time (s):</label><input type="number" id="soc_empty_t" name="soc_empty_t" step="1" value="%SOC_EMPTY_T%" required></div><div class="f"></div></div><h2>Channel 2: Battery Bank Voltage Divider</h2><p class="nt">R0 and R1 are in series before measurement point, R2 connects to ground</p><div class="rg"><div class="f"><label for="r0_ch2">R0 (Ω):</label><input type="number" id="r0_ch2" name="r0_ch2" step="1" value="%R0_CH2%" required></div><div class="f"><label for="r1_ch2">R1 (Ω):</label><input type="number" id="r1_ch2" name="r1_ch2" step="1" value="%R1_CH2%" required></div><div class="f"><label for="r2_ch2">R2 (Ω):</label><input type="number" id="r2_ch2" name="r2_ch2" step="1" value="%R2_CH2%" required></div></div><h2>Channel 3: Solar Panel Voltage Divider</h2><p class="nt">R0 and R1 are in series before measurement point, R2 connects to ground</p><div class="rg"><div class="f"><label for="r0_ch3">R0 (Ω):</label><input type="number" id="r0_ch3" name="r0_ch3" step="1" value="%R0_CH3%" required></div><div class="f"><label for="r1_ch3">R1 (Ω):</label><input type="number" id="r1_ch3" name="r1_ch3" step="1" value="%R1_CH3%" required></div><div class="f"><label for="r2_ch3">R2 (Ω):</label><input type="number" id="r2_ch3" name="r2_ch3" step="1" value="%R2_CH3%" required></div></div><button type="submit">Save Configuration</button><button type="button" class="rb" onclick="if(confirm('Reset to factory defaults?')) window.location='/reset'">Reset to Defaults</button></form><hr style="margin:30px 0"><h2>Device</h2><p class="nt">Restarts the controller. Energy totals are saved first; monitoring resumes after a few seconds.</p><form action="/restart" method="POST"><button type="submit" class="rb" onclick="return confirm('Restart the device now?')">Restart Device</button></form></div></body></html>
)rawliteral";

const char SAVE_SUCCESS[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Configuration Saved</title><style>body{font-family:Arial,sans-serif;max-width:600px;margin:50px auto;padding:20px;text-align:center}.s{background:#4CAF50;color:#fff;padding:20px;border-radius:8px;margin-bottom:20px}a{display:inline-block;background:#2196F3;color:#fff;padding:10px 20px;text-decoration:none;border-radius:4px;margin:5px}</style></head><body><div class="s"><h1>Configuration Saved!</h1><p>Your settings have been stored and are now active.</p></div><a href="/config">Return to Configuration</a><a href="/">View Status</a></body></html>
)rawliteral";

const char STATUS_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta http-equiv="refresh" content="30"><title>BMS Status</title><style>body{font-family:Arial,sans-serif;max-width:900px;margin:0 auto;padding:20px;background:#f5f5f5}.c{background:#fff;border-radius:8px;padding:20px;box-shadow:0 2px 4px rgba(0,0,0,.1);margin-bottom:20px}h1{color:#333;border-bottom:2px solid #4CAF50;padding-bottom:10px;margin-top:0}h2{color:#555;margin-top:20px;border-bottom:1px solid #ddd;padding-bottom:5px}.n{background:#333;padding:10px;margin:-20px -20px 20px;border-radius:8px 8px 0 0}.n a{color:#fff;text-decoration:none;padding:8px 16px;margin:0 5px;border-radius:4px;display:inline-block}.n a:hover{background:#555}.n a.a{background:#4CAF50}.g{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:15px;margin:20px 0}.s{background:linear-gradient(135deg,#667eea 0%,#764ba2 100%);color:#fff;padding:20px;border-radius:8px;box-shadow:0 4px 6px rgba(0,0,0,.1)}.s.v{background:linear-gradient(135deg,#f093fb 0%,#f5576c 100%)}.s.i{background:linear-gradient(135deg,#4facfe 0%,#00f2fe 100%)}.s.p{background:linear-gradient(135deg,#43e97b 0%,#38f9d7 100%)}.s.t{background:linear-gradient(135deg,#fa709a 0%,#fee140 100%)}.s.e{background:linear-gradient(135deg,#fdcb6e 0%,#e17055 100%)}.l{font-size:14px;opacity:.9;margin-bottom:5px}.v{font-size:32px;font-weight:bold;margin:10px 0}.u{font-size:18px;opacity:.8}.it{width:100%;border-collapse:collapse;margin:10px 0}.it td{padding:8px;border-bottom:1px solid #eee}.it td:first-child{font-weight:bold;color:#666;width:40%}.b{display:inline-block;padding:4px 12px;border-radius:12px;font-size:12px;font-weight:bold}.bc{background:#4CAF50;color:#fff}.bd{background:#f44336;color:#fff}.r{text-align:center;color:#999;font-size:12px;margin-top:20px}.eb{background:#ff9800;color:#fff;padding:10px 20px;border:none;border-radius:4px;cursor:pointer;font-size:14px;margin-top:10px}.eb:hover{background:#e68900}.eh{display:flex;justify-content:space-between;align-items:center}.er{flex-grow:1}</style></head><body><div class="c"><div class="n"><a href="/" class="a">Status</a><a href="/config">Configuration</a><a href="/wifi">WiFi</a><a href="/firmware">Firmware Update</a></div><h1>BMS Charge Monitor Status</h1>%SENSOR_WARNING%<h2>Sensor Readings</h2><div class="g"><div class="s i"><div class="l">Solar Current</div><div class="v">%AMPS%<span class="u">A</span></div></div><div class="s v"><div class="l">Solar Panel Voltage</div><div class="v">%V0%<span class="u">V</span></div></div><div class="s v"><div class="l">Battery Voltage</div><div class="v">%V1%<span class="u">V</span></div></div><div class="s p"><div class="l">Solar Power</div><div class="v">%POWER%<span class="u">W</span></div></div>%BME_SENSORS%</div><h2 class="eh"><span class="er">Energy Totals</span><button class="eb" onclick="if(confirm('Reset energy counters to full capacity?')) window.location='/reset-energy'">Reset to Full</button></h2><div class="g"><div class="s e"><div class="l">Net Energy</div><div class="v">%WH%<span class="u">Wh</span></div></div><div class="s e"><div class="l">Remaining Capacity</div><div class="v">%AH%<span class="u">Ah</span></div></div><div class="s e"><div class="l">Battery Capacity</div><div class="v">%CAP%<span class="u">Ah</span></div></div><div class="s e"><div class="l">State of Charge</div><div class="v">%SOC%<span class="u">%</span></div></div></div><h2>SoC Recalibration</h2><div class="info"><strong>Note:</strong> %SOC_NOTE% Voltage-based estimation is approximate and works best when the battery has been resting (no charge/discharge) for 15+ minutes.</div><div class="g"><div class="s e"><div class="l">Voltage-Based Estimate</div><div class="v">%SOC_EST%<span class="u">%</span></div><div class="l">(%CELL_V% V/cell x %CELLS% cells)</div></div></div><div style="margin:15px 0;display:flex;gap:10px;flex-wrap:wrap;align-items:end"><form action="/apply-soc-estimate" method="POST" style="display:inline"><button class="eb" onclick="return confirm('Apply voltage-based SoC estimate of %SOC_EST%%?')">Apply Voltage Estimate</button></form><form action="/set-soc" method="POST" style="display:inline-flex;gap:8px;align-items:end"><div><label style="font-size:12px;color:#666">Manual SoC %</label><input type="number" name="soc_pct" step="0.1" min="0" max="100" style="width:80px;padding:8px;border:1px solid #ddd;border-radius:4px" required></div><button class="eb" style="background:#2196F3" onclick="return confirm('Override SoC with the entered value?')">Apply Manual SoC</button></form></div><h2>Network Information</h2><table class="it"><tr><td>Device Name</td><td>%NODENAME%</td></tr><tr><td>IP Address</td><td>%IP_ADDRESS%</td></tr><tr><td>WiFi Network</td><td>%SSID%</td></tr><tr><td>WiFi Signal</td><td>%RSSI% dBm</td></tr><tr><td>MAC Address</td><td>%MAC%</td></tr></table><h2>MQTT Status</h2><table class="it"><tr><td>Connection Status</td><td><span class="b %MQTT_STATUS_CLASS%">%MQTT_STATUS%</span></td></tr><tr><td>MQTT Broker</td><td>%MQTT_SERVER%</td></tr><tr><td>Last Publication</td><td>%LAST_PUBLISH%</td></tr></table><div class="r">Page auto-refreshes every 30 seconds</div></div></body></html>
)rawliteral";

const char WIFI_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>BMS WiFi</title><style>body{font-family:Arial,sans-serif;max-width:800px;margin:0 auto;padding:20px;background:#f5f5f5}.c{background:#fff;border-radius:8px;padding:20px;box-shadow:0 2px 4px rgba(0,0,0,.1);margin-bottom:20px}h1{color:#333;border-bottom:2px solid #4CAF50;padding-bottom:10px}h2{color:#555;margin-top:20px}.f{margin-bottom:15px}label{display:block;margin-bottom:5px;color:#666;font-weight:bold}input[type=number]{width:100%;padding:8px;border:1px solid #ddd;border-radius:4px;box-sizing:border-box;font-size:14px}.rg{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-bottom:20px}button{background:#4CAF50;color:#fff;padding:12px 24px;border:none;border-radius:4px;cursor:pointer;font-size:16px;margin-right:10px}button:hover{background:#45a049}.rb{background:#f44336}.rb:hover{background:#da190b}.cv{background:#e8f5e9;padding:15px;border-radius:4px;margin-bottom:20px}.vd{margin:5px 0;color:#2e7d32}.info{background:#fff3cd;border-left:4px solid #ffc107;padding:10px;margin:15px 0;color:#856404}.nt{font-size:12px;color:#999;font-style:italic}.n{background:#333;padding:10px;margin:-20px -20px 20px;border-radius:8px 8px 0 0}.n a{color:#fff;text-decoration:none;padding:8px 16px;margin:0 5px;border-radius:4px;display:inline-block}.n a:hover{background:#555}.n a.a{background:#4CAF50}.it{width:100%;border-collapse:collapse;margin:10px 0}.it td{padding:8px;border-bottom:1px solid #eee}.it td:first-child{font-weight:bold;color:#666;width:40%}</style><style>input[type=text],input[type=password]{width:100%;padding:8px;border:1px solid #ddd;border-radius:4px;box-sizing:border-box;font-size:14px}.w{display:flex;justify-content:space-between;width:100%;box-sizing:border-box;background:#fff;color:#333;border:1px solid #ddd;margin:0 0 5px;padding:10px;font-size:14px}.w:hover{background:#e8f5e9}</style></head><body><div class="c"><div class="n"><a href="/">Status</a><a href="/config">Configuration</a><a href="/wifi" class="a">WiFi</a><a href="/firmware">Firmware Update</a></div><h1>WiFi Configuration</h1>%WIFI_NOTICE%<table class="it" style="margin-bottom:15px"><tr><td>Current Network</td><td>%WIFI_SSID%</td></tr><tr><td>Signal Strength</td><td>%WIFI_RSSI% dBm</td></tr><tr><td>IP Address</td><td>%WIFI_IP%</td></tr></table><h2>Nearby Networks</h2><div id="nets"><p class="nt">Scanning...</p></div><button type="button" onclick="scan()">Scan Again</button><h2>Change Network</h2><div class="info"><strong>Note:</strong> The device will disconnect and try the new network for 15 seconds. If that fails it returns to the current network. If neither network is available it restarts, and if it still cannot connect it starts a captive portal (AP: %WIFI_NODENAME%) at 10.0.50.1 for reconfiguration.</div><form action="/save-wifi" method="POST"><div class="f"><label for="wifi_ssid">New WiFi SSID:</label><input type="text" id="wifi_ssid" name="wifi_ssid" maxlength="32" required></div><div class="f"><label for="wifi_pass">New WiFi Password:</label><input type="password" id="wifi_pass" name="wifi_pass" minlength="8" maxlength="63"></div><button type="submit" style="background:#ff9800" onclick="return confirm('Change WiFi network? The device will disconnect and reconnect.')">Save WiFi Credentials</button></form></div><script>
var nets=document.getElementById('nets'),timer;
function msg(t){nets.innerHTML='';var p=document.createElement('p');p.className='nt';p.textContent=t;nets.appendChild(p);}
function show(list){nets.innerHTML='';if(!list.length){msg('No networks found');return;}list.forEach(function(n){var b=document.createElement('button');b.type='button';b.className='w';var a=document.createElement('span');a.textContent=n.ssid;var r=document.createElement('span');r.textContent=n.rssi+' dBm'+(n.open?' (open)':'');b.appendChild(a);b.appendChild(r);b.onclick=function(){document.getElementById('wifi_ssid').value=n.ssid;document.getElementById('wifi_pass').focus();};nets.appendChild(b);});}
function poll(){fetch('/wifi-scan').then(function(r){return r.json();}).then(function(d){if(d.scanning){timer=setTimeout(poll,1500);}else{show(d.networks);}}).catch(function(){msg('Scan failed');});}
function scan(){clearTimeout(timer);msg('Scanning...');poll();}
scan();
</script></body></html>
)rawliteral";

const char FIRMWARE_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>BMS Firmware Update</title><style>body{font-family:Arial,sans-serif;max-width:800px;margin:0 auto;padding:20px;background:#f5f5f5}.c{background:#fff;border-radius:8px;padding:20px;box-shadow:0 2px 4px rgba(0,0,0,.1);margin-bottom:20px}h1{color:#333;border-bottom:2px solid #4CAF50;padding-bottom:10px}h2{color:#555;margin-top:20px}.f{margin-bottom:15px}label{display:block;margin-bottom:5px;color:#666;font-weight:bold}input[type=number]{width:100%;padding:8px;border:1px solid #ddd;border-radius:4px;box-sizing:border-box;font-size:14px}.rg{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-bottom:20px}button{background:#4CAF50;color:#fff;padding:12px 24px;border:none;border-radius:4px;cursor:pointer;font-size:16px;margin-right:10px}button:hover{background:#45a049}.rb{background:#f44336}.rb:hover{background:#da190b}.cv{background:#e8f5e9;padding:15px;border-radius:4px;margin-bottom:20px}.vd{margin:5px 0;color:#2e7d32}.info{background:#fff3cd;border-left:4px solid #ffc107;padding:10px;margin:15px 0;color:#856404}.nt{font-size:12px;color:#999;font-style:italic}.n{background:#333;padding:10px;margin:-20px -20px 20px;border-radius:8px 8px 0 0}.n a{color:#fff;text-decoration:none;padding:8px 16px;margin:0 5px;border-radius:4px;display:inline-block}.n a:hover{background:#555}.n a.a{background:#4CAF50}.it{width:100%;border-collapse:collapse;margin:10px 0}.it td{padding:8px;border-bottom:1px solid #eee}.it td:first-child{font-weight:bold;color:#666;width:40%}</style></head><body><div class="c"><div class="n"><a href="/">Status</a><a href="/config">Configuration</a><a href="/wifi">WiFi</a><a href="/firmware" class="a">Firmware Update</a></div><h1>Firmware Update</h1><div class="vd">Version: %FIRMWARE_VERSION%</div><p class="nt">Upload the compiled BMS_Charge_Monitor.ino.bin. The device restarts when the upload finishes.</p><script>
try { localStorage.setItem('theme', 'light'); } catch (e) {}
function otaLoaded() {
  var f = document.getElementById('ota');
  try {
    var doc = f.contentDocument;
    doc.documentElement.classList.remove('dark');
    var st = doc.createElement('style');
    st.textContent = 'html,body,body>div{background:transparent!important}';
    doc.head.appendChild(st);
  } catch (e) {}
}
setInterval(function () {
  var f = document.getElementById('ota');
  try {
    var h = f.contentDocument.documentElement.scrollHeight;
    if (h > 100 && Math.abs(h - f.offsetHeight) > 4) f.style.height = h + 'px';
  } catch (e) {}
}, 500);
</script><iframe id="ota" src="/update" title="Firmware upload" style="width:100%;height:520px;border:0;background:transparent;display:block" onload="otaLoaded()"></iframe></div></body></html>
)rawliteral";

// Result of the last WiFi change, shown on the WiFi page
String wifiNotice = "";

// Escape text (e.g. SSIDs) for insertion into HTML
String htmlEscape(String text) {
  text.replace("&", "&amp;");
  text.replace("<", "&lt;");
  text.replace(">", "&gt;");
  text.replace("\"", "&quot;");
  text.replace("'", "&#39;");
  return text;
}

// Helper function to format time elapsed
String formatTimeSince(unsigned long lastTime) {
  if (lastTime == 0) {
    return "Never";
  }

  unsigned long seconds = (millis() - lastTime) / 1000;

  if (seconds < 60) {
    return String(seconds) + " seconds ago";
  } else if (seconds < 3600) {
    return String(seconds / 60) + " minutes ago";
  } else if (seconds < 86400) {
    return String(seconds / 3600) + " hours ago";
  } else {
    return String(seconds / 86400) + " days ago";
  }
}

// Replace placeholders with actual values for status page
String processStatusHTML() {
  String html = String(STATUS_PAGE);

  html.replace("%SENSOR_WARNING%", adsFound ? "" : "<div style=\"background:#fdecea;border-left:4px solid #f44336;padding:10px;margin:15px 0;color:#b71c1c\"><strong>ADS1115 not detected.</strong> Sensor readings and MQTT publishing are paused. Check the wiring and restart the device.</div>");

  // Sensor values
  html.replace("%AMPS%", String(currentAmps, 2));
  html.replace("%V0%", String(currentV0, 2));
  html.replace("%V1%", String(currentV1, 2));
  html.replace("%POWER%", String(currentPower, 1));

  // Energy totals
  html.replace("%WH%", String(energyAccum.wattHours, 2));
  html.replace("%AH%", String(energyAccum.ampHours, 2));
  html.replace("%CAP%", String(hwConfig.battery_capacity, 1));

  // State of Charge calculation
  // ampHours represents remaining capacity (full = capacity, empty = 0)
  float soc = 100.0;
  if (hwConfig.battery_capacity > 0) {
    soc = (energyAccum.ampHours / hwConfig.battery_capacity) * 100.0;
    if (soc > 100.0) soc = 100.0;
    if (soc < 0.0) soc = 0.0;
  }
  html.replace("%SOC%", String(soc, 1));

  // Voltage-based SoC estimate
  float socEstimate = estimateSocFromVoltage(currentV1);
  html.replace("%SOC_EST%", String(socEstimate, 1));
  float cellV = (hwConfig.battery_cells > 0) ? currentV1 / hwConfig.battery_cells : 0.0;
  html.replace("%CELL_V%", String(cellV, 3));
  html.replace("%CELLS%", String(hwConfig.battery_cells));
  html.replace("%SOC_NOTE%", hwConfig.battery_chem == BATT_CHEM_LEAD_ACID
    ? "Lead-acid voltage reads high while charging and low under load."
    : "LFP batteries have a very flat voltage curve.");

  // BME sensor cards (if enabled)
#ifdef BME
  String bmeSensors = "<div class=\"s t\"><div class=\"l\">Temperature</div><div class=\"v\">" + String(currentTemp, 1) +
                     "<span class=\"u\">°C</span></div></div><div class=\"s t\"><div class=\"l\">Pressure</div><div class=\"v\">" +
                     String(currentPressure, 1) + "<span class=\"u\">hPa</span></div></div>";
  html.replace("%BME_SENSORS%", bmeSensors);
#else
  html.replace("%BME_SENSORS%", "");
#endif

  // Network information
  html.replace("%NODENAME%", String(NODENAME));
  html.replace("%IP_ADDRESS%", WiFi.localIP().toString());
  html.replace("%SSID%", htmlEscape(WiFi.SSID()));
  html.replace("%RSSI%", String(WiFi.RSSI()));
  html.replace("%MAC%", WiFi.macAddress());

  // MQTT status
  bool mqttConnected = mqtt.connected();
  html.replace("%MQTT_STATUS%", mqttConnected ? "Connected" : "Disconnected");
  html.replace("%MQTT_STATUS_CLASS%", mqttConnected ? "bc" : "bd");
  html.replace("%MQTT_SERVER%", String(MSQ_SERVER));
  html.replace("%LAST_PUBLISH%", formatTimeSince(lastPublishTime));

  return html;
}

// Replace placeholders with actual values for config page
String processConfigHTML() {
  String html = String(HTML_PAGE);

  html.replace("%SHUNT_AMPS%", String(hwConfig.shunt_amps, 1));
  html.replace("%SHUNT_VOLTS%", String(hwConfig.shunt_volts, 1));
  html.replace("%BATT_CAP%", String(hwConfig.battery_capacity, 1));
  html.replace("%BATT_CELLS%", String(hwConfig.battery_cells));
  html.replace("%BATT_CHEM%", batteryChemName());
  html.replace("%CHEM_SEL_0%", hwConfig.battery_chem == BATT_CHEM_LEAD_ACID ? "" : " selected");
  html.replace("%CHEM_SEL_1%", hwConfig.battery_chem == BATT_CHEM_LEAD_ACID ? " selected" : "");

  html.replace("%SOC_FULL_V%", String(hwConfig.soc_full_voltage, 1));
  html.replace("%SOC_FULL_I%", String(hwConfig.soc_full_current, 1));
  html.replace("%SOC_FULL_T%", String(hwConfig.soc_full_delay));
  html.replace("%SOC_EMPTY_V%", String(hwConfig.soc_empty_voltage, 1));
  html.replace("%SOC_EMPTY_T%", String(hwConfig.soc_empty_delay));

  html.replace("%R0_CH2%", String(hwConfig.r0_ch2, 0));
  html.replace("%R1_CH2%", String(hwConfig.r1_ch2, 0));
  html.replace("%R2_CH2%", String(hwConfig.r2_ch2, 0));

  html.replace("%R0_CH3%", String(hwConfig.r0_ch3, 0));
  html.replace("%R1_CH3%", String(hwConfig.r1_ch3, 0));
  html.replace("%R2_CH3%", String(hwConfig.r2_ch3, 0));

  return html;
}

// Replace placeholders with actual values for WiFi page
String processWifiHTML() {
  String html = String(WIFI_PAGE);

  html.replace("%WIFI_NODENAME%", String(NODENAME));
  html.replace("%WIFI_RSSI%", String(WiFi.RSSI()));
  html.replace("%WIFI_IP%", WiFi.localIP().toString());
  html.replace("%WIFI_SSID%", htmlEscape(WiFi.SSID()));
  html.replace("%WIFI_NOTICE%", wifiNotice.length() ? "<div class=\"cv\"><div class=\"vd\">" + wifiNotice + "</div></div>" : "");

  return html;
}

// Handle root page request (status page)
void handleRoot() {
  server.send(200, "text/html", processStatusHTML());
}

// Handle config page request
void handleConfig() {
  server.send(200, "text/html", processConfigHTML());
}

// Handle form submission
void handleSave() {
  if (server.method() == HTTP_POST) {
    // Parse form data
    hwConfig.shunt_amps = server.arg("shunt_amps").toFloat();
    hwConfig.shunt_volts = server.arg("shunt_volts").toFloat();
    hwConfig.battery_capacity = server.arg("batt_cap").toFloat();
    hwConfig.battery_cells = server.arg("batt_cells").toInt();
    hwConfig.battery_chem = (server.arg("batt_chem").toInt() == BATT_CHEM_LEAD_ACID) ? BATT_CHEM_LEAD_ACID : BATT_CHEM_LFP;

    hwConfig.soc_full_voltage = server.arg("soc_full_v").toFloat();
    hwConfig.soc_full_current = server.arg("soc_full_i").toFloat();
    hwConfig.soc_full_delay = server.arg("soc_full_t").toInt();
    hwConfig.soc_empty_voltage = server.arg("soc_empty_v").toFloat();
    hwConfig.soc_empty_delay = server.arg("soc_empty_t").toInt();

    hwConfig.r0_ch2 = server.arg("r0_ch2").toFloat();
    hwConfig.r1_ch2 = server.arg("r1_ch2").toFloat();
    hwConfig.r2_ch2 = server.arg("r2_ch2").toFloat();

    hwConfig.r0_ch3 = server.arg("r0_ch3").toFloat();
    hwConfig.r1_ch3 = server.arg("r1_ch3").toFloat();
    hwConfig.r2_ch3 = server.arg("r2_ch3").toFloat();

    hwConfig.is_configured = true;

    // Save to NVS
    saveConfig();

    // Send success page
    server.send(200, "text/html", SAVE_SUCCESS);
  } else {
    server.send(405, "text/plain", "Method Not Allowed");
  }
}

// Handle reset to defaults
void handleReset() {
  resetConfig();
  server.sendHeader("Location", "/config");
  server.send(303);
}

// Handle energy counter reset
void handleResetEnergy() {
  resetEnergyAccum();
  server.sendHeader("Location", "/");
  server.send(303);
}

// Handle applying voltage-based SoC estimate
void handleApplySocEstimate() {
  float estimate = estimateSocFromVoltage(currentV1);
  if (estimate >= 0.0) {
    setSocPercent(estimate);
    Debug::println("Applied voltage-based SoC estimate: " + String(estimate, 1) + "%");
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

// Handle setting manual SoC value
void handleSetSoc() {
  if (server.method() == HTTP_POST && server.hasArg("soc_pct")) {
    float pct = server.arg("soc_pct").toFloat();
    setSocPercent(pct);
    Debug::println("Manual SoC set to: " + String(pct, 1) + "%");
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

// Handle config page restart button
void handleRestart() {
  saveEnergyAccum();
  server.send(200, "text/html", "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta http-equiv='refresh' content='15;url=/'>"
                                "<meta name='viewport' content='width=device-width,initial-scale=1'><title>Restarting</title>"
                                "<style>body{font-family:Arial,sans-serif;max-width:600px;margin:50px auto;padding:20px;text-align:center}"
                                ".s{background:#ff9800;color:#fff;padding:20px;border-radius:8px}</style></head><body>"
                                "<div class='s'><h1>Restarting...</h1><p>This page will return to the status page in 15 seconds.</p></div></body></html>");
  Debug::println("Restart requested from web interface");
  delay(500);  // Give the response time to send
  ESP.restart();
}

// Handle firmware update page (frames ElegantOTA's /update)
void handleFirmware() {
  String html = String(FIRMWARE_PAGE);
  html.replace("%FIRMWARE_VERSION%", String(FIRMWARE_VERSION));
  server.send(200, "text/html", html);
}

// Handle WiFi page request
void handleWifi() {
  server.send(200, "text/html", processWifiHTML());
}

// Report nearby networks as JSON. Scans in the background; the page polls until results arrive.
void handleWifiScan() {
  int found = WiFi.scanComplete();

  if (found == WIFI_SCAN_FAILED) {
    WiFi.scanNetworks(true);
  }
  if (found < 0) {
    server.send(200, "application/json", "{\"scanning\":true}");
    return;
  }

  JsonDocument doc;
  JsonArray networks = doc["networks"].to<JsonArray>();
  for (int i = 0; i < found && i < 20; i++) {
    if (WiFi.SSID(i).length() == 0) continue;  // Hidden network
    JsonObject network = networks.add<JsonObject>();
    network["ssid"] = WiFi.SSID(i);
    network["rssi"] = WiFi.RSSI(i);
    network["open"] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
  }
  WiFi.scanDelete();

  String json;
  serializeJson(doc, json);
  server.send(200, "application/json", json);
}

// Drop the current connection and try to join a network, waiting up to 15 seconds
bool joinWifi(const String& ssid, const String& pass) {
  WiFi.disconnect();
  delay(500);

  // WiFiManager can leave the driver in RAM-only storage, which would lose these at reboot
  esp_wifi_set_storage(WIFI_STORAGE_FLASH);
  WiFi.begin(ssid.c_str(), pass.c_str());

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
    delay(500);
    Debug::print(".");
    esp_task_wdt_reset();
  }
  Debug::println("");

  return WiFi.status() == WL_CONNECTED;
}

// Handle WiFi credential update
void handleSaveWifi() {
  String newSSID = server.arg("wifi_ssid");
  String newPass = server.arg("wifi_pass");

  if (newSSID.length() < 1 || newSSID.length() > 32 ||
      (newPass.length() > 0 && (newPass.length() < 8 || newPass.length() > 63))) {
    wifiNotice = "Not saved: the SSID must be 1-32 characters and the password empty or 8-63 characters.";
    server.sendHeader("Location", "/wifi");
    server.send(303);
    return;
  }

  // Remember the working network so a bad password can't strand the device
  String oldSSID = WiFi.SSID();
  String oldPass = WiFi.psk();

  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
                "<title>WiFi Updated</title><style>body{font-family:Arial,sans-serif;max-width:600px;margin:50px auto;padding:20px;text-align:center}"
                ".s{background:#ff9800;color:#fff;padding:20px;border-radius:8px;margin-bottom:20px}.s a{color:#fff}</style></head><body>"
                "<div class='s'><h1>WiFi Credentials Updated</h1>"
                "<p>Connecting to: <strong>" + htmlEscape(newSSID) + "</strong></p>"
                "<p>The device will now disconnect and attempt to connect to the new network.</p>"
                "<p>If the connection fails it returns to <strong>" + htmlEscape(oldSSID) + "</strong>. After about 30 seconds, check the <a href='/wifi'>WiFi page</a> for the result.</p>"
                "<p>If neither network works, connect to the <strong>" + String(NODENAME) + "</strong> access point at <strong>10.0.50.1</strong> to reconfigure.</p>"
                "</div></body></html>";
  server.send(200, "text/html", html);

  delay(1000);  // Give the response time to send

  Debug::println("WiFi credentials updated. Connecting to: " + newSSID);

  if (joinWifi(newSSID, newPass)) {
    wifiNotice = "Connected to " + htmlEscape(newSSID) + ".";
    Debug::println("Connected to new WiFi: " + newSSID);
    Debug::println("New IP: " + WiFi.localIP().toString());
    return;
  }

  Debug::println("Failed to connect to: " + newSSID + ". Returning to: " + oldSSID);

  if (joinWifi(oldSSID, oldPass)) {
    wifiNotice = "Could not join " + htmlEscape(newSSID) + "; restored " + htmlEscape(oldSSID) + ".";
    return;
  }

  // Previous credentials are stored again, so WiFiManager retries them and opens its portal if that fails
  Debug::println("Failed to return to: " + oldSSID + ". Restarting...");
  saveEnergyAccum();
  delay(500);
  ESP.restart();
}

// Initialize web server
void setupWebServer() {
  server.on("/", handleRoot);
  server.on("/config", handleConfig);
  server.on("/save", handleSave);
  server.on("/reset", handleReset);
  server.on("/reset-energy", handleResetEnergy);
  server.on("/apply-soc-estimate", HTTP_POST, handleApplySocEstimate);
  server.on("/set-soc", HTTP_POST, handleSetSoc);
  server.on("/save-wifi", HTTP_POST, handleSaveWifi);
  server.on("/wifi", HTTP_GET, handleWifi);
  server.on("/wifi-scan", HTTP_GET, handleWifiScan);
  server.on("/firmware", HTTP_GET, handleFirmware);
  server.on("/restart", HTTP_POST, handleRestart);

  server.begin();
  Debug::println("Web server started on port 80");
  Debug::println("Access status page at: http://" + WiFi.localIP().toString());
  Debug::println("Access configuration at: http://" + WiFi.localIP().toString() + "/config");
}

// Handle web server in loop
void handleWebServer() {
  server.handleClient();
}

#endif
