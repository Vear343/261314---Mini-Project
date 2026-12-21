// ============================================================
// หน้าที่ : โปรแกรมหลักของโปรเจกต์ควบคุมลำดับการวัด (state machine)
//         โดยเรียกใช้โมดูลอื่น
// หมายเหตุ: ห้ามใช้ delay() ให้ใช้ millis() เพื่อไม่ให้ MQTT หลุด
// คำสั่ง Serial : 0-255 ตั้ง duty, s = เริ่มวัด, h = homing ใหม่, x = หยุดวัดกลางคัน
// ============================================================

#include "config.h"
#include "led.h"
#include "stepper.h"
#include "sensor.h"
#include "net.h"
#include "display.h"

const unsigned long PRINT_MS = 200;   // พิมพ์ค่า duty ทุก 200 ms

// ---------- ค่าตั้งของการวัด (ปรับให้เข้ากับรางจริง) ----------
const float START_MM = MIN_MM;    // เริ่มที่ตำแหน่ง home
const float END_MM   = MAX_MM;    // จบที่ปลายราง
const float STEP_MM  = 5;         // วัดทุกกี่ mm

const int MEASURE_DUTY = 255;          // ความสว่าง LED ตอนวัด (คงที่ทุกจุด)
const unsigned long SETTLE_MS = 1000;  // รอหลังมอเตอร์หยุด ให้ฐานนิ่ง

// จำนวนจุด = ปัดลง ((END - START) / STEP) + 1  (บวก 0.001 กันค่า float คลาดเคลื่อนเช่น 47.9999)
const int NUM_POINTS = (int)((END_MM - START_MM) / STEP_MM + 0.001f) + 1;

float pointMm(int i) { return START_MM + i * STEP_MM; }

// ---------- ตัวแปรของค่าเซ็นเซอร์ ----------
unsigned long prePrint = 0;

int   darkMv   = 0;   // mV ตอนปิด LED (แสงพื้นหลัง)
bool  darkPhase  = false;
int   lastMv   = 0;   // mV เฉลี่ยล่าสุดจากเซ็นเซอร์ (จอและ Serial ใช้ค่านี้)
int   lastRaw  = 0;   // raw เฉลี่ยล่าสุด (ใช้เช็กอิ่มตัว)
float posMm    = -1;  // -1 = ยังไม่มีข้อมูล
float targetMm = -1;

// ตัวแปรสำหรับคำนวณเลขชี้กำลังบนบอร์ด แล้วโชว์เป็นไฮไลต์ตอนสาธิต
float dArr[NUM_POINTS], vArr[NUM_POINTS];
int   nRec = 0;

// ---------- State Machine ของการวัด ----------
enum State { S_HOMING, S_IDLE, S_MOVE, S_SETTLE, S_READ, S_DONE };
const char *STATE_NAMES[] = {"HOMING", "IDLE", "MOVE", "SETTLE", "READ", "DONE"};  // ลำดับต้องตรงกับ enum

State state = S_HOMING;
unsigned long stateStart = 0;
int pointIdx = 0;                 // จุดวัดที่กำลังทำอยู่

bool newSample = false;           // true เฉพาะรอบ loop ที่เพิ่งได้ค่าเฉลี่ยใหม่จากเซ็นเซอร์
bool startCmd = false;            // true เฉพาะรอบ loop ที่มีคำสั่ง Start (Blynk หรือ Serial 's')
bool startRequested = false;      // ตั้งโดย Serial 's' แล้ว loop() เอาไปรวมกับ startCmd

void enterState(State s);         // ประกาศล่วงหน้า (ให้ฟังก์ชันอื่นเรียกได้ก่อนถึงตัวจริง)

// อยู่ในช่วงวัด (LED ถูกล็อก ห้ามเปลี่ยนจาก dashboard/Serial)
bool measuring() {
  return state == S_MOVE || state == S_SETTLE || state == S_READ;
}

// เข้าสถานะใหม่: จดเวลา พิมพ์ชื่อ และทำ "งานที่ทำครั้งเดียวตอนเข้า"
void enterState(State s) {
  state = s;
  stateStart = millis();
  Serial.print("state -> ");
  Serial.println(STATE_NAMES[s]);

  switch (s) {
    case S_HOMING:
      targetMm = -1;                  // จอแสดง Homing... แล้วเป็น -- หลัง homed
      moveToOrigin();                 // เริ่มวิ่งถอยหาสวิตช์
      break;
    case S_MOVE:
      targetMm = pointMm(pointIdx);
      stepperMoveTo(targetMm);        // สั่งไปจุดที่ pointIdx
      Serial.printf("point %d/%d -> %.1f mm\n", pointIdx + 1, NUM_POINTS, targetMm);
      break;
    default:
      break;
  }
}

void handleSerial() {
   if (!Serial.available()) return;       // ไม่มีข้อความเข้ามา ออกทันที (ไม่บล็อก)

  String s = Serial.readStringUntil('\n');
  s.trim();                              // ตัดช่องว่าง/ตัวขึ้นบรรทัดท้ายข้อความ
  if (s.length() == 0) return;

  if (s.equalsIgnoreCase("s")) {
    // เริ่มวัด: แค่ตั้งธงไว้ แล้ว loop() จะรวมกับคำสั่ง Start จาก Blynk เป็น startCmd
    // (ให้สถานะ IDLE ใน measureLoop() ตัดสินเองว่าเริ่มได้ไหม เช่น ต้อง homed แล้ว)
    startRequested = true;
  } else if (s.equalsIgnoreCase("h")) {
    // homing ใหม่: วิ่งถอยหา limit switch แล้วตั้งตำแหน่งเป็น home (MIN_MM)
    // ใช้เมื่อ homing ล้มเหลวหรืออยากเริ่มนับตำแหน่งใหม่ ทำได้เฉพาะตอน IDLE กันชนกับการวัด
    if (state == S_IDLE) enterState(S_HOMING);
    else Serial.println("homing ได้เฉพาะตอน IDLE");
  } else if (s.equalsIgnoreCase("x")) {
    // หยุดฉุกเฉินระหว่างวัด: ชะลอมอเตอร์ให้หยุด ปิด LED แล้วกลับ IDLE
    // (ตำแหน่งยังถูกต้อง จึงไม่ต้อง homing ใหม่ แต่ถ้าไม่วัดอยู่คำสั่งนี้ไม่ทำอะไร)
    abortMeasure();
  } else if (measuring()) {
    // ระหว่างวัดล็อก LED ไว้ ปฏิเสธคำสั่งตัวเลข เพื่อให้ความสว่างคงที่ทุกจุด
    Serial.println("busy: กำลังวัด (x = หยุด)");
  } else if (s[0] == 'g' || s[0] == 'G') {
    // g <mm>: เลื่อนรางไปยังระยะที่ต้องการ เช่น "g 120" หรือ "g120" (ระยะวัดจากตำแหน่ง home (MIN_MM) ที่สวิตช์)
    // ต้องอยู่ IDLE และ homing แล้ว เพราะตำแหน่ง home (MIN_MM) ต้องเป็นจุดจริงบนราง
    String arg = s.substring(1);
    arg.trim();
    if (arg.length() == 0) {
      Serial.println("ใช้: g <mm> เช่น g 120");
    } else if (state != S_IDLE || !stepperHomed()) {
      Serial.println("ไปยังระยะได้เฉพาะตอน IDLE และ homing แล้ว");
    } else {
      float mm = arg.toFloat();
      if (mm < MIN_MM || mm > MAX_MM) {           // ปฏิเสธค่านอกช่วง ไม่แอบตัดค่าให้ (กันเข้าใจผิดว่าไปถึงแล้ว)
        Serial.printf("ระยะต้องอยู่ระหว่าง %.0f-%.0f mm\n", MIN_MM, MAX_MM);
      } else {
        targetMm = mm;
        stepperMoveTo(targetMm);
        Serial.printf("go to %.1f mm\n", targetMm);
      }
    }
  } else if (isDigit(s[0])) {
    // ตัวเลข 0-255: ตั้ง duty ตรง ๆ (ledSetDuty จะตัดค่านอกช่วงให้เอง)
    ledSetDuty(s.toInt());
    Serial.print("duty=");
    Serial.println(ledGetDuty());
  } else {
    Serial.println("unknown command (0-255, s, h, x, g <mm>)");
  }
}

// ทำงานตามสถานะปัจจุบัน เรียกทุกรอบ loop() (ทุก case ตรวจเงื่อนไขแล้ว break ทันที ไม่รอ)
void measureLoop() {
  switch (state) {

    case S_HOMING:
      if (!stepperBusy()) {                  // หยุดแล้ว (ชนสวิตช์ หรือวิ่งสุดรางแล้วไม่เจอ)
        if (stepperHomed()) Serial.println("homing OK");
        else                Serial.println("homing FAILED: พิมพ์ h เพื่อลองใหม่");
        enterState(S_IDLE);
      }
      break;

    case S_IDLE:
      if (startCmd) {
        if (!stepperHomed()) {
          Serial.println("เริ่มไม่ได้: ยังไม่ได้ homing");
        } else if (stepperBusy()) {
          Serial.println("เริ่มไม่ได้: มอเตอร์ยังไม่หยุด");
        } else {
          pointIdx = 0;
          nRec = 0;                 // เริ่มเก็บจุดใหม่สำหรับ fit
          darkPhase  = true;
          ledSetDuty(0); // ล็อกความสว่างให้คงที่ตลอดการวัด
          netClearResults();        // ล้างตารางบน dashboard
          enterState(S_MOVE);
        }
      }
      break;

    case S_MOVE:
      if (!stepperBusy()) enterState(S_SETTLE);   // มอเตอร์ถึงจุดแล้ว
      break;

    case S_SETTLE:
      if (millis() - stateStart >= SETTLE_MS) {
        sensorRestart();                     // ทิ้งตัวอย่างเก่า เริ่มหน้าต่างเฉลี่ยใหม่หลังนิ่งแล้ว
        enterState(S_READ);
      }
      break;

    case S_READ:
      if (newSample) {  // ได้ค่าเฉลี่ยชุดใหม่ที่เก็บหลังนิ่งแล้ว
        if (darkPhase ){  // รอบแรก: เก็บค่ามืด แล้วเปิด LED เริ่ม sweep
          darkMv = lastMv;
          darkPhase = false;
          Serial.printf("dark,%d\n", darkMv);
          ledSetDuty(MEASURE_DUTY);
          enterState(S_MOVE);                // จุดแรก = ตำแหน่งปัจจุบัน ผ่านไป S_SETTLE รอ LED นิ่ง
          break;
        }
        if (lightTooLow(lastMv)) {           // LED เปิดแล้วแต่แสงต่ำกว่าเกณฑ์ -> LED/เซ็นเซอร์มีปัญหา
          abortLowLight(lastMv);
          break;
        }
        if (sensorIsSaturated(lastRaw)) Serial.println("เตือน: เซ็นเซอร์อิ่มตัวที่จุดนี้");
        int netMv = lastMv - darkMv;
        recordPoint(stepperPositionMM(), netMv);        // ข้อ 3
        netSendPoint(stepperPositionMM(), lastMv, netMv);
        pointIdx++;
        if (pointIdx >= NUM_POINTS) enterState(S_DONE);
        else                        enterState(S_MOVE);
      }
      break;

    case S_DONE:
      float n, r2;
      if (fitExponent(n, r2)) {
        Serial.printf("exponent,%.3f,R2,%.4f\n", n, r2);
        netSendExponent(n, r2);
      }
      ledSetDuty(0);
      ledSetDuty(0);
      Serial.println("วัดครบทุกจุด -> กลับจุดเริ่มต้น");
      targetMm = MIN_MM;
      enterState(S_HOMING);
      break;
  }
}

void recordPoint(float mm, int netMv) {
  if (nRec < NUM_POINTS) { dArr[nRec] = mm; vArr[nRec] = netMv; nRec++; }
}

// ความชันของ ln(V) เทียบกับ ln(d) ข้ามจุดที่ V>0 และไม่อิ่มตัว
bool fitExponent(float &n, float &r2) {
  double sx=0, sy=0, sxx=0, sxy=0, syy=0; int k=0;
  for (int i = 0; i < nRec; i++) {
    if (vArr[i] <= 0) continue;
    double x = log(dArr[i]), y = log(vArr[i]);
    sx+=x; sy+=y; sxx+=x*x; sxy+=x*y; syy+=y*y; k++;
  }
  if (k < 3) return false;
  double den = k*sxx - sx*sx, num = k*sxy - sx*sy;
  if (den == 0) return false;
  n = num / den;
  double rr = num / sqrt(den * (k*syy - sy*sy));
  r2 = rr * rr;
  return true;
}

void abortMeasure() {
  if (!measuring()) return;
  targetMm = -1;     // จอแสดง -- เพราะไม่มีเป้าหมายแล้ว
  stepperStop();
  ledSetDuty(0);
  enterState(S_IDLE);
  Serial.println("aborted");
}

bool lightTooLow(int mv) {
  return mv < LIGHT_MIN_MV;
}

void abortLowLight(int mv) {
  Serial.printf("ABORT: แสงต่ำเกินเกณฑ์ (%d mV < %d mV) ที่ %.1f mm\n",
                mv, LIGHT_MIN_MV, stepperPositionMM());
  abortMeasure();
}

void setup() {
  Serial.begin(115200);
  ledBegin();
  sensorBegin();
  stepperBegin();
  netBegin();
  displayBegin();
  enterState(S_HOMING);
  Serial.println("Ready. 0-255 = duty, s = start, h = home, x = abort");
}

void loop() {
  sensorUpdate();
  stepperUpdate();
  unsigned long now = millis();
  handleSerial();

  // ---------- คำสั่งจาก Blynk ----------
  netLoop();
  int duty; float mm;
  bool lock = measuring();                   // ช่วงวัดไม่รับคำสั่งเปลี่ยน LED (แต่ยังต้องอ่านทิ้ง ไม่งั้นค้างคิว)
  if (netGetDuty(duty) && !lock) { ledSetDuty(duty); }
  if (netGetTarget(mm) && state == S_IDLE && stepperHomed()) {
    targetMm = constrain(mm, MIN_MM, MAX_MM);
    stepperMoveTo(targetMm);                 // เลื่อนรางมือจาก dashboard (เฉพาะตอน IDLE)
  }
  startCmd = netGetStart() || startRequested;
  if (netGetHome() && state == S_IDLE) {
    enterState(S_HOMING);
  }
  if (netGetAbort()) abortMeasure();
  startRequested = false;

  // ---------- เซ็นเซอร์ ----------
  // main เป็นที่เดียวที่เรียก sensorGetMv() (ล้างแฟลก fresh) แล้วแจ้งสถานะอื่นผ่าน newSample
  newSample = false;
  if (sensorHasNew()) {
    lastMv  = sensorGetMv();
    lastRaw = sensorGetRaw();
    newSample = true;
  }

  // พิมพ์ทุก 200 ms (รูปแบบ label:value ใช้กับ Serial Plotter ได้)
  if (now - prePrint >= PRINT_MS) {
    prePrint = now;
    Serial.print("duty:");  Serial.print(ledGetDuty());
    Serial.print(",raw:");  Serial.print(lastRaw);
    Serial.print(",mV:");   Serial.print(lastMv);
    if (sensorIsSaturated(lastRaw)) Serial.print("  SATURATED");
    Serial.println();
  }

  posMm = stepperHomed() ? stepperPositionMM() : -1;   // -1 = ยังไม่รู้ตำแหน่ง (จอแสดง --)
  measureLoop();

  // ส่งตำแหน่งขึ้น Blynk เมื่อเปลี่ยน (ระหว่างวิ่งส่งทุก 1 วินาที, พอหยุดส่งค่าสุดท้ายทันที)
  static float lastSentPos = -999;
  static unsigned long lastPosSend = 0;
  static unsigned long lastLightSend = 0;
  bool posChanged = (posMm >= 0) && (fabs(posMm - lastSentPos) >= 0.1f);
  if (posChanged && (!stepperBusy() || now - lastPosSend >= 1000)) {
    lastSentPos = posMm;
    lastPosSend = now;
    netSendPosition(posMm);
  }
  if (now - lastLightSend >= 1000) {
    lastLightSend = now;
    netSendLight(lastMv);
  }

  displayUpdate(lastMv, ledGetDuty(), posMm, targetMm,
                state == S_HOMING, netWifiOk(), netMqttOk());
}