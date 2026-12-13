#include <OneWire.h>
#include <DallasTemperature.h>
#include <Servo.h>
#include <IRremote.h>

#define TEMP_PIN 2
#define LDR_PIN A0
#define POT_PIN A1
#define BTN_PIN 4
#define IR_PIN 3

#define SERVO_PIN 10
#define WARN_LED 6
#define LIGHT_LED 7

OneWire oneWire(TEMP_PIN);
DallasTemperature tempSensor(&oneWire);
Servo lidServo;

float maxTemp = 27.5;
bool lightState = false;
bool warnLatched = false; // Keeps warning LED on until both temp and light recover
int overallFeed = 0;
int buttonFeed = 0;
int remoteFeed = 0;

int lastBtnState = HIGH;
unsigned long lastBtnTime = 0;
const unsigned long btnDebounceMs = 250;
unsigned long prevSend = 0;

void setup() {
  Serial.begin(9600);

  pinMode(WARN_LED, OUTPUT);
  pinMode(LIGHT_LED, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP); // Active-LOW button wired to GND

  digitalWrite(WARN_LED, LOW);
  digitalWrite(LIGHT_LED, LOW);

  tempSensor.begin();

  lidServo.attach(SERVO_PIN);
  lidServo.write(0);

  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);
}

float getWaterTemp() {
  tempSensor.requestTemperatures();
  float c = tempSensor.getTempCByIndex(0);
  if (c == DEVICE_DISCONNECTED_C) return -127.0; // Fallback value when sensor is disconnected
  return c;
}

int mapToPercent(int raw) {
  int p = map(raw, 0, 1023, 0, 100);
  if (p < 0) p = 0;
  if (p > 100) p = 100;
  return p;
}

void updateWarnLed(float temp, int pctLight, int pctPot) {
  bool overHeat = (temp > -100.0 && temp >= maxTemp);
  bool lowLight = (pctLight < pctPot);

  if (overHeat || lowLight) {
    warnLatched = true;
  } else {
    warnLatched = false;
  }

  digitalWrite(WARN_LED, warnLatched ? HIGH : LOW);
}

void feedFish() {
  bool prevLight = lightState; // Restore previous light state after feeding

  digitalWrite(LIGHT_LED, HIGH);
  lightState = true;

  lidServo.write(90);
  delay(800);
  lidServo.write(0);
  delay(400);

  lightState = prevLight;
  digitalWrite(LIGHT_LED, lightState ? HIGH : LOW);

  overallFeed++;
}

void checkButton() {
  int reading = digitalRead(BTN_PIN);
  unsigned long now = millis();

  if (reading == LOW && lastBtnState == HIGH && (now - lastBtnTime >= btnDebounceMs)) {
    lastBtnTime = now;
    buttonFeed++;
    feedFish();
  }

  lastBtnState = reading;
}

void checkIr() {
  if (!IrReceiver.decode()) return;
  if (IrReceiver.decodedIRData.command != 0) { // Ignore zero/noise frames
    remoteFeed++;
    feedFish();
  }
  IrReceiver.resume();
}

void checkSerial() {
  if (!Serial.available()) return;

  String msg = Serial.readStringUntil('\n');
  msg.trim();
  if (msg == "") return;

  if (msg == "FEED") {
    feedFish();
  } else if (msg == "LIGHT:ON") {
    lightState = true;
    digitalWrite(LIGHT_LED, HIGH);
  } else if (msg == "LIGHT:OFF") {
    lightState = false;
    digitalWrite(LIGHT_LED, LOW);
  } else if (msg.startsWith("TEMP_MAX:")) {
    float val = msg.substring(9).toFloat(); // Parse threshold after "TEMP_MAX:"
    if (val >= 10.0 && val <= 45.0) {
      maxTemp = val;
    }
  } else if (msg == "RESET") {
    overallFeed = 0;
    buttonFeed = 0;
    remoteFeed = 0;
    maxTemp = 27.5;
    lightState = false;
    warnLatched = false;
    digitalWrite(LIGHT_LED, LOW);
    digitalWrite(WARN_LED, LOW);
  }
}

void loop() {
  checkButton();
  checkIr();
  checkSerial();

  if (millis() - prevSend >= 2000) { // Send telemetry frame every 2 seconds
    prevSend = millis();

    float temp = getWaterTemp();
    int rawLight = analogRead(LDR_PIN);
    int pctLight = mapToPercent(rawLight);

    int rawPot = analogRead(POT_PIN);
    int pctPot = mapToPercent(rawPot);

    updateWarnLed(temp, pctLight, pctPot);

    Serial.print("TEMP:");
    Serial.print(temp, 2);
    Serial.print(";LIGHT_PCT:");
    Serial.print(pctLight);
    Serial.print(";LIGHT_ON:");
    Serial.print(lightState ? 1 : 0);
    Serial.print(";POT_PCT:");
    Serial.print(pctPot);
    Serial.print(";BUTTON_FEED:");
    Serial.print(buttonFeed);
    Serial.print(";REMOTE_FEED:");
    Serial.print(remoteFeed);
    Serial.print(";OVERALL_FEED:");
    Serial.println(overallFeed);
  }
}