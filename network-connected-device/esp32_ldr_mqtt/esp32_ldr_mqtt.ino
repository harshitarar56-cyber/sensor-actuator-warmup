// ESP32 + LDR -> MQTT, with an in-RAM queue while Wi-Fi/MQTT is unavailable.
// Install the ESP32 Arduino core and PubSubClient (Nick O'Leary) library.
// Copy secrets.example.h to secrets.h and fill in your local settings.

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "secrets.h"

constexpr uint8_t SENSOR_PIN = 34;  // ADC1 pin; available while Wi-Fi is active
constexpr uint32_t SAMPLE_INTERVAL_MS = 5000;
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 10000;
constexpr uint32_t MQTT_RETRY_INTERVAL_MS = 5000;
constexpr size_t QUEUE_CAPACITY = 48;

struct Reading {
  uint32_t sequence;
  uint32_t uptimeMs;
  uint16_t raw;
};

Reading queueBuffer[QUEUE_CAPACITY];
size_t queueHead = 0;
size_t queueCount = 0;
uint32_t nextSequence = 0;
uint32_t droppedReadings = 0;
uint32_t lastSampleMs = 0;
uint32_t lastWiFiRetryMs = 0;
uint32_t lastMqttRetryMs = 0;

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

void enqueueReading(const Reading &reading) {
  // Preserve the newest sensor state if the finite RAM queue fills.
  if (queueCount == QUEUE_CAPACITY) {
    queueHead = (queueHead + 1) % QUEUE_CAPACITY;
    --queueCount;
    ++droppedReadings;
  }
  const size_t tail = (queueHead + queueCount) % QUEUE_CAPACITY;
  queueBuffer[tail] = reading;
  ++queueCount;
}

void sampleSensor(uint32_t now) {
  if (static_cast<uint32_t>(now - lastSampleMs) < SAMPLE_INTERVAL_MS) {
    return;
  }
  // Advance by whole intervals to avoid cadence drift; skip missed samples.
  lastSampleMs += (static_cast<uint32_t>(now - lastSampleMs) / SAMPLE_INTERVAL_MS) * SAMPLE_INTERVAL_MS;

  Reading reading{++nextSequence, now, static_cast<uint16_t>(analogRead(SENSOR_PIN))};
  enqueueReading(reading);
  Serial.printf("sample seq=%lu raw=%u queued=%u dropped=%lu\n",
                static_cast<unsigned long>(reading.sequence), reading.raw,
                static_cast<unsigned>(queueCount), static_cast<unsigned long>(droppedReadings));
}

void maintainWiFi(uint32_t now) {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }
  if (static_cast<uint32_t>(now - lastWiFiRetryMs) >= WIFI_RETRY_INTERVAL_MS) {
    lastWiFiRetryMs = now;
    Serial.println("Wi-Fi unavailable; retrying");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

void maintainMqtt(uint32_t now) {
  if (WiFi.status() != WL_CONNECTED || mqttClient.connected()) {
    return;
  }
  if (static_cast<uint32_t>(now - lastMqttRetryMs) < MQTT_RETRY_INTERVAL_MS) {
    return;
  }

  lastMqttRetryMs = now;
  char clientId[40];
  const uint64_t chipId = ESP.getEfuseMac();
  snprintf(clientId, sizeof(clientId), "ldr-%04X%08X",
           static_cast<uint16_t>(chipId >> 32), static_cast<uint32_t>(chipId));

  const bool connected = MQTT_USER[0] == '\0'
      ? mqttClient.connect(clientId)
      : mqttClient.connect(clientId, MQTT_USER, MQTT_PASSWORD);
  if (connected) {
    Serial.printf("MQTT connected to %s:%u\n", MQTT_HOST, MQTT_PORT);
  } else {
    Serial.printf("MQTT connect failed, state=%d; will retry\n", mqttClient.state());
  }
}

void publishOneQueuedReading() {
  if (!mqttClient.connected() || queueCount == 0) {
    return;
  }

  const Reading &reading = queueBuffer[queueHead];
  char payload[128];
  snprintf(payload, sizeof(payload),
           "{\"seq\":%lu,\"uptime_ms\":%lu,\"ldr_raw\":%u}",
           static_cast<unsigned long>(reading.sequence),
           static_cast<unsigned long>(reading.uptimeMs), reading.raw);

  // PubSubClient publishes QoS 0. Remove only after publish() reports success;
  // a disconnect around delivery can still result in a duplicate on reconnect.
  if (mqttClient.publish(MQTT_TOPIC, payload, false)) {
    Serial.printf("published topic=%s payload=%s remaining=%u\n", MQTT_TOPIC, payload,
                  static_cast<unsigned>(queueCount - 1));
    queueHead = (queueHead + 1) % QUEUE_CAPACITY;
    --queueCount;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(SENSOR_PIN, INPUT);
  analogReadResolution(12);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setBufferSize(192);
  mqttClient.setKeepAlive(15);
  mqttClient.setSocketTimeout(2);
  Serial.println("Starting sensor/MQTT client");
}

void loop() {
  const uint32_t now = millis();
  sampleSensor(now);
  maintainWiFi(now);
  maintainMqtt(now);

  if (mqttClient.connected()) {
    mqttClient.loop();
    publishOneQueuedReading();
  }
}
