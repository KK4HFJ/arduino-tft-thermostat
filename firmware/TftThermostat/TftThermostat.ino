// TftThermostat - DHT22 temperature/humidity on a 1.8" ST7735 TFT, 4 relays, optional SpeakJet speech
// Steve Spence (KK4HFJ) - https://kk4hfj.com/
// 2026 cleanup of the Instructable "Arduino 'Talking' Temp / Humidity on a TFT LCD w/ Relays".
// Same wiring as the published relay version (step 4). See README.md for the review notes.
//
//   TFT (ST7735R): CS D10, DC D9, RST D8, SDA D11, SCL D13, VCC 5 V
//   DHT22: data D6 with 10k pull-up (D2 is used by the SpeakJet shield)
//   Relay board IN1..IN4 -> A0..A3 (active LOW): AC, heat, fan, dehumidifier
//   SpeakJet/TTS256 shield: TX D2, RX D5, buffer D4

#include <SPI.h>
#include <TFT.h>
#include <DHT.h>

// ---- user settings ----------------------------------------------------
#define USE_SPEAKJET 1          // 0 if you don't have the SpeakEasy shield
const float COOL_ON_F  = 70.0;  // AC + fan on above this
const float HEAT_ON_F  = 65.0;  // heat + fan on below this
const float HUMID_ON   = 50.0;  // dehumidifier + fan on above this %RH
const float TEMP_BAND  = 1.0;   // hysteresis, deg F
const float HUMID_BAND = 3.0;   // hysteresis, %RH
const uint32_t CYCLE_MS = 2000;
const uint32_t SPEAK_EVERY_MS = 60000UL;  // speech once a minute is plenty
// -------------------------------------------------------------------------

const uint8_t RELAY_AC = A0, RELAY_HEAT = A1, RELAY_FAN = A2, RELAY_DEHUM = A3;
const uint8_t RELAY_ON = LOW, RELAY_OFF = HIGH;

#define DHTPIN 6
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

TFT screen(10, 9, 8);   // cs, dc, rst

#if USE_SPEAKJET
#include <SoftwareSerial.h>
SoftwareSerial sjSerial(5, 2);  // rx, tx
#endif

bool cooling = false, heating = false, dehum = false;
char shownT[8] = "", shownH[8] = "";
uint32_t lastSpeak = 0;

void setRelay(uint8_t pin, bool on) { digitalWrite(pin, on ? RELAY_ON : RELAY_OFF); }

void allOff() {
  cooling = heating = dehum = false;
  setRelay(RELAY_AC, false); setRelay(RELAY_HEAT, false);
  setRelay(RELAY_FAN, false); setRelay(RELAY_DEHUM, false);
}

// Redraw a value only when it changed: erase the old text in black, draw the new in white
void showValue(char *shown, const char *now, int16_t y) {
  if (strcmp(shown, now) == 0) return;
  screen.stroke(0, 0, 0);       screen.text(shown, 0, y);
  screen.stroke(255, 255, 255); screen.text(now, 0, y);
  strcpy(shown, now);
}

void control(float f, float h) {
  // Hysteresis: each mode switches on at its set point and off only after
  // the reading has moved back through the band. No chatter at the edges.
  if (cooling) cooling = f > COOL_ON_F - TEMP_BAND; else cooling = f > COOL_ON_F;
  if (heating) heating = f < HEAT_ON_F + TEMP_BAND; else heating = f < HEAT_ON_F;
  if (dehum)   dehum = h > HUMID_ON - HUMID_BAND;   else dehum = h > HUMID_ON;
  if (cooling) heating = false;   // never both
  bool dehumNow = dehum && !cooling;   // AC already dries the air

  setRelay(RELAY_AC, cooling);
  setRelay(RELAY_HEAT, heating);
  setRelay(RELAY_DEHUM, dehumNow);
  setRelay(RELAY_FAN, cooling || heating || dehumNow);
}

void setup() {
  const uint8_t relays[] = {RELAY_AC, RELAY_HEAT, RELAY_FAN, RELAY_DEHUM};
  for (uint8_t i = 0; i < 4; i++) {
    digitalWrite(relays[i], RELAY_OFF);   // set level before enabling output, so relays don't click on at boot
    pinMode(relays[i], OUTPUT);
  }
  Serial.begin(9600);
#if USE_SPEAKJET
  pinMode(4, INPUT);
  sjSerial.begin(9600);
#endif
  screen.begin();
  screen.background(0, 0, 0);
  screen.stroke(255, 255, 255);
  screen.setTextSize(2);
  screen.text("Temp (F)", 0, 0);
  screen.text("Humidity (%)", 0, 60);
  screen.setTextSize(4);
  dht.begin();
}

void loop() {
  float h = dht.readHumidity();
  float f = dht.readTemperature(true);   // true = Fahrenheit

  char tBuf[8], hBuf[8];
  if (isnan(h) || isnan(f)) {
    allOff();                            // fail safe: no reading, no heat or cooling
    strcpy(tBuf, "--"); strcpy(hBuf, "--");
    Serial.println(F("DHT read failed"));
  } else {
    control(f, h);
    dtostrf(f, 1, 1, tBuf);
    dtostrf(h, 1, 0, hBuf);
    Serial.print(f, 1); Serial.print(','); Serial.print(h, 0);
    Serial.print(F(",AC=")); Serial.print(cooling);
    Serial.print(F(",HEAT=")); Serial.print(heating);
    Serial.print(F(",DEHUM=")); Serial.println(dehum && !cooling);
  }
  showValue(shownT, tBuf, 25);
  showValue(shownH, hBuf, 85);

#if USE_SPEAKJET
  if (!isnan(f) && millis() - lastSpeak >= SPEAK_EVERY_MS) {
    lastSpeak = millis();
    sjSerial.print(F("temprature "));   // spelling kept from the original build (TTS256 pronunciation)
    sjSerial.print(tBuf);
    sjSerial.print(F(" humidity "));
    sjSerial.println(hBuf);
  }
#endif

  delay(CYCLE_MS);
}
