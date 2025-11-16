#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <WiFi.h>
#include "time.h"

// ====== Blynk ======
#define BLYNK_TEMPLATE_ID "TMPL68RgZF4Jd"
#define BLYNK_TEMPLATE_NAME "DATN"
#define BLYNK_AUTH_TOKEN "RbIbeDywrQI2bMSujFMLTb7hHaJXfbuQ"
#include <BlynkSimpleEsp32.h>

// TFT
#define TFT_CS     5
#define TFT_RST    22
#define TFT_DC     21
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// LoRa Serial
#define RXD2 16
#define TXD2 17
#define M0   25
#define M1   26
#define coi  15

// WiFi
const char* ssid = "Redmi_NKTung";
const char* password = "hoibacthinh";
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600; // GMT+7
const int daylightOffset_sec = 0;

// Cảnh báo
bool satLoDetected = false;
bool ngapLutLevel1 = false;
bool ngapLutLevel2 = false;
float waterLevel = 0.0;

unsigned long lastSatLoTime = 0;
unsigned long lastNgapLut1Time = 0;
unsigned long lastNgapLut2Time = 0;
const unsigned long warningDuration = 10000; // 10s

// Buzzer
unsigned long lastBeepTime = 0;
bool buzzerState = false;
const unsigned long beepInterval = 300; // 300ms

// Thời gian thực
unsigned long lastTimeUpdate = 0;
const unsigned long timeUpdateInterval = 1000;

void setup() {
  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);

  pinMode(M0, OUTPUT); pinMode(M1, OUTPUT);
  digitalWrite(M0, LOW); digitalWrite(M1, LOW);
  pinMode(coi, OUTPUT); digitalWrite(coi, LOW);

  // TFT
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(0);
  drawHeader("TRUNG TAM CANH BAO");

  // Kết nối WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  // Khởi động Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);

  // NTP
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  updateDisplay(); // Hiển thị ban đầu
}

void loop() {
  Blynk.run(); // Blynk phải chạy liên tục

  // ==== ĐỌC TỪ LORA ====
  if (Serial2.available()) {
    String input = Serial2.readStringUntil('\n');  // đọc 1 dòng đến khi gặp xuống dòng
    input.trim();  // xóa ký tự thừa (space, \r, \n)

    if (input.length() > 0) {
      Serial.println("Received: " + input);

      if (input.startsWith("NODE1:")) {
        satLoDetected = true;
        lastSatLoTime = millis();
      } 
      else if (input.startsWith("NODE2: MUC 1 - Ngap lut 50%!")) {
        ngapLutLevel1 = true;
        lastNgapLut1Time = millis();
      } 
      else if (input.startsWith("NODE2: MUC 2 - Ngap lut 100%!")) {
        ngapLutLevel2 = true;
        lastNgapLut2Time = millis();
      } 
      else if (input.startsWith("NODE2: WATERLEVEL=")) {
        int idx = input.indexOf('=');
        if (idx != -1) {
          waterLevel = input.substring(idx + 1).toFloat();
        }
      }

      // Cập nhật sau khi xử lý xong 1 bản tin
      updateDisplay();
      updateBlynk();
    }
  }

  // ==== Reset cờ cảnh báo sau 10s ====
  if (satLoDetected && millis() - lastSatLoTime > warningDuration) {
    satLoDetected = false;
    updateDisplay();
    updateBlynk();
  }
  if (ngapLutLevel1 && millis() - lastNgapLut1Time > warningDuration) {
    ngapLutLevel1 = false;
    updateDisplay();
    updateBlynk();
  }
  if (ngapLutLevel2 && millis() - lastNgapLut2Time > warningDuration) {
    ngapLutLevel2 = false;
    updateDisplay();
    updateBlynk();
  }

  // ==== Còi bíp khi có cảnh báo ====
  if (satLoDetected || ngapLutLevel1 || ngapLutLevel2) {
    unsigned long currentMillis = millis();
    if (currentMillis - lastBeepTime >= beepInterval) {
      buzzerState = !buzzerState;
      digitalWrite(coi, buzzerState ? HIGH : LOW);
      lastBeepTime = currentMillis;
    }
  } else {
    digitalWrite(coi, LOW);
    buzzerState = false;
  }

  // ==== Cập nhật thời gian liên tục ====
  if (millis() - lastTimeUpdate >= timeUpdateInterval) {
    updateTimeOnly();
    lastTimeUpdate = millis();
  }
}

// ======= Gửi dữ liệu lên Blynk =======
void updateBlynk() {
  Blynk.virtualWrite(V0, waterLevel);
  Blynk.virtualWrite(V1, satLoDetected ? 1 : 0);
  Blynk.virtualWrite(V2, ngapLutLevel1 ? 1 : 0);
  Blynk.virtualWrite(V3, ngapLutLevel2 ? 1 : 0);
}

// ======= HIỂN THỊ MÀN HÌNH =======
void drawHeader(const char* title) {
  tft.fillScreen(ST77XX_BLACK);
  tft.fillRect(0, 0, 128, 20, ST77XX_BLUE);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(10, 6);
  tft.println(title);
  tft.drawRect(0, 0, 128, 160, ST77XX_WHITE);
}

void updateDisplay() {
  tft.fillRect(0, 20, 128, 140, ST77XX_BLACK);

  // Thời gian
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(10, 25);
  tft.println(getTimeString());

  int y = 40;

  // Mực nước
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(10, y);
  tft.print("Muc nuoc: ");
  tft.print(waterLevel, 2);
  tft.println(" cm");
  y += 20;

  if (satLoDetected) {
    tft.fillRect(10, y, 108, 30, ST77XX_RED);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(15, y + 5); tft.println("SAT LO DAT");
    tft.setCursor(15, y + 15); tft.println("PHAT HIEN");
    y += 40;
  }

  if (ngapLutLevel1) {
    tft.fillRect(10, y, 108, 30, ST77XX_ORANGE);
    tft.setTextColor(ST77XX_BLACK);
    tft.setCursor(15, y + 5); tft.println("NGAP LUT");
    tft.setCursor(15, y + 15); tft.println("MUC DO 50%");
    y += 40;
  }

  if (ngapLutLevel2) {
    tft.fillRect(10, y, 108, 30, ST77XX_YELLOW);
    tft.setTextColor(ST77XX_BLACK);
    tft.setCursor(15, y + 5); tft.println("NGAP LUT");
    tft.setCursor(15, y + 15); tft.println("MUC DO 100%");
  }
}

void updateTimeOnly() {
  tft.fillRect(0, 20, 128, 12, ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.setCursor(10, 25);
  tft.println(getTimeString());
}

String getTimeString() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return "NTP ERROR";
  char buffer[32];
  strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M:%S", &timeinfo);
  return String(buffer);
}
