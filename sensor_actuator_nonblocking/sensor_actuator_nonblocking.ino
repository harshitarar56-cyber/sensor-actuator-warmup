// Non-blocking LDR-to-LED example for Arduino Uno.
// Sensor and LED response update every 100 ms; diagnostics print every 1 s.

constexpr uint8_t SENSOR_PIN = A0;
constexpr uint8_t LED_PIN = 9; // PWM-capable pin on Arduino Uno
constexpr uint32_t SENSOR_INTERVAL_MS = 100;
constexpr uint32_t REPORT_INTERVAL_MS = 1000;

uint32_t lastSensorUpdate = 0;
uint32_t lastReport = 0;
int sensorValue = 0;
uint8_t ledBrightness = 0;

// True once an interval has elapsed. Advances the schedule by whole intervals
// to keep the cadence phase-aligned, while skipping missed periods instead of
// running a burst of catch-up work. Unsigned subtraction handles millis() wrap.
bool intervalElapsed(uint32_t now, uint32_t &last, uint32_t interval) {
  const uint32_t elapsed = now - last;
  if (elapsed < interval) {
    return false;
  }

  last += (elapsed / interval) * interval;
  return true;
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(9600);
}

void loop() {
  const uint32_t now = millis();

  if (intervalElapsed(now, lastSensorUpdate, SENSOR_INTERVAL_MS)) {
    sensorValue = analogRead(SENSOR_PIN);
    ledBrightness = static_cast<uint8_t>(map(sensorValue, 0, 1023, 0, 255));
    analogWrite(LED_PIN, ledBrightness);
  }

  if (intervalElapsed(now, lastReport, REPORT_INTERVAL_MS)) {
    Serial.print(F("LDR: "));
    Serial.print(sensorValue);
    Serial.print(F(" | LED PWM: "));
    Serial.println(ledBrightness);
  }
}
