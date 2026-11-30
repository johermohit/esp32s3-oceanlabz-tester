// button_38: a push button on GPIO38.
// Wiring: one leg of the button -> GPIO38, other leg -> GND. No resistor needed.
// The screen and the serial monitor show PRESSED / RELEASED and count the presses.
#include <Arduino.h>
#include "screen.h"

const int BUTTON_PIN = 38;
Adafruit_GFX* tft;
int presses = 0;

void show(bool pressed) {
  tft->fillRect(0, 40, 128, 80, BLACK);
  tft->setTextSize(2);
  tft->setTextColor(pressed ? GREEN : GREY);
  tft->setCursor(10, 50);
  tft->print(pressed ? "PRESSED" : "RELEASED");
  tft->setTextColor(WHITE);
  tft->setCursor(10, 85);
  tft->printf("count %d", presses);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);       // reads HIGH when released, LOW when pressed
  tft = &screenBegin();
  tft->fillScreen(BLACK);
  tft->setTextColor(WHITE); tft->setTextSize(1); tft->setCursor(10, 10); tft->print("BUTTON ON GPIO38");
  show(false);
}

void loop() {
  static bool last = false;
  static uint32_t lastChange = 0;
  bool pressed = digitalRead(BUTTON_PIN) == LOW;
  if (pressed != last && millis() - lastChange > 30) {   // 30 ms debounce
    lastChange = millis();
    last = pressed;
    if (pressed) presses++;
    Serial.printf("%s  count=%d\n", pressed ? "PRESSED" : "RELEASED", presses);
    show(pressed);
  }
}
