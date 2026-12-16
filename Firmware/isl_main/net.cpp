#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include "secrets.h"
#include "config.h"
#include "net.h"

static WiFiClientSecure secureClient;
static PubSubClient mqtt(secureClient);

static char host[64] = MQTT_HOST;     // เปลี่ยนได้ถ้าเซิร์ฟเวอร์สั่งย้าย
static bool needReconnect = false;
static unsigned long lastTry = 0;

// คำสั่งล่าสุดที่รอให้ main มารับ
static int   newDuty   = 0;
static bool  newFade   = false;
static float newTarget = 0;

static bool hasDuty   = false;
static bool hasFade   = false;
static bool hasTarget = false;
static bool hasStart  = false;

// ---------- Publish ----------
static void publishValue(const char *name, const String &value) {

  if (!mqtt.connected()) return;
  String topic = String("ds/") + name;
  mqtt.publish(topic.c_str(), value.c_str());
  
}

// ---------- Subscribe: ถูกเรียกเมื่อมีข้อความเข้ามา ----------
static void onMessage(char *topic, byte *payload, unsigned int length) {

  String t = topic;           // ก๊อปออกมาก่อน เพราะ publish จะใช้บัฟเฟอร์เดียวกัน
  String value;
  for (unsigned int i = 0; i < length; i++) value += (char)payload[i];

  Serial.print("MQTT in: ");
  Serial.print(t);
  Serial.print(" = ");
  Serial.println(value);

  if (t == "downlink/redirect") {       // เช่น mqtts://sgp1.blynk.cloud:8883

    int start = value.indexOf("://") + 3;
    int end = value.indexOf(':', start);
    if (end < 0) end = value.length();
    value.substring(start, end).toCharArray(host, sizeof(host));
    needReconnect = true;
  } else if (t == "downlink/ds/" DS_LED_DUTY) {
    newDuty = value.toInt();
    hasDuty = true;
    hasFade = false;                    // เลื่อน slider = เข้าโหมด manual
    publishValue(DS_FADE, "0");         // ให้สวิตช์ fade บนแอปปิดตาม
  } else if (t == "downlink/ds/" DS_FADE) {
    newFade = (value.toInt() == 1);
    hasFade = true;
  } else if (t == "downlink/ds/" DS_TARGET_MM) {
    newTarget = value.toFloat();
    hasTarget = true;
  } else if (t == "downlink/ds/" DS_START) {
    if (value.toInt() == 1) hasStart = true;
  }

}

// ---------- เชื่อมต่อ ----------
static void connectMqtt() {

  Serial.print("MQTT connecting to ");
  Serial.println(host);
  mqtt.setServer(host, MQTT_PORT);

  // username ต้องเป็น "device" และ password คือ Auth Token
  if (mqtt.connect("", "device", BLYNK_AUTH_TOKEN)) {
    mqtt.subscribe("downlink/#");
    Serial.println("MQTT connected");
  } else {
    Serial.print("MQTT failed, state=");
    Serial.println(mqtt.state());
  }

}

void netBegin() {

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);   // ไม่รอ ปล่อยให้ต่อเบื้องหลัง

  secureClient.setInsecure();         // เข้ารหัส แต่ไม่ตรวจใบรับรองเซิร์ฟเวอร์
  mqtt.setCallback(onMessage);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(45);
  mqtt.setSocketTimeout(5);

}

void netLoop() {

  if (WiFi.status() != WL_CONNECTED) return;

  if (needReconnect) {
    needReconnect = false;
    mqtt.disconnect();
    lastTry = 0;
  }

  if (mqtt.connected()) {
    mqtt.loop();

    static unsigned long lastStatus = 0;
    if (lastStatus == 0 || millis() - lastStatus >= STATUS_EVERY_MS) {
      lastStatus = millis();
      publishValue(DS_STATUS, "Online, WiFi " + String(WiFi.RSSI()) + " dBm");
    }
  } else if (lastTry == 0 || millis() - lastTry >= MQTT_RETRY_MS) {
    connectMqtt();
    lastTry = millis();
  }

}

// ---------- รับคำสั่ง ----------
bool netGetDuty(int &duty) {
  if (!hasDuty) return false;
  duty = newDuty;
  hasDuty = false;
  return true;
}

bool netGetFade(bool &on) {
  if (!hasFade) return false;
  on = newFade;
  hasFade = false;
  return true;
}

bool netGetTarget(float &mm) {
  if (!hasTarget) return false;
  mm = newTarget;
  hasTarget = false;
  return true;
}

bool netGetStart() {
  if (!hasStart) return false;
  hasStart = false;
  return true;
}

// ---------- ส่งข้อมูล ----------
void netClearResults() {
  publishValue(DS_TABLE, "clr");
  publishValue(DS_TABLE, "mm,mV\n");
}

void netSendPosition(float mm) {
  publishValue(DS_POS_MM, String(mm, 1));
}

void netSendPoint(float mm, int mv) {
  Serial.printf("point,%.1f,%d\n", mm, mv);   // สำรองไว้ใน Serial เผื่อเน็ตหลุด
  publishValue(DS_TABLE, String(mm, 1) + "," + String(mv) + "\n");
  publishValue(DS_POS_MM, String(mm, 1));
  publishValue(DS_LIGHT_MV, String(mv));
}

// ---------- สถานะ ----------
bool netWifiOk() { return WiFi.status() == WL_CONNECTED; }
bool netMqttOk() { return mqtt.connected(); }