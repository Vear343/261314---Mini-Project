#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "config.h"
#include "display.h"

static Adafruit_ST7789 tft(&SPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

// แนวตั้ง 240x320: แต่ละรายการมีป้ายชื่ออยู่บน ค่าตัวใหญ่อยู่ล่าง
static const int NUM_ROWS = 5;     // Light, LED, Position, Target, Network
static const int ROW_H    = 62;    // ความสูงต่อรายการ (5 รายการ x 62 = 310 พิกเซล)

// พิมพ์ค่าทับที่เดิม พื้นหลังดำและเติมช่องว่างจนครบ 10 ตัว จอจึงไม่กะพริบ
static void printValue(int row, const char *text, uint16_t color) {
  char buf[12];
  snprintf(buf, sizeof(buf), "%-10s", text);
  tft.setTextSize(3);
  tft.setTextColor(color, ST77XX_BLACK);
  tft.setCursor(10, 4 + row * ROW_H + 18);
  tft.print(buf);
}

static void printMm(int row, float mm) {
  char buf[12];
  if (mm < 0) snprintf(buf, sizeof(buf), "--");
  else        snprintf(buf, sizeof(buf), "%.1f mm", mm);
  printValue(row, buf, ST77XX_WHITE);
}

static void printTarget(int row, float mm, bool homing) {
  if (homing) printValue(row, "Homing...", ST77XX_YELLOW);
  else        printMm(row, mm);
}

// สถานะ Wi-Fi และ MQTT อยู่บรรทัดเดียวกัน เช่น "WiFi OK  MQTT --" (ตัวอักษรเล็กลงให้พอดีจอ)
static void printNetwork(int row, bool wifiOk, bool mqttOk) {
  tft.setTextSize(2);
  tft.setCursor(10, 4 + row * ROW_H + 22);

  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.print("WiFi: ");
  tft.setTextColor(wifiOk ? ST77XX_GREEN : ST77XX_RED, ST77XX_BLACK);
  tft.print(wifiOk ? "OK" : "--");

  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.print(" MQTT: ");
  tft.setTextColor(mqttOk ? ST77XX_GREEN : ST77XX_RED, ST77XX_BLACK);
  tft.print(mqttOk ? "OK" : "--");
}

void displayBegin() {
  SPI.begin(PIN_TFT_SCLK, -1, PIN_TFT_MOSI, PIN_TFT_CS);  // กำหนดขา SPI เอง
  delay(200);
  tft.init(240, 320);
  tft.setSPISpeed(8000000);
  tft.setRotation(TFT_ROTATION);       // แนวตั้ง 240x320
  tft.fillScreen(ST77XX_BLACK);

  // ป้ายชื่อ วาดครั้งเดียว
  const char *labels[NUM_ROWS] = {"Light", "LED", "Position", "Target", "Network"};
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  for (int i = 0; i < NUM_ROWS; i++) {
    tft.setCursor(10, 4 + i * ROW_H);
    tft.print(labels[i]);
  }
}

void displayUpdate(int mv, int duty,
                   float posMm, float targetMm,
                   bool homing ,bool wifiOk, bool mqttOk) {
  static unsigned long last = 0;
  if (millis() - last < TFT_REFRESH_MS) return;
  last = millis();

  char buf[12];
  snprintf(buf, sizeof(buf), "%d mV", mv);
  printValue(0, buf, ST77XX_WHITE);

  snprintf(buf, sizeof(buf), "%d", duty);
  printValue(1, buf, ST77XX_WHITE);

  printMm(2, posMm);
  printTarget(3, targetMm, homing);
  printNetwork(4, wifiOk, mqttOk);
}