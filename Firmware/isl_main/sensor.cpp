#include <Arduino.h>
#include "sensor.h"
#include "config.h"

void sensorBegin(){
  pinMode(LDR_Sensor, INPUT);
  analogReadResolution(12);                          // 0-4095
  analogSetPinAttenuation(LDR_Sensor, ADC_11db);     // รับแรงดันได้ถึง ~3.1-3.3V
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