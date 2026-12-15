// OSHE Reader frontlight wiring test.
// Drives the TPS923610 (ADIM = GPIO15) fully on, one LED string at a time
// (COLOR_SEL = GPIO16: LOW -> Q2 string, HIGH -> Q3 string), and watches the
// boost output through LED_MONIT (GPIO17, 1M/120k divider). It cuts the driver
// off as soon as the output passes TRIP_V, so an open or reversed string only
// sees a short pulse.
#include <Arduino.h>
#include <esp_system.h>

constexpr int PIN_ADIM = 15, PIN_COLOR_SEL = 16, PIN_MONIT = 17;
constexpr float DIVIDER = (1000.0f + 120.0f) / 120.0f;  // R18 1M over R19 120k
constexpr float TRIP_V = 21.0f;                          // below the driver's ~24.25 V minimum OVP
constexpr float SAFE_TO_SWITCH_V = 12.0f;                // only change string once C18 has bled down

float readVout() { return analogReadMilliVolts(PIN_MONIT) * DIVIDER / 1000.0f; }

void lightOff() { digitalWrite(PIN_ADIM, LOW); }

void waitForDischarge() {
  const unsigned long start = millis();
  float v = readVout();
  while (v > SAFE_TO_SWITCH_V && millis() - start < 20000) {
    delay(200);
    v = readVout();
  }
  Serial.printf("  output bled down to %.1f V\n", v);
}

void testString(bool colorSel, const char* label) {
  Serial.printf("\n=== String on %s (COLOR_SEL %s) ===\n", label, colorSel ? "HIGH" : "LOW");
  lightOff();
  delay(5);  // ADIM low > 2.5 ms: driver in shutdown, latched protection cleared
  digitalWrite(PIN_COLOR_SEL, colorSel ? HIGH : LOW);
  delay(5);
  const float idle = readVout();
  Serial.printf("  driver off, output idles at %.1f V (expect battery/USB minus a diode)\n", idle);

  digitalWrite(PIN_ADIM, HIGH);  // steady HIGH: enables the driver at full current (~13 mA)
  float peak = 0, v = 0;
  bool tripped = false;
  const unsigned long start = millis();
  while (millis() - start < 300) {
    v = readVout();
    if (v > peak) peak = v;
    if (v > TRIP_V) {
      lightOff();
      tripped = true;
      break;
    }
  }
  if (tripped) {
    Serial.printf("  RESULT: output shot past %.0f V (peak %.1f V) and was cut off after %lu ms.\n", TRIP_V, peak,
                  millis() - start);
    Serial.println("  -> No current flows through this string: it is open or connected backwards.");
    waitForDischarge();
    return;
  }
  if (peak < idle + 2.0f) {
    lightOff();
    Serial.printf("  RESULT: output stayed at %.1f V (peak %.1f V).\n", v, peak);
    Serial.println("  -> The driver did not start boosting. Check U2 (TPS923610), L3 and the IO15 trace.");
    return;
  }
  Serial.printf("  RESULT: output settled at %.1f V (peak %.1f V) - current is flowing.\n", v, peak);
  Serial.println("  -> This string should be LIT right now. Look at the screen (holding 4 s)...");
  const unsigned long hold = millis();
  while (millis() - hold < 4000) {
    if (readVout() > TRIP_V) {
      Serial.println("  ...output rose past the trip level while holding; cut off.");
      break;
    }
    delay(2);
  }
  lightOff();
  Serial.printf("  driver off. Output now %.1f V\n", readVout());
  waitForDischarge();
}

void runTest() {
  Serial.println("\n##### OSHE frontlight test #####");
  testString(false, "Q2 (LED_C-, connector pin 5)");
  testString(true, "Q3 (LED_W-, connector pin 1)");
  digitalWrite(PIN_COLOR_SEL, LOW);
  lightOff();
  Serial.println("\nDone. Copy everything above and send it to Claude. Press r or the top-left button to run again.");
}

const char* resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power-on";
    case ESP_RST_SW: return "software/flash reset";
    case ESP_RST_PANIC: return "CRASH (panic)";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "watchdog";
    case ESP_RST_BROWNOUT: return "BROWNOUT (supply dipped)";
    case ESP_RST_DEEPSLEEP: return "deep-sleep wake";
    case ESP_RST_USB: return "USB reset";
    default: return "other";
  }
}

constexpr int PIN_TOP_LEFT = 6;  // also starts the test, active-low

void setup() {
  pinMode(PIN_ADIM, OUTPUT);
  lightOff();
  pinMode(PIN_COLOR_SEL, OUTPUT);
  digitalWrite(PIN_COLOR_SEL, LOW);
  pinMode(PIN_TOP_LEFT, INPUT_PULLUP);
  analogSetPinAttenuation(PIN_MONIT, ADC_11db);
  Serial.begin(115200);
}

void loop() {
  static unsigned long lastBeat = 0;
  static unsigned long beats = 0;
  if (millis() - lastBeat >= 1000) {
    lastBeat = millis();
    Serial.printf("[alive %lus] last reset: %s | light output idles at %.1f V | press r, or the top-left button, to test\n",
                  ++beats, resetReasonText(), readVout());
  }
  bool start = false;
  while (Serial.available()) {
    if (Serial.read() == 'r') start = true;
  }
  if (digitalRead(PIN_TOP_LEFT) == LOW) {
    start = true;
    while (digitalRead(PIN_TOP_LEFT) == LOW) delay(10);
  }
  if (start) runTest();
  delay(10);
}
