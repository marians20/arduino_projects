// Test pentru matrici, independent de FastLED si de microfon.
// 1. un singur LED alb slab parcurge toate cele 256 de pozitii
// 2. fiecare matrice se aprinde slab, pe rand: rosu, verde, albastru, portocaliu
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "../config.h"

const int COUNT = LEDS_PER_MATRIX * 4;
Adafruit_NeoPixel strip(COUNT, PIN_LEDS, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  strip.begin();
  strip.show();
}

void loop() {
  Serial.println("Test: un LED parcurge toate pozitiile");
  for (int i = 0; i < COUNT; i++) {
    strip.clear();
    strip.setPixelColor(i, strip.Color(20, 20, 20));
    strip.show();
    delay(40);
  }
  const uint32_t colors[4] = {
    strip.Color(20, 0, 0), strip.Color(0, 20, 0), strip.Color(0, 0, 20), strip.Color(20, 7, 0)};
  for (int m = 0; m < 4; m++) {
    Serial.printf("Test: matricea %d\n", m + 1);
    strip.clear();
    strip.fill(colors[m], m * LEDS_PER_MATRIX, LEDS_PER_MATRIX);
    strip.show();
    delay(1000);
  }
}
