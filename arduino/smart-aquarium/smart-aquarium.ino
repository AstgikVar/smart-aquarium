#include <OneWire.h>
#include <DallasTemperature.h>
#include <IRremote.hpp>
#include <Servo.h>

// Պիների սահմանում
#define TEMP_PIN 2
#define IR_PIN 3
#define RED_LED_PIN 6
#define YELLOW_LED_PIN 7
#define SERVO_PIN 9
#define LDR_PIN A0

OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);
Servo feederServo;

void setup() {
  Serial.begin(9600);
  
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  
  sensors.begin();
  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);
  
  feederServo.attach(SERVO_PIN);
  feederServo.write(0); // Սկզբնական դիրք (0 աստիճան)

  // LED-ների և սերվոյի արագ ստուգում միացնելիս
  digitalWrite(RED_LED_PIN, HIGH);
  digitalWrite(YELLOW_LED_PIN, HIGH);
  feederServo.write(90);
  delay(800);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(YELLOW_LED_PIN, LOW);
  feederServo.write(0);

  Serial.println("=== Smart Aquarium Test Started ===");

}

void loop() {
  // 1. Կարդում ենք ջերմաստիճանը և լույսը
  sensors.requestTemperatures();
  float tempC = sensors.getTempCByIndex(0);
  int lightValue = analogRead(LDR_PIN);

  Serial.print("Temp: ");
  Serial.print(tempC);
  Serial.print(" C  |  Light (LDR): ");
  Serial.println(lightValue);

  // 2. Ստուգում ենք՝ արդյոք IR վահանակից կոճակ է սեղմվել
  if (IrReceiver.decode()) {
    if (IrReceiver.decodedIRData.command != 0) {
      Serial.print(">>> IR Button Code (HEX): 0x");
      Serial.println(IrReceiver.decodedIRData.command, HEX);
    }
    IrReceiver.resume();
  }

  // Կարմիր LED՝ զգուշացում, երբ ջերմաստիճանը 30°C-ից բարձր է
if (tempC > 30.0) {
  digitalWrite(RED_LED_PIN, HIGH);
} else {
  digitalWrite(RED_LED_PIN, LOW);
}

// 2. Ստուգում ենք՝ արդյոք IR վահանակից կոճակ է սեղմվել
if (IrReceiver.decode()) {
  if (IrReceiver.decodedIRData.command != 0) {
    Serial.print(">>> IR Button Code (HEX): 0x");
    Serial.println(IrReceiver.decodedIRData.command, HEX);

    // Եթե սեղմվել է 0x47 կոճակը՝ կերակրման շարժում + դեղին LED
    if (IrReceiver.decodedIRData.command == 0x47) 
    {
      digitalWrite(YELLOW_LED_PIN, HIGH);
      feederServo.write(90);
      delay(800);
      feederServo.write(0);
      delay(400);
      digitalWrite(YELLOW_LED_PIN, LOW);
    }
  }
  IrReceiver.resume();
}

  delay(1000);
}