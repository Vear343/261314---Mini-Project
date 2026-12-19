// หน้าที่ : เดินสเต็ปเปอร์ 28BYJ-48 (ผ่าน ULN2003) แบบ non-blocking
// ใช้งาน  : ตั้งเป้าด้วย stepperMoveTo(mm) แล้วเรียก stepperUpdate() ทุกรอบ loop()
// หมายเหตุ: มี limit ซอฟต์แวร์ 0..MAX_MM และปิดคอยล์เมื่อหยุด

#pragma once

void stepperBegin();                // ตั้งค่าความเร็วและความเร่งของ stepper motor
long mmToStep(float mm);            // แปลงความระยะที่ต้องการหน่วย mm เป็นจำนวน step
void moveToOrigin();                // กลับสู่ตำแหน่ง 0 mm 
void stepperMoveTo(float position); // หมุน stepper ไปยังระยะที่ต้องการ 
void stepperStop();                 // หยุดโดยชะลอความเร็ว (ใช้เป็นปุ่ม Stop)
void stepperUpdate();               // Update สถานะของ Stepper motor
bool stepperBusy();                 // true = กำลังเดินหรือกำลัง homing
bool stepperHomed();                // true = รู้ตำแหน่ง 0 แล้ว
float stepperPositionMM();          // ตำแหน่งปัจจุบันเป็น mm

// TEST
void stepperSetZero();              // ตั้งตำแหน่งปัจจุบันเป็น 0 mm ด้วยมือ (ใช้เมื่อยังไม่มีสวิตช์)