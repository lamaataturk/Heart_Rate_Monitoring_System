#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "MAX30100_PulseOximeter.h"

#define REPORTING_PERIOD_MS 800

LiquidCrystal_I2C lcd(0x27, 16, 2);
PulseOximeter pox;

// 🔥 ADDED PINS
const int greenLED = 6;
const int redLED = 7;
const int buzzer = 9;

uint32_t lastReport = 0;
uint32_t beatTime = 0;

bool wasReading = false;

float bpm = 0;
float spo2 = 0;

float lastBPM = 0;
float lastSpO2 = 0;

// Heart icon
byte heart[8] = {
  B00000,
  B01010,
  B11111,
  B11111,
  B11111,
  B01110,
  B00100,
  B00000
};

// Small heart / heartbeat off frame
byte smallHeart[8] = {
  B00000,
  B00000,
  B01010,
  B01110,
  B01110,
  B00100,
  B00000,
  B00000
};

// Smile icon
byte smile[8] = {
  B00000,
  B01010,
  B01010,
  B00000,
  B10001,
  B01110,
  B00000,
  B00000
};

// sad icon
byte sad[8] = {
  B00000,
  B01010,
  B01010,
  B00000,
  B00000,
  B01110,
  B10001,
  B00000
};

// Waiting/loading icon
byte waitIcon[8] = {
  B11111,
  B10001,
  B01010,
  B00100,
  B01010,
  B10001,
  B11111,
  B00000
};

void onBeatDetected() {
  beatTime = millis();
  Serial.println("❤️ Beat detected");
}

void setup() {
  Serial.begin(9600);

  // 🔥 ADDED SETUP
  pinMode(greenLED, OUTPUT);
  pinMode(redLED, OUTPUT);
  pinMode(buzzer, OUTPUT);

  digitalWrite(greenLED, LOW);
  digitalWrite(redLED, LOW);
  noTone(buzzer);

  lcd.init();
  lcd.backlight();

  lcd.createChar(0, heart);
  lcd.createChar(1, smallHeart);
  lcd.createChar(2, smile);
  lcd.createChar(3, sad);
  lcd.createChar(4, waitIcon);

  lcd.setCursor(0, 0);
  lcd.print("Health Monitor");
  lcd.setCursor(15, 0);
  lcd.write(byte(0));
  lcd.setCursor(0, 1);
  lcd.print("Starting");
  for (int i = 0; i < 3; i++) {
    lcd.print(".");
    delay(500);
  }

  if (!pox.begin()) {
    Serial.println("❌ MAX30100 FAILED");

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.write(byte(3));
    lcd.print(" Sensor Error");
    lcd.setCursor(0, 1);
    lcd.print("Check Wiring");

    // 🔥 ADDED ERROR ALERT
    digitalWrite(redLED, HIGH);
    tone(buzzer, 1000);

    while (1);
  }

  Serial.println("✅ MAX30100 READY");

  pox.setIRLedCurrent(MAX30100_LED_CURR_7_6MA);
  pox.setOnBeatDetectedCallback(onBeatDetected);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Place Finger");
  lcd.setCursor(15, 0);
  lcd.write(byte(4));
  lcd.setCursor(0, 1);
  lcd.print("Waiting...");
}

void loop() {
  pox.update();

  if (millis() - lastReport > REPORTING_PERIOD_MS) {

    float rawBPM = pox.getHeartRate();
    float rawSpO2 = pox.getSpO2();

    if (rawBPM > 40 && rawBPM < 180) {
      bpm = (0.7 * lastBPM) + (0.3 * rawBPM);
      lastBPM = bpm;
    }

    if (rawSpO2 > 80 && rawSpO2 <= 100) {
      spo2 = (0.7 * lastSpO2) + (0.3 * rawSpO2);
      lastSpO2 = spo2;
    }

    Serial.print("📊 BPM: ");
    Serial.print(bpm);
    Serial.print(" | 🫁 SpO2: ");
    Serial.println(spo2);

    bool valid = (bpm > 45 && bpm < 150 && spo2 > 85);

    if (valid) {
      wasReading = true;

      lcd.setCursor(0, 0);
      lcd.print("BPM:");
      lcd.print((int)bpm);
      lcd.print("   ");

      lcd.setCursor(9, 0);
      lcd.print("O2:");
      lcd.print((int)spo2);
      lcd.print("% ");

      lcd.setCursor(15, 0);
      if (millis() - beatTime < 300) {
        lcd.write(byte(0));
      } else {
        lcd.write(byte(1));
      }

      lcd.setCursor(0, 1);

      if (bpm >= 60 && bpm <= 100 && spo2 >= 95) {
        lcd.write(byte(2));
        lcd.print(" Status:NORMAL ");
        Serial.println("Status: NORMAL");

        // 🔥 ADDED NORMAL STATE
        digitalWrite(greenLED, HIGH);
        digitalWrite(redLED, LOW);
        noTone(buzzer);

      } else {
        lcd.write(byte(3));
        lcd.print(" Status:WARNING  ");
        Serial.println(" Status: WARNING");

        // 🔥 ADDED WARNING STATE
        digitalWrite(greenLED, LOW);
        digitalWrite(redLED, HIGH);
        tone(buzzer, 1000);
      }
    } 
    else {
      if (wasReading) {
        Serial.println("Finger removed");

        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("No Signal");
        lcd.setCursor(15, 0);
        lcd.write(byte(3));
        lcd.setCursor(0, 1);
        lcd.print("Goodbye ");
        lcd.write(byte(0));
        delay(2000);

        wasReading = false;
      }

      // 🔥 ADDED IDLE OFF
      digitalWrite(greenLED, LOW);
      digitalWrite(redLED, LOW);
      noTone(buzzer);

      lcd.setCursor(0, 0);
      lcd.print("Place Finger   ");
      lcd.setCursor(15, 0);
      lcd.write(byte(4));
      lcd.setCursor(0, 1);
      lcd.print("Waiting...     ");
    }

    lastReport = millis();
  }
}