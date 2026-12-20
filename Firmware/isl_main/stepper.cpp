#include <Arduino.h>
#include <AccelStepper.h>
#include "stepper.h"
#include "config.h"

// ใช้ออบเจ็กต์เดียวเท่านั้น (สองออบเจ็กต์ที่คุมพินชุดเดียวกันจะนับตำแหน่งแยกกันและเพี้ยน)
// ลำดับพิน (IN1, IN4, IN2, IN3) ตามที่ใช้อยู่ สลับสองตัวแรกเมื่อต้องการกลับทิศ
static AccelStepper stepper1(AccelStepper::FULL4WIRE,
                             STEPPER_INVERT_DIR ? STEP_IN3 : STEP_IN1,
                             STEPPER_INVERT_DIR ? STEP_IN1 : STEP_IN3,
                             STEP_IN2, STEP_IN4);

static bool At_target = false;
static bool homing = false;
static bool homed = false;

void stepperBegin(){
  stepper1.setMaxSpeed(600);
  stepper1.setAcceleration(200);
  pinMode(limit_swch, INPUT);
}

long mmToStep(float mm){
  return lroundf(mm * STEPS_PER_MM);
}

void moveToOrigin(){
  stepper1.setCurrentPosition(0);
  stepper1.setSpeed(-HOMING_SPD);
  homing = true;
  homed = false;
  At_target = false;
}

void stepperSetZero(){
  stepper1.setCurrentPosition(0);
  homed = true;
}

void stepperMoveTo(float mm){
  if (homing) return; // กำลังกลับ home อยู่
  long target = mmToStep(constrain(mm, MIN_MM, MAX_MM));
  if (target == stepper1.targetPosition()) return;  // จุดหมายเดิม ไม่ต้องทำอะไร
  At_target = false;
  stepper1.moveTo(target);
}

void stepperStop(){
  if (homing){
    homing = false;
    stepper1.disableOutputs();
    At_target = true;
    return;
  }
  if (!stepperBusy()) return;
  stepper1.stop();
}

void stepperUpdate(){
  if (homing){
    if (digitalRead(limit_swch) == LOW){ // ชนสวิตช์แล้ว
      stepper1.setCurrentPosition(mmToStep(MIN_MM));
      homing = false;
      homed = true;
      stepper1.disableOutputs();
      At_target = true;
      Serial.printf("Homed: position = %.0f mm\n", MIN_MM);
    }else if (stepper1.currentPosition() < -mmToStep(MAX_MM + 20)){
      homing = false; // วิ่งไกลเกินรางแล้วยังไม่เจอสวิตช์
      stepper1.disableOutputs();
      At_target = true;
      Serial.println("Homing FAILED: limit switch not found");
    }else{
      stepper1.runSpeed(); // เดินด้วยความเร็วคงที่
    }
    return;
  }

  stepper1.run();
  if (!stepperBusy() && !At_target){
    At_target = true;
    stepper1.disableOutputs();
    Serial.println("Motor has stopped");
  }
  return;
}

bool stepperBusy(){
  return homing || stepper1.distanceToGo() != 0;
}

bool stepperHomed(){
  return homed;
}

float stepperPositionMM(){
  return stepper1.currentPosition() / STEPS_PER_MM;
}