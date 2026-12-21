// ============================================================
// หน้าที่ : เชื่อม Wi-Fi/Blynk รับคำสั่งจาก dashboard และส่งผลวัด
// ใช้งาน  : เรียก netBegin() ใน setup() และ netLoop() ทุกรอบ loop()
// หมายเหตุ: net ไม่สั่งฮาร์ดแวร์เอง แค่เก็บคำสั่งไว้ให้ main มาถาม
// ============================================================

#pragma once

void netBegin();
void netLoop();

// ---------- รับคำสั่ง ----------
// คืน true "ครั้งเดียว" เมื่อมีคำสั่งใหม่จาก dashboard
bool netGetDuty(int &duty);      // ความสว่าง LED 0-255
bool netGetTarget(float &mm);    // ระยะที่ต้องการให้สเต็ปเปอร์ไป
bool netGetStart();              // กดปุ่มเริ่มวัด
bool netGetHome();               // กดปุ่ม homing ใหม่
bool netGetAbort();              // กดปุ่มหยุดวัด

// ---------- ส่งข้อมูล ----------
void netClearResults();                           // เรียกก่อนเริ่มวัดรอบใหม่
void netSendLight(int mv);                        // ค่าแสงสด (mV)
void netSendPosition(float mm);                   // ระยะปัจจุบัน
void netSendPoint(float mm, int mv, int netMv);   // ผลวัด 1 จุด (เว้นอย่างน้อย 1 วินาทีต่อจุด)
void netSendExponent(float n, float r2);          // เลขชี้กำลังที่ fit ได้หลัง sweep

// ---------- สถานะ ----------
bool netWifiOk();
bool netMqttOk();