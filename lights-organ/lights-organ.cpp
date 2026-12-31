// Orga de lumini: ESP32 + MAX4466 + 4 matrici WS2812B 8x8.
// Necesita suportul "esp32" versiunea 3.x si bibliotecile FastLED si arduinoFFT 2.x.

#include <Arduino.h>
#include <FastLED.h>
#include <arduinoFFT.h>
#include "esp_adc/adc_continuous.h"
#include "config.h"

#if !defined(ESP_ARDUINO_VERSION_MAJOR) || ESP_ARDUINO_VERSION_MAJOR < 3
#error "Este necesar suportul pentru placi esp32 versiunea 3.x"
#endif

static_assert(BEAT_INTERVAL_MS >= 334, "Cel mult 3 flash-uri pe secunda");

// ADC-ul esantioneaza la 40 kHz, apoi mediem cate 2 esantioane => 20 kHz.
constexpr uint32_t ADC_RATE_HZ = 40000;
constexpr size_t DECIMATION = 2;
constexpr size_t FFT_SIZE = 512;
constexpr size_t HOP = FFT_SIZE / 2;  // o analiza noua la ~13 ms
constexpr size_t RAW_COUNT = HOP * DECIMATION;
constexpr size_t RAW_BYTES = RAW_COUNT * sizeof(adc_digi_output_data_t);
constexpr size_t HISTORY_SIZE = 78;   // ~1 secunda de analize

enum { M_BASS, M_MID, M_TREBLE, M_SILENCE, MATRIX_COUNT };

struct Band {
  float lowHz;
  float highHz;
  float minLevel;
  float level;
  float peak;
  bool on;
};

Band bands[3] = {
  {BASS_LOW_HZ, BASS_HIGH_HZ, BASS_MIN_LEVEL, 0, 0, false},
  {BASS_HIGH_HZ, MID_HIGH_HZ, MID_MIN_LEVEL, 0, 0, false},
  {MID_HIGH_HZ, TREBLE_HIGH_HZ, TREBLE_MIN_LEVEL, 0, 0, false},
};

// Matricile sunt inseriate (DOUT -> DIN), in ordinea din enum-ul de mai sus.
constexpr size_t LED_COUNT = MATRIX_COUNT * LEDS_PER_MATRIX;
CRGB leds[LED_COUNT];
const CRGB matrixColors[MATRIX_COUNT] = {COLOR_BASS, COLOR_MID, COLOR_TREBLE, COLOR_SILENCE};

adc_continuous_handle_t adcHandle = nullptr;
alignas(4) uint8_t rawBuffer[RAW_BYTES];

float samples[FFT_SIZE];
float vReal[FFT_SIZE];
float vImag[FFT_SIZE];
float sampleRate = (float)ADC_RATE_HZ / DECIMATION;
ArduinoFFT<float> FFT(vReal, vImag, FFT_SIZE, sampleRate);

float dcLevel = 0;  // nivelul de repaus al microfonului, ideal ~1900 (0-4095)
float rmsLevel = 0;
bool silent = false;
uint32_t lastSoundMs = 0;

float bassHistory[HISTORY_SIZE];
size_t historyIndex = 0;
size_t historyCount = 0;
float previousBass = 0;
bool flashing = false;
uint32_t lastBeatMs = 0;

// ---------- Audio ----------

void startAdc() {
  adc_unit_t unit;
  adc_channel_t channel;
  ESP_ERROR_CHECK(adc_continuous_io_to_channel(PIN_MIC, &unit, &channel));
  if (unit != ADC_UNIT_1) {
    Serial.println("EROARE: PIN_MIC trebuie sa fie pe ADC1 (GPIO32-39)");
    while (true) delay(1000);
  }

  adc_continuous_handle_cfg_t handleConfig = {};
  handleConfig.max_store_buf_size = RAW_BYTES * 8;
  handleConfig.conv_frame_size = RAW_BYTES;
  ESP_ERROR_CHECK(adc_continuous_new_handle(&handleConfig, &adcHandle));

  adc_digi_pattern_config_t pattern = {};
  pattern.atten = ADC_ATTEN_DB_12;
  pattern.channel = channel;
  pattern.unit = ADC_UNIT_1;
  pattern.bit_width = ADC_BITWIDTH_12;

  adc_continuous_config_t config = {};
  config.pattern_num = 1;
  config.adc_pattern = &pattern;
  config.sample_freq_hz = ADC_RATE_HZ;
  config.conv_mode = ADC_CONV_SINGLE_UNIT_1;
  config.format = ADC_DIGI_OUTPUT_FORMAT_TYPE1;
  ESP_ERROR_CHECK(adc_continuous_config(adcHandle, &config));
  ESP_ERROR_CHECK(adc_continuous_start(adcHandle));
}

// Umple rawBuffer. Intoarce false daca ADC-ul nu trimite date.
bool readRaw() {
  size_t filled = 0;
  while (filled < RAW_BYTES) {
    uint32_t got = 0;
    esp_err_t err = adc_continuous_read(adcHandle, rawBuffer + filled, RAW_BYTES - filled, &got, 100);
    if (err != ESP_OK) return false;
    filled += got;
  }
  return true;
}

// Rata reala poate diferi de cea ceruta, asa ca o masuram la pornire.
void measureSampleRate() {
  for (int i = 0; i < 10; i++) readRaw();  // goleste datele vechi
  const int blocks = 40;
  uint32_t start = micros();
  for (int i = 0; i < blocks; i++) {
    if (!readRaw()) {
      Serial.println("EROARE: ADC-ul nu trimite date");
      return;
    }
  }
  float seconds = (micros() - start) / 1e6f;
  float measured = blocks * HOP / seconds;
  Serial.printf("Rata de esantionare: %.0f Hz\n", measured);
  if (measured > 10000 && measured < 40000) sampleRate = measured;
}

bool readAudio() {
  if (!readRaw()) return false;
  memmove(samples, samples + HOP, HOP * sizeof(float));
  const adc_digi_output_data_t *raw = (const adc_digi_output_data_t *)rawBuffer;
  for (size_t i = 0; i < HOP; i++) {
    float sum = 0;
    for (size_t j = 0; j < DECIMATION; j++) sum += raw[i * DECIMATION + j].type1.data;
    samples[FFT_SIZE - HOP + i] = sum / DECIMATION;
  }
  return true;
}

// ---------- Analiza ----------

void analyze() {
  float mean = 0;
  for (size_t i = 0; i < FFT_SIZE; i++) mean += samples[i];
  mean /= FFT_SIZE;
  dcLevel = mean;

  float energy = 0;
  for (size_t i = 0; i < FFT_SIZE; i++) {
    vReal[i] = samples[i] - mean;  // elimina tensiunea continua a microfonului
    vImag[i] = 0;
    energy += vReal[i] * vReal[i];
  }
  rmsLevel = sqrtf(energy / FFT_SIZE);

  FFT.windowing(FFTWindow::Hann, FFTDirection::Forward);
  FFT.compute(FFTDirection::Forward);
  FFT.complexToMagnitude();

  const float binHz = sampleRate / FFT_SIZE;
  const float decay = expf(-(HOP / sampleRate) / PEAK_DECAY_S);

  for (Band &band : bands) {
    float sum = 0;
    for (size_t bin = 1; bin < FFT_SIZE / 2; bin++) {
      float hz = bin * binHz;
      if (hz < band.lowHz || hz >= band.highHz) continue;
      sum += vReal[bin] * vReal[bin];
    }
    // N/4 = scalarea FFT cu fereastra Hann, ca nivelul sa fie in unitati ADC.
    band.level = sqrtf(sum) / (FFT_SIZE / 4);
    band.peak = max(band.level, band.peak * decay);

    float ratio = band.on ? BAND_OFF_RATIO : BAND_ON_RATIO;
    band.on = band.level > max(band.minLevel, band.peak * ratio);
  }
}

void updateSilence(uint32_t now) {
  // Prag mai mare la iesirea din liniste, ca matricea 4 sa nu palpaie.
  float threshold = silent ? SILENCE_RMS * 1.5f : SILENCE_RMS;
  if (rmsLevel > threshold) {
    lastSoundMs = now;
    silent = false;
  } else if (now - lastSoundMs >= SILENCE_MS) {
    silent = true;
  }
}

void updateBeat(uint32_t now) {
  const float bass = bands[M_BASS].level;

  if (historyCount == HISTORY_SIZE) {
    float average = 0;
    for (float value : bassHistory) average += value;
    average /= HISTORY_SIZE;

    bool beat = bass > average * BEAT_RATIO && bass > BASS_MIN_LEVEL && bass > previousBass;
    if (beat && now - lastBeatMs >= BEAT_INTERVAL_MS) {
      lastBeatMs = now;
      flashing = true;
    }
  } else {
    historyCount++;
  }

  if (flashing && now - lastBeatMs >= FLASH_MS) flashing = false;

  bassHistory[historyIndex] = bass;
  historyIndex = (historyIndex + 1) % HISTORY_SIZE;
  previousBass = bass;
}

// ---------- LED-uri ----------

void fillMatrix(int matrix, const CRGB &color) {
  fill_solid(leds + matrix * LEDS_PER_MATRIX, LEDS_PER_MATRIX, color);
}

void render(uint32_t now) {
  static int lastState = -1;
  static uint32_t lastShowMs = 0;

  int state = 0;
  if (flashing) {
    state = 1 << MATRIX_COUNT;
  } else if (silent) {
    state = 1 << M_SILENCE;
  } else {
    for (int i = 0; i < 3; i++) {
      if (bands[i].on) state |= 1 << i;
    }
  }

  // Trimite la schimbare, plus periodic, pentru a corecta eventuale erori de semnal.
  if (state == lastState && now - lastShowMs < 100) return;
  lastState = state;
  lastShowMs = now;

  for (int m = 0; m < MATRIX_COUNT; m++) {
    CRGB color = CRGB::Black;
    if (flashing) color = CRGB::White;
    else if (state & (1 << m)) color = matrixColors[m];
    fillMatrix(m, color);
  }
  FastLED.show();
}

// Aprinde pe rand fiecare matrice, ca sa verifici conexiunile.
void startupTest() {
  for (int m = 0; m < MATRIX_COUNT; m++) {
    FastLED.clear();
    fillMatrix(m, matrixColors[m]);
    FastLED.show();
    delay(500);
  }
  FastLED.clear(true);
}

void debugPrint(uint32_t now) {
#if DEBUG_SERIAL
  static uint32_t lastPrintMs = 0;
  if (now - lastPrintMs < 200) return;
  lastPrintMs = now;
  Serial.printf("dc:%.0f rms:%.1f bas:%.1f medii:%.1f inalte:%.1f liniste:%d\n",
                dcLevel, rmsLevel, bands[M_BASS].level, bands[M_MID].level, bands[M_TREBLE].level, silent);
#endif
}

void setup() {
  Serial.begin(115200);

  FastLED.addLeds<LED_TYPE, PIN_LEDS, COLOR_ORDER>(leds, LED_COUNT);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MILLIAMPS);

  startupTest();
  startAdc();
  measureSampleRate();
  readAudio();  // umple prima jumatate a ferestrei FFT
  lastSoundMs = millis();
}

void loop() {
  if (!readAudio()) {
    // Fara date audio, nu lasa LED-urile blocate pe alb.
    FastLED.clear(true);
    Serial.println("EROARE: citire ADC esuata");
    delay(200);
    return;
  }
  analyze();

  uint32_t now = millis();
  updateSilence(now);
  updateBeat(now);
  render(now);
  debugPrint(now);
}
