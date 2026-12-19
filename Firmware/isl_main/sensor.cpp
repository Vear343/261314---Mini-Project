#include <Arduino.h>
#include "sensor.h"
#include "config.h"

static unsigned long nextUs = 0;
static long sumRaw = 0, sumMv = 0;
static int  cnt = 0;
static int  lastRaw = 0, lastMv = 0;
static bool fresh = false;

void sensorBegin(){
  pinMode(LDR_Sensor, INPUT);
  analogReadResolution(12);                          // 0-4095
  analogSetPinAttenuation(LDR_Sensor, ADC_11db);     // รับแรงดันได้ถึง ~3.1-3.3V
}

void sensorUpdate(){
  unsigned long now = micros();
  if ((long)(now - nextUs) < 0) return; // ยังไม่ถึงเวลา
  if ((long)(now - nextUs) > 10L * SENSOR_SAMPLE_US) nextUs = now; // loop ช้า ให้ซิงก์ใหม่
  nextUs += SENSOR_SAMPLE_US;           // บวกทีละคาบ ไม่สะสมความคลาด

  sumRaw += analogRead(LDR_Sensor);
  sumMv += analogReadMilliVolts(LDR_Sensor);
  cnt++;

  if (cnt >= SENSOR_AVG_SAMPLES){
    lastRaw = (int)((sumRaw + cnt / 2) / cnt);
    lastMv  = (int)((sumMv  + cnt / 2) / cnt);
    fresh = true;
    sumRaw = 0;
    sumMv = 0;
    cnt = 0;
  }
}

int sensorReadRaw(){
  return analogRead(LDR_Sensor);
}

int sensorReadAvg(int n){
  if ( n < 1) n = 1;
  long sum = 0;
  for (int i = 0; i < n; i++){
    sum += analogRead(LDR_Sensor);
  }
  return (int)((sum + n / 2) / n);  // เฉลี่ยแบบปัดเศษ
}

int sensorReadMv(int n){
  if ( n < 1) n = 1;
  long sum = 0;
  for (int i = 0; i < n; i++){
    sum += analogReadMilliVolts(LDR_Sensor);
  }
  return (int)((sum + n / 2) / n);  // เฉลี่ยแบบปัดเศษ
}

bool sensorIsSaturated(int raw){
  return raw >= SENSOR_SAT_RAW;
}


bool sensorHasNew() {return fresh;}
int sensorGetMv() {fresh = false; return lastMv;}
int sensorGetRaw() {return lastRaw;}
void sensorRestart() { sumRaw = sumMv = 0; cnt = 0; fresh = false;}