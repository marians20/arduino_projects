#define POWER_RELAY 13
#define SPK_RELAY 12
#define BUTTON 2

int powerRelayState = LOW;
int spkRelayState = LOW;
int spkRelayActualState = LOW;
int canSpeakerStart = 1;
int spkRelayDelay = 3e3;
int spkWaitTime = 0;

int buttonState;
int lastButtonState = LOW;
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;

void togglePower() {
  powerRelayState = !powerRelayState;
  digitalWrite(POWER_RELAY, powerRelayState);
  Serial.printf("Power %s\n", powerRelayState ? "ON": "OFF");
  if(!powerRelayState) {
    spkRelayState = LOW;
    turnSpeaker(LOW);
  } else {
    spkRelayState = HIGH;
    spkWaitTime = millis();
  }
}

// In case of DC detection or other emergency situation the speakers wll be decoupled
void disableSpeaker() {
  canSpeakerStart = 0;
  turnSpeaker(LOW);
}

// To be invoked when DC detection ceases, or emergency situation is over.
// the speakers will be coupled after the delay time
voie enableSpeaker() {
  canSpeakerStart = 1;
  spkWaitTime = millis();
}

void turnSpeaker(int value) {
  spkRelayActualState = value;
  digitalWrite(SPK_RELAY, spkRelayActualState);
  Serial.printf("Speaker %s\n", value ? "ON": "OFF");
}

void checkSpeaker() {
  if(spkRelayState == LOW || spkRelayActualState == HIGH || canSpeakerStart == 0) {
    return;
  }

  if(millis() - spkWaitTime >= spkRelayDelay) {
    turnSpeaker(HIGH);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(POWER_RELAY, OUTPUT);
  pinMode(SPK_RELAY, OUTPUT);
  pinMode(BUTTON, INPUT_PULLDOWN);
  digitalWrite(POWER_RELAY, powerRelayState);
  turnSpeaker(LOW);
  togglePower();
}

void loop() {
  auto reading = digitalRead(BUTTON);
  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if (millis() - lastDebounceTime > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == HIGH) {
        togglePower();
      }
    }
  }

  lastButtonState = reading;
  checkSpeaker();
}
