// ============================================================
// หน้าที่ : ค่าคงที่ทั้งหมดของโปรเจกต์ (พิน, PWM, ADC, ระยะวัด, MQTT topic)
// หมายเหตุ: แก้ค่าที่นี่ที่เดียว ห้ามเขียนเลขพินในไฟล์อื่น
//           ถ้าแก้พิน ให้อัปเดตตารางพินใน hardware/ ด้วย
// ============================================================

#pragma once

// ---------- LED (MOSFET low-side switch) ----------
#define PIN_LED_GATE     23      // เกตของ IRLZ44A (มี pull-down 10k ที่เกต)
#define LED_PWM_FREQ_HZ  20000   // 20 kHz: สูงพอที่เซ็นเซอร์จะไม่เห็นริปเปิล
#define LED_MAX_DUTY     255     // PWM 8 บิต (0-255)

// ---------- LDR sensor ----------
#define LDR_Sensor          34
#define SENSOR_AVG_SAMPLES  32    // จำนวนครั้งที่เฉลี่ยต่อหนึ่งค่า
#define SENSOR_SAT_RAW      4000  // raw (0-4095) ที่ถือว่าใกล้อิ่มตัว
#define SENSOR_SAMPLE_US    1000  // ช่วงห่างระหว่างตัวอย่าง = 1 ms -> Fs = 1 kHz
#define LIGHT_MIN_MV        160   // ต่ำกว่านี้ (mV) ระหว่างวัดตอน LED เปิด = abort (...)

// ---------- Stepper Motor ----------
#define STEP_IN1    19
#define STEP_IN2    18
#define STEP_IN3    5
#define STEP_IN4    17
#define limit_swch  35

// --------- Calibrate Stepper Motor ---------
#define STEPS_PER_MM        256.0f  // ก้าวต่อมิล
#define MAX_MM              200.0f  // ระยะปลายราง
#define MIN_MM              60.0f   // ระยะขั้นต่ำจาก led
#define HOMING_SPD          400     // ความเร็วตอนวิ่งหา limit switch
#define STEPPER_INVERT_DIR  true    // กลับทิศการหมุน

// ---------- MQTT (Blynk) ----------
#define MQTT_HOST        "blynk.cloud"
#define MQTT_PORT        8883            // MQTT แบบเข้ารหัส (TLS)
#define MQTT_RETRY_MS    5000            // หลุดแล้วลองต่อใหม่ทุก 5 วินาที

// ชื่อต้องตรงกับ DATASTREAM NAME ใน Blynk ทุกตัวอักษร
// subscribe (รับคำสั่ง) : downlink/ds/<ชื่อ>
#define DS_LED_DUTY      "LED Duty"
#define DS_TARGET_MM     "Target mm"
#define DS_START         "Start"
#define DS_HOME          "Home"
// publish (ส่งค่า)      : ds/<ชื่อ>
#define DS_POS_MM        "Position mm"
#define DS_LIGHT_MV      "Light mV"
#define DS_TABLE         "Table"
#define DS_EXPONENT      "Exponent"
#define DS_ABORT         "Abort"
#define DS_POINT         "Point"
// เช็คสถานะ wifi ขึ้น Blynk IoT (ส่งค่า)
#define DS_STATUS        "Status"
#define STATUS_EVERY_MS  30000   // ส่งทุก 30 วินาที

// ---------- จอ LCD GMT020-02 (ST7789V, SPI) ----------
#define PIN_TFT_SCLK     14      // ขา SCL บนจอ
#define PIN_TFT_MOSI     13      // ขา SDA บนจอ
#define PIN_TFT_RST      25
#define PIN_TFT_DC       26
#define PIN_TFT_CS       27
#define TFT_REFRESH_MS   500     // อัปเดตจอทุก 0.5 วินาที
#define TFT_ROTATION     2       // 0 = แนวตั้ง, 2 = แนวตั้งกลับหัว (หมุนจอ 180 องศา)