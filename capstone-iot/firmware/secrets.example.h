// Copy to secrets.h (git-ignored), then set local device and broker credentials.
#pragma once
#define WIFI_SSID "your-wifi-name"
#define WIFI_PASSWORD "replace-with-wifi-password"
#define MQTT_HOST "192.168.1.10" // LAN IP of the computer running Docker Compose
#define MQTT_PORT 1883
#define MQTT_TOPIC "home/sensor/ldr"
#define MQTT_USER "replace-with-mqtt-user"
#define MQTT_PASSWORD "replace-with-mqtt-password"
