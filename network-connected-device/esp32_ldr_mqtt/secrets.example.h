// Copy to secrets.h and replace the example values. Do not commit secrets.h.
#pragma once
#define WIFI_SSID "your-wifi-name"
#define WIFI_PASSWORD "your-wifi-password"
// Set this to the LAN IP of the computer running docker compose.
#define MQTT_HOST "192.168.1.10"
#define MQTT_PORT 1883
#define MQTT_TOPIC "warmup/esp32/ldr"
// Leave username empty for the local demo broker, or configure broker auth.
#define MQTT_USER ""
#define MQTT_PASSWORD ""
