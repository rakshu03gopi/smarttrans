# smarttrans
# smart-transformer-monitor ⚡

ESP32-based real-time transformer monitoring system built for the TNWISE Hackathon.  
Detects overheating faults, triggers a warning state, and automatically switches to a 
backup circuit — all without human intervention.

---

## What it does

- Reads temperature (DS18B20) and current (ACS712) every 1 second
- **Normal state:** main relay ON, backup OFF, fault LED OFF
- **Warning state:** fault detected but not yet confirmed (0–2 sec) — red LED ON, main still active
- **Fault state:** confirmed after 2 seconds — main relay OFF, backup relay ON automatically
- Displays real-time temp, current, and system state on a 128×64 OLED
- Logs all state transitions to Serial at 115200 baud

---

## Hardware

| Component | Pin | Details |
|---|---|---|
| DS18B20 Temperature Sensor | GPIO 4 | OneWire protocol |
| ACS712 Current Sensor | GPIO 34 (ADC) | 185 mV/A sensitivity, 2.5 V offset |
| Main Relay | GPIO 5 | Active LOW |
| Backup Relay | GPIO 18 | Active LOW |
| Fault LED (Red) | GPIO 23 | HIGH = ON |
| OLED Display | I²C (0x3C) | SSD1306 128×64 |

---

## State machine

```
         temp > 32°C
NORMAL ──────────────▶ WARNING (red LED ON, timer starts)
  ▲                        │
  │                        │ 2 seconds pass
  │                        ▼
  │                     FAULT (backup relay ON, main OFF)
  │                        │
  └────────────────────────┘
         temp ≤ 32°C (auto-recovery)
```

The 2-second debounce window prevents false trips from momentary sensor noise.

---

## Key thresholds

```cpp
#define TEMP_THRESHOLD      32.0f   // °C — raise for real transformers
#define ACS712_SENSITIVITY   0.185f // V/A — for 5A module
#define ACS712_OFFSET        2.5f   // V — midpoint at 0 A
```

---

## OLED display layout

```
Temp:    31.5 C
Current: 0.43 A
System NORMAL
Main   ACTIVE
```

Switches to `FAULT DETECTED / Backup ACTIVE` on confirmed fault.

---

## Serial output (115200 baud)

```
Temp: 31.5 C | Current: 0.43 A | State: NORMAL
Temp: 33.1 C | Current: 1.20 A | State: WARNING
Temp: 33.4 C | Current: 1.18 A | State: FAULT
```

---

## Results

- Fault-to-switchover time: **~2 seconds** (debounce confirmed)
- Sampling interval: **1 second** continuous
- Logged 2 fault-mode signatures during hackathon testing
- Auto-recovery on temperature drop — no manual reset required

---

## What I'd improve next

- Add current threshold for overload detection (currently temperature-only)
- Log fault events to SD card or SPIFFS with timestamps
- Replace fixed 32°C threshold with configurable value via Serial or web UI
- Add WiFi (ESP32 native) to push alerts to a Blynk or MQTT dashboard
