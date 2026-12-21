# 261314 - Mini Project: Inverse Square Law (ISL) Demonstration

โปรเจกต์พิสูจน์กฎกำลังสองผกผันของแสง (ความเข้มแสง ∝ 1/d²) ด้วย ESP32

บอร์ดเลื่อนเซ็นเซอร์แสง (TEMT6000) บนรางที่ขับด้วยสเต็ปเปอร์มอเตอร์ ห่างจากหลอด LED ทีละ 5 mm
วัดแรงดันที่แต่ละจุด หักค่าแสงพื้นหลัง แล้ว fit กราฟ log-log เพื่อหาเลขชี้กำลัง n
ซึ่งตามทฤษฎีควรได้ **n ≈ −2** ผลวัดแสดงบนจอ LCD, Serial และ dashboard บน Blynk

---

## 1. สิ่งที่โปรเจกต์ทำ

1. **Homing** ตอนเปิดเครื่อง: รางวิ่งถอยหา limit switch แล้วตั้งตำแหน่งเป็น `MIN_MM` (60 mm จาก LED)
2. **เก็บค่ามืด** (LED ปิด) เพื่อเป็นแสงพื้นหลัง
3. **Sweep** เปิด LED เต็ม (duty 255) แล้ววัดตั้งแต่ 60 → 200 mm ทุก 5 mm รวม **29 จุด**
   ที่แต่ละจุดรอให้ฐานนิ่ง 1 วินาที แล้วอ่านค่าเฉลี่ย 32 ตัวอย่าง
4. คำนวณ `net = mV − ค่ามืด` ส่งผลขึ้น Serial / Blynk ทีละจุด
5. จบ sweep: fit log-log ได้ **n** และ **R²** ส่งขึ้น dashboard แล้วกลับ home

## 2. ฮาร์ดแวร์

| ส่วน | อุปกรณ์ |
|---|---|
| ไมโครคอนโทรลเลอร์ | ESP32-DevKitC (ESP32 Dev Module) |
| เซ็นเซอร์แสง | TEMT6000 (ต่อ ADC) |
| แหล่งกำเนิดแสง | LED ขับด้วย MOSFET low-side (IRLZ44N) ควบคุมแสงด้วย PWM |
| การเลื่อนราง | สเต็ปเปอร์ 28BYJ-48 + ULN2003 + แกนเลื่อน T8 lead screw |
| ตรวจจุด home | limit switch |
| จอแสดงผล | LCD GMT020-02 (ST7789V, SPI, 240x320) |

แผนผังวงจรอยู่ใน `hardware/` (`SCH_Mini_project.pdf` และไฟล์ EasyEDA `Mini_project.epro2`)

### ตารางพิน (ตรงกับ `config.h`)

| หน้าที่ | GPIO |
|---|---|
| LED gate (PWM 20 kHz, 8 บิต) | 23 |
| เซ็นเซอร์แสง (ADC) | 34 |
| Limit switch | 35 |
| Stepper IN1 / IN2 / IN3 / IN4 | 19 / 18 / 5 / 17 |
| TFT SCLK / MOSI | 14 / 13 |
| TFT RST / DC / CS | 25 / 26 / 27 |

> แก้พินที่ `config.h` ที่เดียวเท่านั้น ห้ามเขียนเลขพินในไฟล์อื่น และอัปเดตตารางใน `hardware/` ด้วยทุกครั้ง

## 3. ซอฟต์แวร์ที่ต้องใช้

- Board: **ESP32 Dev Module** (Arduino core for ESP32 เวอร์ชัน 3.x เพราะโค้ดใช้ `analogWriteFrequency(pin, ...)` แบบระบุพิน)
- ไลบรารี (ติดตั้งผ่าน Library Manager)
  - `PubSubClient` (MQTT)
  - `AccelStepper` (ควบคุมสเต็ปเปอร์)
  - `Adafruit GFX Library` และ `Adafruit ST7789 Library` (จอ TFT)
- `WiFi` และ `WiFiClientSecure` มากับ ESP32 core อยู่แล้ว

## 4. โครงสร้างไฟล์

```
isl_main/
├─ isl_main.ino     สถานะ sweep, คำสั่ง Serial, ลูปหลัก
├─ config.h         ค่าคงที่ทั้งหมด (พิน, PWM, ADC, ระยะ, MQTT topic)
├─ led.h/.cpp       ควบคุมความสว่าง LED
├─ sensor.h/.cpp    อ่านแสงแบบเฉลี่ยตามคาบ (32 ตัวอย่าง @ 1 kHz)
├─ stepper.h/.cpp   เดินสเต็ปเปอร์แบบ non-blocking + homing
├─ net.h/.cpp       Wi-Fi + MQTT (Blynk) รับคำสั่งและส่งผลวัด
├─ Display.h/.cpp   แสดงค่าบนจอ LCD
└─ secrets.h        รหัส Wi-Fi / Blynk token (ห้าม commit)
isl_graph_widget.html   วิดเจ็ตกราฟสำหรับ Blynk (ใช้วางข้อมูลจาก Serial ได้ด้วย)
hardware/               แผนผังวงจร
```

## 5. เริ่มใช้งาน

### 5.1 ตั้งค่า secrets

ก๊อป `secrets.example.h` เป็น `secrets.h` แล้วใส่ค่าของตัวเอง (ไฟล์นี้อยู่ใน `.gitignore` ห้าม commit)

```cpp
#define BLYNK_TEMPLATE_ID   "<template id>"
#define BLYNK_TEMPLATE_NAME "<template name>"
#define BLYNK_AUTH_TOKEN    "<device auth token>"

#define WIFI_SSID "<ชื่อ Wi-Fi>"
#define WIFI_PASS "<รหัส Wi-Fi>"
```

### 5.2 อัปโหลดและทดสอบ

1. เปิด `isl_main.ino` เลือกบอร์ด ESP32 Dev Module แล้วอัปโหลด
2. เปิด Serial Monitor ที่ **115200 baud** ควรเห็น `Ready. 0-255 = duty, s = start, h = home, x = abort`
3. รอ homing จบ (ขึ้น `Homed: position = 60 mm`) แล้วสั่ง `s` เพื่อเริ่มวัด

### 5.3 คำสั่งทาง Serial

| คำสั่ง | ความหมาย |
|---|---|
| `0`-`255` | ตั้งความสว่าง LED (ใช้ไม่ได้ระหว่างวัด) |
| `s` | เริ่ม sweep (ต้อง homing แล้ว และอยู่สถานะ IDLE) |
| `h` | homing ใหม่ (ทำได้เฉพาะตอน IDLE) |
| `x` | หยุดการวัดทันที ปิด LED กลับ IDLE |
| `g <mm>` | เลื่อนรางไปยังระยะที่ต้องการ เช่น `g 120` (60-200 mm, เฉพาะ IDLE) |

### 5.4 รูปแบบข้อมูลที่พิมพ์ออก Serial

```
dark,50                      ค่ามืดที่ใช้หักลบ (mV)
point,60.0,812,762           ตำแหน่ง mm, ค่าที่อ่านได้ mV, ค่าสุทธิ mV
exponent,-2.013,R2,0.9987    เลขชี้กำลังและ R² หลังวัดครบ
```

ทุก 200 ms จะพิมพ์ `duty:...,raw:...,mV:...` ด้วย ใช้กับ Serial Plotter ได้

## 6. Blynk Dashboard

ใช้ MQTT ผ่าน TLS (`blynk.cloud:8883`) ชื่อ datastream ต้องตรงกับ `config.h` ทุกตัวอักษร (รวมช่องว่างและตัวพิมพ์เล็ก-ใหญ่)

| Datastream | ทิศทาง | ใช้ทำอะไร |
|---|---|---|
| `LED Duty` | dashboard → บอร์ด | ตั้งความสว่าง LED 0-255 (ถูกล็อกระหว่างวัด) |
| `Target mm` | dashboard → บอร์ด | เลื่อนรางไปยังระยะที่ต้องการ (เฉพาะ IDLE) |
| `Start` | dashboard → บอร์ด | เริ่ม sweep |
| `Home` | dashboard → บอร์ด | homing ใหม่ |
| `Abort` | dashboard → บอร์ด | หยุดการวัด |
| `Position mm` | บอร์ด → dashboard | ตำแหน่งปัจจุบัน |
| `Light mV` | บอร์ด → dashboard | ค่าแสงสด ส่งทุก 1 วินาที |
| `Point` | บอร์ด → dashboard | ผลวัดทีละจุด `mm,mV,net` (String) ใช้กับวิดเจ็ตกราฟ |
| `Table` | บอร์ด → dashboard | ตารางผลวัด (String) |
| `Exponent` | บอร์ด → dashboard | เลขชี้กำลัง n ที่ fit ได้ |
| `Status` | บอร์ด → dashboard | สถานะ Wi-Fi ส่งทุก 30 วินาที |

### วิดเจ็ตกราฟ (`isl_graph_widget.html`)

1. อัปโหลดเป็น **HTML Widget** ใน Widget Library ของ Blynk
2. ในการตั้งค่าวิดเจ็ต เพิ่ม datastream `Point` และ `Light mV`
3. กด Start แล้วกราฟจะเติมทีละจุด ได้ค่า n, R², กราฟ 1/d² และ log-log
4. ถ้าไม่ได้ใช้ Blynk ให้คัดลอกบรรทัด `point,...` จาก Serial มาวางในกล่อง CSV ของวิดเจ็ต แล้วกด "วาดกราฟ" ได้
5. ช่อง "ระยะอ้างอิงเพิ่ม d₀" ใช้ชดเชยตำแหน่ง LED จริง (d = ระยะราง + d₀)

## 7. ค่าที่ปรับได้ (`config.h` / `isl_main.ino`)

| ค่า | ไฟล์ | ความหมาย |
|---|---|---|
| `MIN_MM` / `MAX_MM` | config.h | ช่วงราง 60-200 mm |
| `STEPS_PER_MM` | config.h | จำนวน step ต่อ mm (256) ปรับให้ตรงกับแกนเลื่อนจริง |
| `STEPPER_INVERT_DIR` | config.h | กลับทิศการหมุน |
| `LIGHT_MIN_MV` | config.h | เกณฑ์แสงต่ำสุด (mV) ถ้าอ่านได้ต่ำกว่านี้ตอน LED เปิดจะ abort sweep ทันที |
| `SENSOR_AVG_SAMPLES` | config.h | จำนวนตัวอย่างต่อหนึ่งค่า (32) |
| `STEP_MM` | isl_main.ino | ระยะห่างระหว่างจุดวัด (5 mm) |
| `MEASURE_DUTY` | isl_main.ino | ความสว่าง LED ตอนวัด (255) |
| `SETTLE_MS` | isl_main.ino | เวลารอหลังมอเตอร์หยุด (1000 ms) |

**วิธีตั้ง `LIGHT_MIN_MV`:** วัดค่า mV ที่ระยะ 200 mm ตอน duty 255 แล้วตั้งเกณฑ์ไว้ที่ประมาณครึ่งหนึ่งของค่านั้น
เพราะจุดไกลสุดคือจุดที่แสงอ่อนสุด ถ้าตั้งสูงเกินไป sweep จะ abort ก่อนครบ

## 8. สถานะของเครื่อง

```
HOMING → IDLE → MOVE → SETTLE → READ → (วนจนครบ 29 จุด) → DONE → HOMING
```

sweep จะหยุดก่อนครบเมื่อ: สั่ง `x`, กด Abort บน Blynk, หรือแสงต่ำกว่า `LIGHT_MIN_MV`

## 9. แก้ปัญหาเบื้องต้น

| อาการ | ตรวจสอบ |
|---|---|
| ค่าไม่ขึ้น Blynk | จอ LCD แถว Network ต้องเป็น `WiFi: OK MQTT: OK` ชื่อ datastream ต้องตรง ช่วง Min/Max ของ datastream (mV สูงถึง ~3100) |
| กราฟ HTML ว่าง | ต้องเป็น HTML Widget ที่เพิ่ม datastream `Point` ไว้ ดูป้ายเวอร์ชันใต้หัวข้อว่าเป็นไฟล์ล่าสุด |
| `Homing FAILED` | ตรวจสาย limit switch (GPIO 35) และทิศการหมุน `STEPPER_INVERT_DIR` |
| sweep หยุดกลางทาง | ดู Serial ว่ามี `ABORT: แสงต่ำเกินเกณฑ์` หรือไม่ ปรับ `LIGHT_MIN_MV` |
| เตือน `เซ็นเซอร์อิ่มตัว` | แสงแรงเกินไป (raw ≥ 4000) ลด `MEASURE_DUTY` หรือเพิ่มระยะเริ่มต้น |
| คอมไพล์ไม่ผ่านบน Linux/macOS | ชื่อไฟล์ `Display.h` กับ `#include "display.h"` ต้องสะกดตัวพิมพ์เล็ก-ใหญ่ให้ตรงกัน |
