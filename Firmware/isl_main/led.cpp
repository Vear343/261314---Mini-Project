#include <Arduino.h>
#include "led.h"
#include "config.h"

static int currentDuty = 0; // static = มองเห็นเฉพาะในไฟล์นี้

void ledBegin(){
  pinMode(PIN_LED_GATE, OUTPUT);
  analogWriteFrequency(PIN_LED_GATE, LED_PWM_FREQ_HZ);
  analogWriteResolution(PIN_LED_GATE, 8);
  ledSetDuty(0);
}

void ledSetDuty(int duty){
  currentDuty = constrain(duty, 0, LED_MAX_DUTY);
  analogWrite(PIN_LED_GATE, currentDuty);
}

int ledGetDuty() {
  return currentDuty;
}
