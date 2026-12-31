const int buzzerPin = 18; // Pinul la care este conectat buzzer-ul

// Array de frecvențe (în Hz) și durata fiecărei frecvențe (în ms)
const int melody[][2] = {
  {2500, 100}, {3000, 150}, {2700, 100}, {3200, 80}, {2900, 120}, 
  {3500, 100}, {0, 100},   // Pauză scurtă
  {2700, 80},  {3100, 120}, {2800, 100}, {3300, 150}, {3000, 100}
};

const int melodyLength = sizeof(melody) / sizeof(melody[0]);

void setup() {
  pinMode(buzzerPin, OUTPUT);
}

void loop() {
  for (int i = 0; i < melodyLength; i++) {
    int frequency = melody[i][0];
    int duration = melody[i][1];

    if (frequency == 0) {
      delay(duration); // Pauză
    } else {
      playTone(frequency, duration);
    }
  }
  delay(500); // Pauză între ciclurile melodiei
}

void playTone(int frequency, int duration) {
  int period = 1000000 / frequency; // Perioada semnalului PWM în microsecunde
  int halfPeriod = period / 2;     // Jumătate de perioadă

  unsigned long startTime = millis();
  while (millis() - startTime < duration) {
    digitalWrite(buzzerPin, HIGH);
    delayMicroseconds(halfPeriod);
    digitalWrite(buzzerPin, LOW);
    delayMicroseconds(halfPeriod);
  }
}

void playToneWithFadeOut(int frequency, int duration) {
  int period = 1000000 / frequency; // Perioada semnalului PWM în microsecunde
  int halfPeriod = period / 2;     // Jumătate de perioadă

  unsigned long startTime = millis();
  int fadeSteps = 20;              // Numărul de pași pentru fade-out
  int stepDuration = duration / fadeSteps;

  for (int i = 0; i < fadeSteps; i++) {
    int dutyCycle = 255 - (i * (255 / fadeSteps)); // Scăderea intensității
    analogWrite(buzzerPin, dutyCycle);            // Aplicație semnal PWM

    unsigned long stepStartTime = millis();
    while (millis() - stepStartTime < stepDuration) {
      digitalWrite(buzzerPin, HIGH);
      delayMicroseconds(halfPeriod);
      digitalWrite(buzzerPin, LOW);
      delayMicroseconds(halfPeriod);
    }
  }
}
