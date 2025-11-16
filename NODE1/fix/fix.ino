#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// LCD I2C 16x2
LiquidCrystal_I2C lcd(0x27, 16, 2);

#define RXD2 16
#define TXD2 17
#define M0   25
#define M1   26
#define coi  15
#define VIBRATION_PIN 34

// Biến điều khiển
bool satLoDetected = false;
unsigned long lastSatLoTime = 0;
const unsigned long satLoDuration = 5000;  // 5 giây cảnh báo

bool buzzerState = false;
unsigned long lastBeepTime = 0;
const unsigned long beepInterval = 300;    // 300ms bíp

// Địa chỉ đích (Gateway)
byte destHigh = 0x00;
byte destLow  = 0x00;
byte channel  = 0x17; // channel 23

void setup() {
  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);

  pinMode(M0, OUTPUT);
  pinMode(M1, OUTPUT);
  digitalWrite(M0, LOW);
  digitalWrite(M1, LOW);

  pinMode(VIBRATION_PIN, INPUT);
  pinMode(coi, OUTPUT);
  digitalWrite(coi, LOW);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("SAT LO SENSOR");
  lcd.setCursor(0, 1);
  lcd.print("Dang khoi dong...");
  delay(2000);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Canh bao sat lo:");
  Serial.println("Node 1 Ready");
}

void sendToGateway(String msg) {
  Serial2.write(destHigh);
  Serial2.write(destLow);
  Serial2.write(channel);
  Serial2.print(msg);
}

void loop() {
  int vibration = digitalRead(VIBRATION_PIN);
  unsigned long currentMillis = millis();

  if (vibration == HIGH) {
    if (!satLoDetected) {
      String msg = "NODE1: CANH BAO SAT LO!";
      sendToGateway(msg);
      Serial.println("Sent: " + msg);

      satLoDetected = true;
      lastSatLoTime = currentMillis;
    }
    lcd.setCursor(0, 1);
    lcd.print("Phat hien sat lo ");
  }

  if (satLoDetected) {
    if (currentMillis - lastBeepTime >= beepInterval) {
      buzzerState = !buzzerState;
      digitalWrite(coi, buzzerState ? HIGH : LOW);
      lastBeepTime = currentMillis;
    }
    if (currentMillis - lastSatLoTime >= satLoDuration) {
      satLoDetected = false;
      digitalWrite(coi, LOW);
      buzzerState = false;
      lcd.setCursor(0, 1);
      lcd.print("Binh thuong      ");
    }
  } else {
    digitalWrite(coi, LOW);
  }

  delay(100);
}
