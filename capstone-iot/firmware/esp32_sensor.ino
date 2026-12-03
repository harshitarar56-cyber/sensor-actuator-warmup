// ESP32 LDR -> authenticated MQTT; intended for stable USB/external power.
// Install the ESP32 Arduino core and PubSubClient library.
// Copy secrets.example.h to secrets.h and configure locally (never commit it).

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "secrets.h"

constexpr uint8_t SENSOR_PIN = 34;  // ADC1 input on common ESP32 boards
constexpr uint32_t SAMPLE_MS = 5000;
constexpr uint32_t WIFI_RETRY_MS = 10000;
constexpr uint32_t MQTT_RETRY_MS = 5000;
constexpr size_t QUEUE_SIZE = 48;

struct Sample { uint32_t seq; uint32_t uptime; uint16_t raw; };
Sample samples[QUEUE_SIZE];
size_t head = 0, count = 0;
uint32_t sequenceNumber = 0, dropped = 0;
uint32_t lastSample = 0, lastWifiTry = 0, lastMqttTry = 0;
WiFiClient net;
PubSubClient mqtt(net);

void enqueue(const Sample &sample) {
  if (count == QUEUE_SIZE) {
    head = (head + 1) % QUEUE_SIZE;
    --count;
    ++dropped;
  }
  samples[(head + count) % QUEUE_SIZE] = sample;
  ++count;
}

void sampleIfDue(uint32_t now) {
  const uint32_t elapsed = now - lastSample;
  if (elapsed < SAMPLE_MS) return;
  lastSample += (elapsed / SAMPLE_MS) * SAMPLE_MS; // phase-aligned; skip missed periods
  Sample sample{++sequenceNumber, now, static_cast<uint16_t>(analogRead(SENSOR_PIN))};
  enqueue(sample);
  Serial.printf("sample seq=%lu raw=%u queued=%u dropped=%lu\n",
                static_cast<unsigned long>(sample.seq), sample.raw,
                static_cast<unsigned>(count), static_cast<unsigned long>(dropped));
}

void serviceWifi(uint32_t now) {
  if (WiFi.status() == WL_CONNECTED || now - lastWifiTry < WIFI_RETRY_MS) return;
  lastWifiTry = now;
  Serial.println("Wi-Fi retry");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void serviceMqtt(uint32_t now) {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected() || now - lastMqttTry < MQTT_RETRY_MS) return;
  lastMqttTry = now;
  char clientId[40];
  const uint64_t id = ESP.getEfuseMac();
  snprintf(clientId, sizeof(clientId), "ldr-%04X%08X",
           static_cast<uint16_t>(id >> 32), static_cast<uint32_t>(id));
  if (mqtt.connect(clientId, MQTT_USER, MQTT_PASSWORD)) {
    Serial.printf("MQTT connected to %s:%u\n", MQTT_HOST, MQTT_PORT);
  } else {
    Serial.printf("MQTT connect failed state=%d; retry scheduled\n", mqtt.state());
  }
}

void publishOne() {
  if (!mqtt.connected() || count == 0) return;
  const Sample &sample = samples[head];
  char payload[128];
  snprintf(payload, sizeof(payload), "{\"seq\":%lu,\"uptime_ms\":%lu,\"ldr_raw\":%u}",
           static_cast<unsigned long>(sample.seq), static_cast<unsigned long>(sample.uptime), sample.raw);
  // Retain latest value for dashboards that start after the device publishes.
  // Remove from RAM only when PubSubClient accepts the QoS 0 publish.
  if (mqtt.publish(MQTT_TOPIC, payload, true)) {
    Serial.printf("published %s queue-after=%u\n", payload, static_cast<unsigned>(count - 1));
    head = (head + 1) % QUEUE_SIZE;
    --count;
  }
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(192);
  mqtt.setKeepAlive(15);
  mqtt.setSocketTimeout(2);
  Serial.println("ESP32 sensor starting");
}

void loop() {
  const uint32_t now = millis();
  sampleIfDue(now);
  serviceWifi(now);
  serviceMqtt(now);
  if (mqtt.connected()) {
    mqtt.loop();
    publishOne();
  }
}
