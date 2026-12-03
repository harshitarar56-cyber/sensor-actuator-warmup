# Full sensor-to-dashboard capstone

An ESP32 reads an LDR, publishes JSON over authenticated MQTT, and a small web dashboard displays the latest reading and recent live history. The Compose stack runs Mosquitto and the dashboard; the ESP32 is a separate device on the same LAN.

## System diagram

See [system-diagram.svg](system-diagram.svg).

## Hardware and wiring

- ESP32 development board, LDR, 10 kΩ resistor.
- Voltage divider: **3V3 → LDR → GPIO34/ADC1 junction → 10 kΩ resistor → GND**. Connect common ground. Never connect 5 V to an ESP32 ADC input.
- GPIO34 is an ADC1 input on common ESP32 boards. Change `SENSOR_PIN` in firmware if needed for your board.

## Run the stack

Requirements: Docker Compose, an ESP32 Arduino toolchain, and the PubSubClient Arduino library.

1. Copy `.env.example` to `.env`. Set strong, unique values for `MQTT_USER` and `MQTT_PASSWORD`.
2. Start the broker and web app: `docker compose up -d --build`.
3. Find the host computer's LAN IP and make it reachable from the ESP32 on TCP port 1883 and browser on port 8080. The MQTT port is published on the host network; restrict it with your firewall to the local network.
4. Copy `firmware/secrets.example.h` to `firmware/secrets.h` (git-ignored). Set Wi-Fi SSID/password, broker LAN IP, and the same MQTT username/password as `.env`.
5. Open `firmware/esp32_sensor.ino`, select the correct ESP32 board/port, upload. Open Serial Monitor at 115200 baud.
6. Open `http://<host-lan-ip>:8080` in a browser. The UI shows the last reading, device freshness, and the last 50 readings received since dashboard startup.

The web app reconnects to MQTT automatically. Mosquitto persists its database and retained latest sensor reading across restarts. Firmware retries Wi-Fi and MQTT connections and buffers up to 48 samples in RAM while disconnected; on overflow it drops the oldest sample and reports the count over Serial. The firmware queue is lost on power cycle. PubSubClient uses QoS 0 here, so delivery is best-effort, not exactly-once.

To observe broker messages from the host, use `mosquitto_sub -h localhost -p 1883 -u "$MQTT_USER" -P "$MQTT_PASSWORD" -t 'home/sensor/ldr' -v` after loading the values from `.env` into your shell.

## Power and reliability choices

This version assumes USB or other stable 5 V power and keeps Wi-Fi connected, sampling once every 5 seconds for a responsive demonstration. That favors simplicity over battery life. For battery operation, use a regulator with low quiescent current, reduce sample/report frequency, and consider ESP32 deep sleep with a wake timer; maintain enough power for Wi-Fi association and MQTT transmission. Deep sleep resets RAM state, so durable offline buffering would require flash/NVS or an external store and wear-aware writes.

The sampling loop is scheduled with `millis()` rather than `delay()`. Retry attempts have separate schedules and the MQTT socket timeout is bounded, although network calls can still briefly occupy the loop. A bounded RAM queue prevents unbounded growth during outages. Sequence numbers and uptime help diagnose gaps/reboots; they are not a substitute for broker acknowledgements or persistent device-side storage.

## Secret handling

Credentials are excluded from Git: `.env` and `firmware/secrets.h` are ignored, and only example templates are tracked. The firmware sketch does not contain credential values. The ESP32 must still receive Wi-Fi and MQTT credentials at runtime; in this simple exercise they are compiled from the local ignored header into the device image. Anyone with physical access or firmware extraction capabilities may recover them. For production, use secure provisioning, TLS with certificate validation, per-device credentials, and the ESP32's available secure boot/flash encryption features.

## Evidence

No physical board run is claimed in this repository. Follow [evidence/verification.md](evidence/verification.md) to record actual dashboard and reconnect evidence after testing; expected example payloads are labeled as illustrative.

Stop services with `docker compose down`. Add `-v` only if you intentionally want to delete the broker's persisted data.
