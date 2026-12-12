#include <OneWire.h>
#include <DallasTemperature.h>
#include <IRremote.hpp>
#include <Servo.h>

// Պիների սահմանում
#define TEMP_PIN 2
#define IR_PIN 3
#define RED_LED_PIN 6
#define YELLOW_LED_PIN 7
#define SERVO_PIN 10
#define LDR_PIN A0

OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);
Servo feederServo;

bool manualYellow = false;
bool manualRed = false;
unsigned long lastTelemetryTime = 0;
const unsigned long telemetryInterval = 1000;

void feedFish() {
  Serial.println(">>> ACTION: Feeding fish...");
  digitalWrite(YELLOW_LED_PIN, HIGH);
  feederServo.write(90);
  delay(800);
  feederServo.write(0);
  delay(400);
  if (!manualYellow) {
    digitalWrite(YELLOW_LED_PIN, LOW);
  }
  Serial.println(">>> ACTION: Feeding done");
}

void setup() {
  Serial.begin(9600);

  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  feederServo.attach(SERVO_PIN);

  sensors.begin();
  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);

  feederServo.attach(SERVO_PIN);
  feederServo.write(0);

  digitalWrite(RED_LED_PIN, HIGH);
  digitalWrite(YELLOW_LED_PIN, HIGH);
  feederServo.write(90);
  delay(800);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(YELLOW_LED_PIN, LOW);
  feederServo.write(0);

  Serial.println("=== Smart Aquarium Started ===");
}

void loop() {
  // 1. Հրամանների ընդունում Node-RED-ից (Serial)
  while (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'F' || cmd == 'f') {
      feedFish();
    } else if (cmd == 'Y' || cmd == 'y') {
      manualYellow = !manualYellow;
      digitalWrite(YELLOW_LED_PIN, manualYellow ? HIGH : LOW);
      Serial.print(">>> Yellow LED manual: ");
      Serial.println(manualYellow ? "ON" : "OFF");
    } else if (cmd == 'R' || cmd == 'r') {
      manualRed = !manualRed;
      digitalWrite(RED_LED_PIN, manualRed ? HIGH : LOW);
      Serial.print(">>> Red LED manual: ");
      Serial.println(manualRed ? "ON" : "OFF");
    }
  }

  // 2. Սենսորների տվյալների ուղարկում յուրաքանչյուր 1 վայրկյանը մեկ
  if (millis() - lastTelemetryTime >= telemetryInterval) {
    lastTelemetryTime = millis();

    sensors.requestTemperatures();
    float tempC = sensors.getTempCByIndex(0);
    int lightValue = analogRead(LDR_PIN);

    Serial.print("Temp: ");
    Serial.print(tempC);
    Serial.print(" C  |  Light (LDR): ");
    Serial.println(lightValue);

    // Ավտոմատ կարմիր LED զգուշացում > 30°C դեպքում (եթե ձեռքով չի միացված)
    if (!manualRed) {
      digitalWrite(RED_LED_PIN, (tempC > 30.0) ? HIGH : LOW);
    }
  }

  // 3. IR վահանակի ստուգում
  if (IrReceiver.decode()) {
    if (IrReceiver.decodedIRData.command != 0) {
      Serial.print(">>> IR Button Code (HEX): 0x");
      Serial.println(IrReceiver.decodedIRData.command, HEX);

      if (IrReceiver.decodedIRData.command == 0x47) {
        feedFish();
      }
    }
    IrReceiver.resume();
  }
}