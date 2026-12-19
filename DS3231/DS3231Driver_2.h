#pragma once
#include <stdint.h>

#define DS3231_ADDR        0x68
#define DS3231_REG_SECONDS 0x00
#define DS3231_MASK_HOURS  0x3F
#define DS3231_MASK_DAY    0x07
#define DS3231_MASK_DATE   0x3F
#define DS3231_MASK_MONTH  0x1F

struct RTCDateTime {
  uint8_t giay;
  uint8_t phut;
  uint8_t gio;
  uint8_t thu;
  uint8_t ngay;
  uint8_t thang;
  uint8_t nam;
};

uint8_t bcd2dec(uint8_t val);
uint8_t dec2bcd(uint8_t val);

int8_t readRegisters(uint8_t reg, uint8_t *buf, uint8_t len);
int8_t writeRegisters(uint8_t reg, const uint8_t *buf, uint8_t len);

int8_t writeRegister8(uint8_t reg, uint8_t val);
int8_t readRegister8(uint8_t reg, uint8_t &val);

int8_t setDateTime(const RTCDateTime &val);
int8_t getDateTime(RTCDateTime &out);