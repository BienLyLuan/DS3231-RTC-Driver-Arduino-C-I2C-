#include <Wire.h>
#include "DS3231Driver_2.h"

RTCDateTime dt;
unsigned long lastPrint = 0;

void print2(uint8_t v) {
  if (v < 10) Serial.print('0');
  Serial.print(v);
}

void setup() {
  Serial.begin(9600);
  while (!Serial) {}
  Wire.begin();

  RTCDateTime initTime = {0, 33, 18, 4, 16, 12, 26};
  if (setDateTime(initTime) != 0) {
    Serial.println("Set time error");
  }

  Serial.println("Dat set time thanh cong");
}

void loop() {
  if (millis() - lastPrint >= 1000) {
    lastPrint = millis();

    if (getDateTime(dt) != 0) {
      Serial.println("Read error");
      return;
    }

    Serial.print(2000 + dt.nam);
    Serial.print('-');
    print2(dt.thang);
    Serial.print('-');
    print2(dt.ngay);
    Serial.print(' ');
    print2(dt.gio);
    Serial.print(':');
    print2(dt.phut);
    Serial.print(':');
    print2(dt.giay);
    Serial.println();
  }
}