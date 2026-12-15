#pragma once

// ---------- LED (MOSFET low-side switch) ----------
#define PIN_LED_GATE     23      // เกตของ IRLZ44A (มี pull-down 10k ที่เกต)
#define LED_PWM_FREQ_HZ  20000   // 20 kHz: สูงพอที่เซ็นเซอร์จะไม่เห็นริปเปิล
#define LED_MAX_DUTY     255     // PWM 8 บิต (0-255)

// LDR sensor
#define LDR_Sensor          34
#define SENSOR_AVG_SAMPLES  32    // จำนวนครั้งที่เฉลี่ยต่อหนึ่งค่า
#define SENSOR_SAT_RAW      4000  // raw (0-4095) ที่ถือว่าใกล้อิ่มตัว