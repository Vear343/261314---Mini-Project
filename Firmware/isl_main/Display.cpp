#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "config.h"
#include "display.h"

static Adafruit_ST7789 tft(&SPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

// แนวตั้ง 240x320: แต่ละรายการมีป้ายชื่ออยู่บน ค่าตัวใหญ่อยู่ล่าง
static const int ROW_H = 52;   // ความสูงต่อรายการ (6 รายการ x 52 = 312 พิกเซล)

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

void displayBegin() {
  SPI.begin(PIN_TFT_SCLK, -1, PIN_TFT_MOSI, PIN_TFT_CS);  // กำหนดขา SPI เอง
  tft.init(240, 320);
  tft.setRotation(TFT_ROTATION);       // แนวตั้ง 240x320
  tft.fillScreen(ST77XX_BLACK);

  // ป้ายชื่อ วาดครั้งเดียว
  const char *labels[] = {"Light", "LED", "Position", "Target", "WiFi", "MQTT"};
  tft.setTextSize(2);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  for (int i = 0; i < 6; i++) {
    tft.setCursor(10, 4 + i * ROW_H);
    tft.print(labels[i]);
  }
}

void displayUpdate(int mv, int duty, bool fading,
                   float posMm, float targetMm,
                   bool wifiOk, bool mqttOk) {
  static unsigned long last = 0;
  if (millis() - last < TFT_REFRESH_MS) return;
  last = millis();

  char buf[12];
  snprintf(buf, sizeof(buf), "%d mV", mv);
  printValue(0, buf, ST77XX_WHITE);

  snprintf(buf, sizeof(buf), "%d %s", duty, fading ? "fade" : "man");
  printValue(1, buf, ST77XX_WHITE);

  printMm(2, posMm);
  printMm(3, targetMm);

  printValue(4, wifiOk ? "OK" : "--", wifiOk ? ST77XX_GREEN : ST77XX_RED);
  printValue(5, mqttOk ? "OK" : "--", mqttOk ? ST77XX_GREEN : ST77XX_RED);
}