# Network-connected sensor: ESP32 LDR to MQTT

This standalone exercise uses an ESP32 to read an LDR every 5 seconds and publish JSON readings to MQTT. If Wi-Fi or the broker is unavailable, readings are held in a fixed 48-item RAM queue and sent oldest-first after reconnection. It also reports a sequence number, uptime, queue depth, and overflow count over Serial.

## Hardware and wiring

- ESP32 development board
- LDR and 10 kΩ resistor as a voltage divider: **3V3 → LDR → GPIO34/A0 junction → 10 kΩ resistor → GND**.
- Connect ESP32 GND to the divider ground. Do not feed 5 V into an ESP32 ADC pin.
- GPIO34 is an ADC1 input on common ESP32 boards; if your board labels pins differently, select an ADC1-capable input and update `SENSOR_PIN`.

## Start a local MQTT broker

Docker Compose starts Mosquitto on port 1883. This demo config allows anonymous connections; use it only on a trusted local network, and do not expose the port to the internet.

```sh
cd network-connected-device
 docker compose up -d
```

Find the computer's LAN IP address. Copy `esp32_ldr_mqtt/secrets.example.h` to `esp32_ldr_mqtt/secrets.h`; enter your Wi-Fi credentials and set `MQTT_HOST` to that LAN IP. `secrets.h` is ignored by git.

Install the ESP32 Arduino board support package and the **PubSubClient** library, open `esp32_ldr_mqtt/esp32_ldr_mqtt.ino`, select your ESP32 board/port, and upload. Open Serial Monitor at 115200 baud.

## Verify data arrives

On the computer running Mosquitto, subscribe before powering the board:

```sh
mosquitto_sub -h localhost -p 1883 -t 'warmup/esp32/ldr' -v
```

Expected message format (values vary with light level):

```text
warmup/esp32/ldr {"seq":1,"uptime_ms":5000,"ldr_raw":1940}
```

To verify store-and-forward, start the subscriber, disconnect the ESP32 from Wi-Fi or stop the broker, and wait for several samples. Restore connectivity; Serial should show a successful MQTT connection and the queued payloads should then appear at the subscriber. The fixed queue holds 48 readings (about four minutes at the normal sample rate); if it fills, the oldest entries are discarded so the newest sensor state is retained. The queue is in RAM and is lost on a power reset.

`evidence/verification.md` gives a concise checklist for recording an actual run. The example payload above is a format example, not a capture from a physical device.

## Network and delivery decisions

- Wi-Fi and MQTT reconnects are retried on separate `millis()` schedules; the main loop has no `delay()`.
- Sampling continues while disconnected. After recovery, one queued item is sent per loop iteration.
- PubSubClient supports QoS 0 publishing here. A successful `publish()` removes the item from the RAM queue. If a link drops during delivery, a reading can be duplicated or lost; this small warm-up does not claim exactly-once delivery or persistence across reboot.
- MQTT connection attempts have a short socket timeout, but network connection calls can still briefly occupy the loop. The sampling scheduler catches up by skipping missed intervals rather than producing a burst.

Stop the broker with `docker compose down` from this directory.
