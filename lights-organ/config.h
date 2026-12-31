// Setarile orgii de lumini. In mod normal, doar acest fisier trebuie modificat.
#pragma once

// ---------- Pini ----------
#define PIN_MIC          34   // iesirea MAX4466; trebuie sa fie un pin ADC1 (GPIO32-39)
#define PIN_LEDS         18   // DIN-ul primei matrici; ordinea: bas, medii, inalte, liniste

// ---------- LED-uri ----------
#define LEDS_PER_MATRIX  64
#define LED_TYPE         WS2812B
#define COLOR_ORDER      GRB

// 0-255. 128 = ~50%, potrivit pentru o sursa de 5 V / 10 A.
// Pentru intensitate maxima: 255, DOAR cu o sursa de 5 V / 20 A.
#define BRIGHTNESS       255

// Limita de curent estimata de FastLED (estimarea lui e aproximativa).
// Pentru sursa de 20 A: 16000.
#define MAX_MILLIAMPS    8000

#define COLOR_BASS       CRGB(255, 0, 0)
#define COLOR_MID        CRGB(0, 255, 0)
#define COLOR_TREBLE     CRGB(0, 0, 255)
#define COLOR_SILENCE    CRGB(255, 80, 0)

// ---------- Benzi de frecventa (Hz) ----------
#define BASS_LOW_HZ      40
#define BASS_HIGH_HZ     250
#define MID_HIGH_HZ      2000
#define TREBLE_HIGH_HZ   8000

// ---------- Praguri ----------
// Nivelurile sunt in unitati ADC (0-4095). Le vezi in Serial Monitor.

// O banda se aprinde peste ON * varful recent si se stinge sub OFF * varful recent.
#define BAND_ON_RATIO    0.50f
#define BAND_OFF_RATIO   0.35f
#define PEAK_DECAY_S     2.0f   // cat de repede "uita" varful recent

// Sub aceste niveluri, banda este considerata zgomot de fond.
#define BASS_MIN_LEVEL   20.0f
#define MID_MIN_LEVEL    20.0f
#define TREBLE_MIN_LEVEL 12.0f

// ---------- Liniste ----------
#define SILENCE_RMS      25.0f  // sub acest nivel total = liniste
#define SILENCE_MS       100   // cat trebuie sa dureze linistea

// ---------- Beat ----------
#define BEAT_RATIO       11.5f   // de cate ori peste media ultimei secunde
#define FLASH_MS         30     // durata flash-ului alb
// Minimum 334 ms = cel mult 3 flash-uri pe secunda (epilepsie fotosensibila).
#define BEAT_INTERVAL_MS 340

// ---------- Depanare ----------
#define DEBUG_SERIAL     0      // 1 = afiseaza nivelurile la 115200 baud
