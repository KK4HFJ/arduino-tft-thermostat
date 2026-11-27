# Arduino "Talking" Temp/Humidity Thermostat on a TFT LCD

DHT22 temperature and humidity on a 1.8" ST7735 TFT, a 4-channel relay board for AC, heat, fan and dehumidifier, and optional speech through a SpeakJet/TTS256 shield.

Instructable: [Arduino "Talking" Temp / Humidity on a TFT LCD W/ Relays](https://www.instructables.com/Temperature-and-Humidity-on-a-Graphical-LCD/)
Author: Steve Spence, KK4HFJ — <https://kk4hfj.com/>

## Contents

| Path | What it is |
|---|---|
| `firmware/TftThermostat/TftThermostat.ino` | Cleaned-up sketch, same wiring as the step 4 (relay) version. Compiles in CI. |
| `legacy/tft_thermostat_2014.ino` | Step 4 sketch as published, with the `#include` targets that Instructables strips put back. |

## Hardware (unchanged)

| Part | Connection |
|---|---|
| 1.8" TFT (ST7735R) | CS D10, DC D9, RST D8, SDA D11, SCL D13, VCC +5 V |
| DHT22 / AM2302 | data D6, 10 kΩ pull-up to +5 V |
| SainSmart 4-relay board (active LOW) | IN1 A0 = AC, IN2 A1 = heat, IN3 A2 = fan, IN4 A3 = dehumidifier |
| SpeakEasy (SpeakJet + TTS256) shield, optional | TX D2, RX D5, buffer D4 |

Libraries: TFT (Arduino), DHT sensor library + Adafruit Unified Sensor. Set `USE_SPEAKJET 0` if you don't have the speech shield.

## Control logic

| Condition | AC | Heat | Fan | Dehumidifier |
|---|---|---|---|---|
| Temp > 70 °F | on | off | on | off (AC dries the air) |
| Temp < 65 °F | off | on | on | on if RH > 50 % |
| 65–70 °F, RH > 50 % | off | off | on | on |
| 65–70 °F, RH ≤ 50 % | off | off | off | off |
| Sensor read fails | off | off | off | off |

Each mode turns off only after the reading moves back through a band (1 °F, 3 %RH), so relays don't chatter at the set points. All set points are constants at the top of the sketch.

## Review findings (published code)

| # | Issue | Effect | Fix |
|---|---|---|---|
| 1 | Step 2 includes `ST7735.h` but uses the `TFT` class | Compile error | `#include <TFT.h>` |
| 2 | Steps 3–4 `#include` lines empty (Instructables strips `<...>`) | Compile error if pasted | Restored in `legacy/`, correct in `firmware/` |
| 3 | `if` chain uses `>`/`<` only | At exactly 65 °F, 70 °F or 50 % nothing changes, relays stay in their last state | Continuous hysteresis logic, no gaps |
| 4 | No hysteresis | Relays (and compressor) cycle every 2 s near a set point | 1 °F / 3 %RH bands |
| 5 | No NaN check on DHT reads | A failed read shows `nan` and the relays stay latched in their last state (heat or AC can run on with no sensor) | All relays off on a failed read |
| 6 | `doubleToString()` truncates and builds `String`s every 2 s | Rounds 69.96 down to 69, heap churn on a 2 KB part | `dtostrf()` into fixed buffers |
| 7 | Speech every 2 s | The text itself says it gets annoying | Speaks once a minute (`SPEAK_EVERY_MS`) |
| 8 | Relays set HIGH after `pinMode(OUTPUT)` | Brief relay click at boot | Output level written before `pinMode` |

## Safety

The relay board switches mains loads. Use a properly rated board, an enclosure, and fusing; switch the thermostat's low-voltage (24 VAC) control lines where you can rather than the equipment's mains feed.

## License

MIT — see [LICENSE](LICENSE). The display code started from Scott Fitzgerald's public-domain Arduino TFT example; DHT code from Adafruit's public-domain example.
