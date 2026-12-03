# Non-blocking sensor and actuator

An Arduino Uno reads an LDR and changes an LED's PWM brightness based on the reading. This version schedules work with `millis()` rather than pausing in the main loop.

## Timing

- Read the LDR and update the LED every **100 ms**.
- Print diagnostics to Serial every **1,000 ms**.
- `loop()` contains no `delay()`. It can keep checking both schedules, so the slower serial output does not pause sensor/output work.
- The small interval helper uses unsigned elapsed-time arithmetic (safe across `millis()` rollover), advances deadlines by whole intervals to avoid accumulated cadence drift, and skips missed periods instead of doing a burst of catch-up work.

The `millis()` counter is the timer used here; an interrupt is not needed for this simple periodic task. The sensor interval is a reasonable response rate for a hand-adjusted light sensor, while the slower serial interval keeps diagnostics readable.

## Wiring

See [wiring.svg](wiring.svg) for the diagram.

- LDR and 10 kΩ resistor form a voltage divider: **5V → LDR → A0 junction → 10 kΩ resistor → GND**.
- LED: **D9 → 220 Ω resistor → LED anode (long leg)**; LED cathode (short leg) → **GND**.
- Connect the Arduino and both components to a common ground.

## Run

1. Open `sensor_actuator_nonblocking.ino` in the Arduino IDE.
2. Select **Arduino Uno** (or a compatible board with PWM on D9) and the correct port.
3. Upload, then open Serial Monitor at **9600 baud**.
4. Change the light on the LDR; LED brightness should change. The Serial Monitor reports the latest reading once per second.

The PWM mapping is direct: larger analog readings produce greater LED brightness. If your divider is oriented differently, the brightness response may be inverted.
