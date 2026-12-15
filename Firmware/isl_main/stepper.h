// หน้าที่ : เดินสเต็ปเปอร์ 28BYJ-48 (ผ่าน ULN2003) แบบ non-blocking
// ใช้งาน  : ตั้งเป้าด้วย stepperMoveTo(mm) แล้วเรียก stepperUpdate() ทุกรอบ loop()
// หมายเหตุ: มี limit ซอฟต์แวร์ 0..MAX_MM และปิดคอยล์เมื่อหยุด