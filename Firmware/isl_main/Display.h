// ============================================================
// หน้าที่ : แสดงค่าบนจอ LCD GMT020-02 (ST7789V 240x320)
// ใช้งาน  : เรียก displayBegin() ใน setup() และ displayUpdate() ใน loop()
// ============================================================

#pragma once

void displayBegin();

// posMm, targetMm: ใส่ค่าติดลบถ้ายังไม่มีข้อมูล จอจะแสดง --
void displayUpdate(int mv, int duty, bool fading, float posMm, float targetMm, bool wifiOk, bool mqttOk);