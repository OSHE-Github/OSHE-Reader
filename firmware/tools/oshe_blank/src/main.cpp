// Clears the OSHE Reader panel (GDEY0426T82, SSD1677) to white and deep-sleeps the
// controller. Pins from the OSHE netlist. Writes the whole controller RAM, so the
// result is white no matter what RAM window or scan direction the panel defaults to.
#include <Arduino.h>
#include <SPI.h>

constexpr int PIN_SCLK = 12, PIN_MOSI = 11, PIN_CS = 10, PIN_DC = 9, PIN_RST = 48, PIN_BUSY = 47;
constexpr int PIN_SD_CS = 14;               // keep the SD card off the shared bus
constexpr uint32_t RAM_BYTES = 960 * 680 / 8;  // full SSD1677 RAM, larger than the 800x480 panel

void waitBusy() {  // SSD1677 BUSY is active-high
  const unsigned long start = millis();
  while (digitalRead(PIN_BUSY) == HIGH && millis() - start < 10000) delay(5);
}

void cmd(uint8_t c) {
  digitalWrite(PIN_DC, LOW);
  digitalWrite(PIN_CS, LOW);
  SPI.transfer(c);
  digitalWrite(PIN_CS, HIGH);
}

void data(uint8_t d) {
  digitalWrite(PIN_DC, HIGH);
  digitalWrite(PIN_CS, LOW);
  SPI.transfer(d);
  digitalWrite(PIN_CS, HIGH);
}

void fillRam(uint8_t ramCmd) {
  cmd(ramCmd);
  digitalWrite(PIN_DC, HIGH);
  digitalWrite(PIN_CS, LOW);
  for (uint32_t i = 0; i < RAM_BYTES; ++i) SPI.transfer(0xFF);  // 1 = white
  digitalWrite(PIN_CS, HIGH);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_SD_CS, HIGH);
  pinMode(PIN_CS, OUTPUT);
  digitalWrite(PIN_CS, HIGH);
  pinMode(PIN_DC, OUTPUT);
  pinMode(PIN_RST, OUTPUT);
  pinMode(PIN_BUSY, INPUT);
  SPI.begin(PIN_SCLK, -1, PIN_MOSI, PIN_CS);
  SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));

  digitalWrite(PIN_RST, LOW);
  delay(20);
  digitalWrite(PIN_RST, HIGH);
  delay(20);
  waitBusy();
  cmd(0x12);  // software reset
  waitBusy();
  cmd(0x18);  // use the internal temperature sensor
  data(0x80);
  cmd(0x3C);  // border: white
  data(0x01);

  fillRam(0x24);  // new image: white
  fillRam(0x26);  // previous image: white

  cmd(0x22);  // full update sequence (same value the CrossPoint driver uses)
  data(0xF7);
  cmd(0x20);  // run it
  waitBusy();

  cmd(0x10);  // controller deep sleep
  data(0x01);
  Serial.println("Panel cleared to white.");
}

void loop() { delay(1000); }
