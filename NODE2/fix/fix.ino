#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// JSN-SR04T
#define TRIG_PIN 32
#define ECHO_PIN 33

// LoRa AS32 UART
#define RXD2 16
#define TXD2 17
#define M0   25
#define M1   26

// Servo
#define SERVO_PIN 14
Servo myservo;

// LED + Buzzer
#define LED_XANH  27
#define LED_VANG  12
#define LED_DO    13
#define BUZZER    15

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

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(LED_XANH, OUTPUT);
  pinMode(LED_VANG, OUTPUT);
  pinMode(LED_DO, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(LED_XANH, LOW);
  digitalWrite(LED_VANG, LOW);
  digitalWrite(LED_DO, LOW);
  digitalWrite(BUZZER, LOW);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("  He thong Ngap ");
  lcd.setCursor(0, 1);
  lcd.print("   Dang khoi dong");
  delay(2000);
  lcd.clear();

  myservo.attach(SERVO_PIN);
  myservo.write(0);
  delay(500);
  myservo.detach();
}

float getDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  return duration * 0.034 / 2;
}

void sendToGateway(String msg) {
  Serial2.write(destHigh);
  Serial2.write(destLow);
  Serial2.write(channel);
  Serial2.print(msg);
}

void loop() {
  float distance = getDistanceCM();
  Serial.print("Water Level Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Muc nuoc:");
  lcd.setCursor(10, 0);
  lcd.print(distance, 1);
  lcd.print("cm");

  digitalWrite(LED_XANH, LOW);
  digitalWrite(LED_VANG, LOW);
  digitalWrite(LED_DO, LOW);
  digitalWrite(BUZZER, LOW);

  sendToGateway("NODE2: WATERLEVEL=" + String(distance, 2));

  if (distance < 30.0) { // Ngập 100%
    sendToGateway("NODE2: MUC 2 - Ngap lut 100%!");
    lcd.setCursor(0, 1);
    lcd.print("Ngap lut 100%!!!");
    digitalWrite(LED_DO, HIGH);

    myservo.attach(SERVO_PIN);
    myservo.write(90);
    delay(500);
    myservo.detach();

    digitalWrite(BUZZER, HIGH);
    delay(5000);
    digitalWrite(BUZZER, LOW);

  } else if (distance < 40.0) { // Ngập 50%
    sendToGateway("NODE2: MUC 1 - Ngap lut 50%!");
    lcd.setCursor(0, 1);
    lcd.print("Ngap lut 50%!   ");
    digitalWrite(LED_VANG, HIGH);

    myservo.attach(SERVO_PIN);
    myservo.write(45);
    delay(500);
    myservo.detach();

    for (int i = 0; i < 5; i++) {
      digitalWrite(BUZZER, HIGH);
      delay(500);
      digitalWrite(BUZZER, LOW);
      delay(500);
    }

  } else { // An toàn
    lcd.setCursor(0, 1);
    lcd.print("An toan         ");
    digitalWrite(LED_XANH, HIGH);

    myservo.attach(SERVO_PIN);
    myservo.write(0);
    delay(200);
    myservo.detach();
  }

  delay(1000);
}
