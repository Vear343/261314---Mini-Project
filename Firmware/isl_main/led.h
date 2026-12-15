#pragma once

void ledBegin();           // ตั้งพิน และความถี่ PWM
void ledSetDuty(int duty); // ตั้งความสว่าง 0-255 (ค่านอกช่วงจะถูกตัดให้อยู่ในช่วง)
int  ledGetDuty();         // ค่าล่าสุดที่ตั้งไว้