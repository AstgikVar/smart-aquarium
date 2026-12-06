#include <OneWire.h>
#include <DallasTemperature.h>
#include <Servo.h>
#include <IRremote.h>

#define TEMP_PIN 2
#define LDR_PIN A0
#define IR_PIN 11
#define SERVO_PIN 9
#define LIGHT_LED 6
#define WARN_LED 7

OneWire oneWire(TEMP_PIN);
DallasTemperature tempSensor(&oneWire);
Servo lidServo;

float maxTemp = 27.5;
bool lightState = false;
int feedCounter = 0;
unsigned long prevSend = 0;

void setup() {
  Serial.begin(9600);

  pinMode(LIGHT_LED, OUTPUT);
  pinMode(WARN_LED, OUTPUT);
  digitalWrite(LIGHT_LED, LOW);
  digitalWrite(WARN_LED, LOW);

  tempSensor.begin();
  lidServo.attach(SERVO_PIN);
  lidServo.write(0);

  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);
}

float getWaterTemp() {
  tempSensor.requestTemperatures();
  float c = tempSensor.getTempCByIndex(0);
  if (c == DEVICE_DISCONNECTED_C) return -127.0;
  return c;
}

int getLightPercent(int raw) {
  int p = map(raw, 0, 1023, 0, 100);
  if (p < 0) p = 0;
  if (p > 100) p = 100;
  return p;
}

void feedFish() {
  lidServo.write(90);
  delay(750);
  lidServo.write(0);
  feedCounter++;
}

void checkIr() {
  if (!IrReceiver.decode()) return;
  if (IrReceiver.decodedIRData.command != 0) {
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
    float val = msg.substring(9).toFloat();
    if (val >= 10.0 && val <= 45.0) {
      maxTemp = val;
    }
  } else if (msg == "RESET") {
    feedCounter = 0;
    maxTemp = 27.5;
    lightState = false;
    digitalWrite(LIGHT_LED, LOW);
    digitalWrite(WARN_LED, LOW);
  }
}

void loop() {
  checkIr();
  checkSerial();

  if (millis() - prevSend >= 2000) {
    prevSend = millis();

    float temp = getWaterTemp();
    int rawLight = analogRead(LDR_PIN);
    int pctLight = getLightPercent(rawLight);

    bool overHeat = (temp > -100.0 && temp >= maxTemp);
    digitalWrite(WARN_LED, overHeat ? HIGH : LOW);

    Serial.print("TEMP:");
    Serial.print(temp, 2);
    Serial.print(";LIGHT_RAW:");
    Serial.print(rawLight);
    Serial.print(";LIGHT_PCT:");
    Serial.print(pctLight);
    Serial.print(";THRESHOLD:");
    Serial.print(maxTemp, 1);
    Serial.print(";LIGHT_ON:");
    Serial.print(lightState ? 1 : 0);
    Serial.print(";FEEDS:");
    Serial.print(feedCounter);
    Serial.print(";ALERT:");
    Serial.println(overHeat ? 1 : 0);
  }
}