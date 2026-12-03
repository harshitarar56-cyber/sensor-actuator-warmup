# Live MQTT verification evidence

This file is a run checklist, not a claim that hardware has already been tested. Record actual output here after running the setup in `../README.md`.

1. Start the broker with `docker compose up -d` and start a subscriber with `mosquitto_sub -h localhost -p 1883 -t 'warmup/esp32/ldr' -v`.
2. Upload the ESP32 sketch and save several received MQTT lines, plus the corresponding Serial Monitor output, below. Include board model and date.
3. Disconnect the ESP32 from Wi-Fi (or stop the broker), leave it offline for at least two 5-second sample periods, then restore connectivity.
4. Save Serial output showing queue growth/reconnection and subscriber output showing buffered readings being delivered.

## Captured run

- Board / date: _not yet captured_
- MQTT subscriber output: _not yet captured_
- Serial Monitor reconnect output: _not yet captured_

Expected payload format (illustrative only): `warmup/esp32/ldr {"seq":1,"uptime_ms":5000,"ldr_raw":1940}`
