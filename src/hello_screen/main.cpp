// hello_screen: the simplest screen program. Shows a title and a seconds counter.
// Change the text and colours and upload again to see what happens.
#include <Arduino.h>
#include "screen.h"

Adafruit_GFX* tft;

void setup() {
  Serial.begin(115200);
  tft = &screenBegin();
  tft->fillScreen(BLACK);
  tft->setTextColor(CYAN);
  tft->setTextSize(2);
  tft->setCursor(10, 20);
  tft->print("Hello!");
  tft->setTextColor(WHITE);
  tft->setTextSize(1);
  tft->setCursor(10, 50);
  tft->print("OceanLabz ESP32-S3");
}

void loop() {
  static int seconds = 0;
  tft->fillRect(10, 80, 110, 30, BLACK);   // clear the old number
  tft->setTextColor(YELLOW);
  tft->setTextSize(3);
  tft->setCursor(10, 80);
  tft->print(seconds++);
  Serial.printf("seconds: %d\n", seconds);
  delay(1000);
}
