#include <OneWire.h>
#include <DallasTemperature.h>
#include <Servo.h>
#include <IRremote.h>

// Սենսորների, մուտքերի և կատարող սարքերի pin-եր
#define TEMP_PIN 2      // Ջրի ջերմաստիճանի սենսոր (OneWire / DallasTemperature)
#define LDR_PIN A0      // Լուսավորության սենսոր / ֆոտոռեզիստոր (անալոգային մուտք)
#define POT_PIN A1      // Պոտենցիոմետր՝ լուսավորության կարգավորման % (0..1023)
#define BTN_PIN 4       // Ձեռքով կերակրման կոճակ (միացված է GND-ին, օգտագործվում է INPUT_PULLUP)
#define IR_PIN 3        // Ինֆրակարմիր (IR) ընդունիչ

#define SERVO_PIN 10    // Կերակրիչի սերվո շարժիչ
#define WARN_LED 6      // Ահազանգի LED (Pin 6՝ վառ է մնում, մինչև կարգավորվի)
#define LIGHT_LED 7     // Լուսավորության LED (Pin 7, միանում է նաև feed-ի ժամանակ)

OneWire oneWire(TEMP_PIN);
DallasTemperature tempSensor(&oneWire);
Servo lidServo;

// Կարգավորումների և վիճակի փոփոխականներ
float maxTemp = 27.5;
bool lightState = false;
bool warnLatched = false; // Պահում է WARN_LED-ի վառ մնալու վիճակը, մինչև կարգավորվի
int overallFeed = 0;    // Ընդհանուր կերակրումներ (Button + Remote + Node-RED)
int buttonFeed = 0;     // Միայն կոճակով կերակրումներ
int remoteFeed = 0;     // Միայն IR պուլտով կերակրումներ

// Կոճակի debounce-ի և Serial-ով ուղարկման ժամանակաչափի փոփոխականներ
int lastBtnState = HIGH;
unsigned long lastBtnTime = 0;
const unsigned long btnDebounceMs = 250;
unsigned long prevSend = 0;

void setup() {
  Serial.begin(9600);

  pinMode(WARN_LED, OUTPUT);
  pinMode(LIGHT_LED, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  digitalWrite(WARN_LED, LOW);
  digitalWrite(LIGHT_LED, LOW);

  tempSensor.begin();

  lidServo.attach(SERVO_PIN);
  lidServo.write(0);

  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);
}

// Կարդում է ջրի ջերմաստիճանը °C-ով; սենսորի անջատված լինելու դեպքում վերադարձնում է -127.0
float getWaterTemp() {
  tempSensor.requestTemperatures();
  float c = tempSensor.getTempCByIndex(0);
  if (c == DEVICE_DISCONNECTED_C) return -127.0;
  return c;
}

// Վերածում է անալոգային արժեքը (0..1023) տոկոսի (0..100)՝ սահմանափակելով միջակայքը
int mapToPercent(int raw) {
  int p = map(raw, 0, 1023, 0, 100);
  if (p < 0) p = 0;
  if (p > 100) p = 100;
  return p;
}

// Թարմացնում է WARN_LED-ի ֆիքսված վիճակը՝ վառ է մնում, մինչև ջերմաստիճանը և լույսը կարգավորվեն
void updateWarnLed(float temp, int pctLight, int pctPot) {
  bool overHeat = (temp > -100.0 && temp >= maxTemp);
  bool lowLight = (pctLight < pctPot);

  if (overHeat || lowLight) {
    warnLatched = true;
  } else {
    // Հանգցնում ենք միայն երբ խնդիրը վերացած է (ջերմաստիճանը նորմալ է և LIGHT_PCT >= POT_PCT)
    warnLatched = false;
  }

  digitalWrite(WARN_LED, warnLatched ? HIGH : LOW);
}

// Պտտում է կերակրիչի կափարիչը, միացնում Pin 7-ը (LIGHT_LED) կերակրման ընթացքում և ավելացնում հաշվիչը
void feedFish() {
  bool prevLight = lightState;

  digitalWrite(LIGHT_LED, HIGH);
  lightState = true;

  lidServo.write(90);
  delay(800);
  lidServo.write(0);
  delay(400);

  // Վերականգնում ենք լույսի նախորդ վիճակը (եթե ուզես մնա միացված, ջնջիր ստորև 2 տողը)
  lightState = prevLight;
  digitalWrite(LIGHT_LED, lightState ? HIGH : LOW);

  overallFeed++;
}

// Ստուգում է ֆիզիկական կոճակի սեղմումը (INPUT_PULLUP-ի պատճառով սեղմված վիճակը LOW է)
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

// Ստուգում է IR հեռակառավարման ազդանշանները
void checkIr() {
  if (!IrReceiver.decode()) return;
  if (IrReceiver.decodedIRData.command != 0) {
    remoteFeed++;
    feedFish();
  }
  IrReceiver.resume();
}

// Մշակում է Node-RED-ից Serial-ով ստացվող հրամանները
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

  // Յուրաքանչյուր 2 վայրկյանը մեկ թարմացնում ենք վիճակները և ուղարկում տողը
  if (millis() - prevSend >= 2000) {
    prevSend = millis();

    float temp = getWaterTemp();
    int rawLight = analogRead(LDR_PIN);
    int pctLight = mapToPercent(rawLight);

    int rawPot = analogRead(POT_PIN);
    int pctPot = mapToPercent(rawPot); // Լուսավորության կարգավորման % (0..100)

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