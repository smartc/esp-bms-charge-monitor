# TODO

## Device naming from chip ID
`NODENAME` and the MQTT topics are compile-time constants, so each board needs its own build (the source is currently set for BMS-BANK-02).

- Generate a unique default name from the chip ID / MAC, e.g. `BMS-A288`, so any build runs on any board without colliding with another unit.
- Add a custom name field to the config page, stored in NVS, that overrides the generated name.
- Use the name for the WiFiManager AP, ArduinoOTA hostname, Home Assistant discovery IDs, and to derive the MQTT topics, so `config_wifi.h` and `config_mqtt.h` no longer need per-device edits.
- Plan the change for existing units (BANK-01, BANK-02) so their Home Assistant entities and MQTT topics stay the same.

## Match layout and styles to other projects
- Update the web pages (status, configuration, WiFi, firmware) to use the layout and CSS of the other projects.
- Share one stylesheet across pages instead of repeating the inline `<style>` block in each page template in `config_webserver.h`.
