// ============================================================
// หน้าที่ : อ่านความเข้มแสงจาก TEMT6000 ผ่าน ADC (12 บิต, 0-4095)
// ใช้งาน  : เรียก sensorBegin() ใน setup() ใช้ sensorReadAvg()/ReadMv() ตอนวัดจริง
// หมายเหตุ: ค่า mV นิ่งและเป็นเชิงเส้นกว่า raw ใช้ sensorIsSaturated() เช็กอิ่มตัว
// ============================================================

#pragma once
#include "config.h"

void sensorBegin();                             // ตั้งค่า ADC (12 บิต, ช่วง 0-~3.3V) เรียกครั้งเดียวใน setup
int sensorReadRaw();                            // อ่านค่าดิบจาก LDR sensor
int sensorReadAvg(int n = SENSOR_AVG_SAMPLES);  // อ่านหลายครั้งแล้วเฉลี่ย ได้ค่าดิบ 0-4095 (ลด noise และริปเปิลจาก PWM)
int sensorReadMv(int n = SENSOR_AVG_SAMPLES);   // อ่านหลายครั้งแล้วเฉลี่ย ได้ค่าเป็นมิลลิโวลต์ (ใช้ค่า calibrate ของชิป เชิงเส้นกว่า raw)
bool sensorIsSaturated(int raw);                // true ถ้าค่า raw ใกล้เต็มสเกล แปลว่าเซ็นเซอร์/ADC อิ่มตัว ค่าที่ได้เชื่อถือไม่ได้
