// board_check: finds out which screen driver your screen needs.
// It loops through four drivers. Each one fills the screen RED, GREEN, BLUE, then shows a big letter.
// Write down the letter that looks right, and put it in lib/board/screen.h (SCREEN_DRIVER).
#include <Arduino.h>
#include "screen.h"

static void show(char letter, const char* name) {
  Serial.printf("Driver %c: %s\n", letter, name);
  auto& tft = screenBegin(letter);
  tft.fillScreen(RED);   delay(800);
  tft.fillScreen(GREEN); delay(800);
  tft.fillScreen(BLUE);  delay(800);
  tft.fillScreen(BLACK);
  tft.setTextColor(WHITE);
  tft.setTextSize(8); tft.setCursor(40, 30); tft.print(letter);
  tft.setTextSize(1); tft.setCursor(10, 120); tft.print(name);
  delay(3000);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nboard_check: watch the screen and note which letter looks right.");
}

void loop() {
  show('A', "QDTech S6D02A1");
  show('B', "ST7735 black tab");
  show('C', "ST7735 green tab");
  show('D', "ST7735 red tab");
}
