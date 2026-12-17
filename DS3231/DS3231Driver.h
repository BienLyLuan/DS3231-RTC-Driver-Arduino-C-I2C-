#ifndef DS3231_DRIVER_H
#define DS3231_DRIVER_H

#include <Arduino.h>
#include <Wire.h>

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

enum class DS3231Err : int8_t {
  OK = 0,
  ERR_INVALID_ARG = -1,
  ERR_SHORT_READ = -2,
  ERR_WIRE_FAIL = -3
};

class DS3231Driver {
public:
  explicit DS3231Driver(TwoWire &wire = Wire, uint8_t addr = DS3231_ADDR);

  DS3231Err setDateTime(const RTCDateTime &val);
  DS3231Err getDateTime(RTCDateTime &out);

  static uint8_t bcd2dec(uint8_t val);
  static uint8_t dec2bcd(uint8_t val);

  DS3231Err writeRegister8(uint8_t reg, uint8_t val);
  DS3231Err readRegister8(uint8_t reg, uint8_t &val);


  DS3231Err readRegisters(uint8_t reg, uint8_t *buf, uint8_t len);
  DS3231Err writeRegisters(uint8_t reg, const uint8_t *buf, uint8_t len);

private:
  TwoWire &_wire;
  uint8_t _addr;
};

#endif