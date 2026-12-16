// ============================================================
// หน้าที่ : โปรแกรมหลักของโปรเจกต์ควบคุมลำดับการวัด (state machine) 
//         โดยเรียกใช้โมดูลอื่น
// หมายเหตุ: ห้ามใช้ delay() ให้ใช้ millis() เพื่อไม่ให้ MQTT หลุด
// ============================================================

#include "config.h"
#include "led.h"
#include "sensor.h"
#include "net.h"
#include "display.h"

const unsigned long FADE_MS  = 5;     // เปลี่ยน duty 1 ก้าวทุก 5 ms -> ครึ่งรอบ ~1.3 s
const unsigned long PRINT_MS = 200;   // พิมพ์ค่า duty ทุก 200 ms (เฉพาะโหมด fade)

bool fading = true;
int  dir = 1;                         // +1 สว่างขึ้น, -1 หรี่ลง
unsigned long preFade = 0;
unsigned long prePrint = 0;

// ตัวแปรด้านบน (นอกฟังก์ชัน)
int   lastMv   = 0;
float posMm    = -1;     // -1 = ยังไม่มีข้อมูล
float targetMm = -1;

void handleSerial() {
  if (!Serial.available()) return;

  String s = Serial.readStringUntil('\n');
  s.trim();
  if (s.length() == 0) return;

  if (s.equalsIgnoreCase("f")) {
    fading = true;
    Serial.println("mode: fade");
  } else if (isDigit(s[0])) {
    fading = false;
    ledSetDuty(s.toInt());
    Serial.print("mode: manual, duty=");
    Serial.println(ledGetDuty());
  } else {
    Serial.println("unknown command (use 0-255 or f)");
  }
}

void setup() {
  Serial.begin(115200);
  ledBegin();
  sensorBegin();
  netBegin();
  displayBegin();
  // LED test terminal
  Serial.println("LED test ready. Type 0-255 for fixed duty, f for fade.");
}

void loop() {
  unsigned long now = millis();
  handleSerial();
//-------------------------------(directions for Blynk IoT)
  netLoop();
    int duty;
    bool on;
    float mm;
  if (netGetDuty(duty)) {
    fading = false; ledSetDuty(duty);
    }
  if (netGetFade(on)) { 
    fading = on; 
    }
  if (netGetTarget(targetMm)) {
// stepperMoveTo(targetMm);   // เปิดเมื่อโค้ดเพื่อนเสร็จ
}
//-------------------------------

   if (fading && now - preFade >= FADE_MS) {
     preFade = now;
     int d = ledGetDuty() + dir;
     if (d >= LED_MAX_DUTY) { d = LED_MAX_DUTY; dir = -1; }
     if (d <= 0)            { d = 0;            dir = 1;  }
     ledSetDuty(d);
   }

  // อ่านเซ็นเซอร์แล้วพิมพ์ (รูปแบบ label:value ใช้กับ Serial Plotter ได้)
   if (now - prePrint >= PRINT_MS) {
     prePrint = now;
     int raw = sensorReadAvg();
     int mv  = sensorReadMv();
     lastMv = mv;                 // เก็บไว้ให้จอใช้
     Serial.print("duty:");  Serial.print(ledGetDuty());
     Serial.print(",raw:");  Serial.print(raw);
     Serial.print(",mV:");   Serial.print(mv);
     if (sensorIsSaturated(raw)) Serial.print("  SATURATED");
     Serial.println();
   }

  displayUpdate(lastMv, ledGetDuty(), fading, posMm, targetMm, netWifiOk(), netMqttOk());
}