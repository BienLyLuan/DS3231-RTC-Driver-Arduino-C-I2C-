#include "DS3231Driver_2.h"
#include <Wire.h>

uint8_t bcd2dec(uint8_t val) {
  return ((val >> 4) * 10) + (val & 0x0F);
}

uint8_t dec2bcd(uint8_t val) {
  return ((val / 10) << 4) | (val % 10);
}

int8_t readRegisters(uint8_t reg, uint8_t *buf, uint8_t len) {
  if (buf == nullptr || len == 0) return -1;

  Wire.beginTransmission(DS3231_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return -3;

  if (Wire.requestFrom(DS3231_ADDR, len) != len) {
    while (Wire.available()) Wire.read();
    return -2;
  }

  for (uint8_t i = 0; i < len; i++) {
    if (!Wire.available()) return -2;
    buf[i] = Wire.read();
  }
  return 0;
}

int8_t writeRegisters(uint8_t reg, const uint8_t *buf, uint8_t len) {
  if (buf == nullptr || len == 0) return -1;

  Wire.beginTransmission(DS3231_ADDR);
  Wire.write(reg);
  for (uint8_t i = 0; i < len; i++) {
    Wire.write(buf[i]);
  }
  if (Wire.endTransmission() != 0) return -3;
  return 0;
}

int8_t writeRegister8(uint8_t reg, uint8_t val) {
  return writeRegisters(reg, &val, 1);
}

int8_t readRegister8(uint8_t reg, uint8_t &val) {
  return readRegisters(reg, &val, 1);
}

int8_t setDateTime(const RTCDateTime &val) {
  uint8_t buf[7] = {
    dec2bcd(val.giay),
    dec2bcd(val.phut),
    dec2bcd(val.gio),
    dec2bcd(val.thu),
    dec2bcd(val.ngay),
    dec2bcd(val.thang),
    dec2bcd(val.nam)
  };
  return writeRegisters(DS3231_REG_SECONDS, buf, 7);
}

int8_t getDateTime(RTCDateTime &out) {
  uint8_t regs[7] = {0};
  int8_t err = readRegisters(DS3231_REG_SECONDS, regs, 7);
  if (err != 0) return err;

  out.giay  = bcd2dec(regs[0]);
  out.phut  = bcd2dec(regs[1]);
  out.gio   = bcd2dec(regs[2] & DS3231_MASK_HOURS);
  out.thu   = bcd2dec(regs[3] & DS3231_MASK_DAY);
  out.ngay  = bcd2dec(regs[4] & DS3231_MASK_DATE);
  out.thang = bcd2dec(regs[5] & DS3231_MASK_MONTH);
  out.nam   = bcd2dec(regs[6]);
  return 0;
}