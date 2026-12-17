#include "DS3231Driver.h"

DS3231Driver::DS3231Driver(TwoWire &wire, uint8_t addr)
  : _wire(wire), _addr(addr) {}

//đây là contructor (hàm khởi tạo) hàm chạy 1 lần khi đối tượng DS3231Driver được khởi tạo thuộc class DS3231Driver có 2 thuộc tính _wire, _addr 
//do là contructor nên _wire, _addr được khởi tạo với giá trị là wire và addr 

// Layer 1: cho DUY NHAT goi Wire
//Layer 1: Nói chuyện trực tiếp với chip
//Đây là tầng duy nhất được gọi Wire. Các tầng phía trên đều đi qua tầng này.
DS3231Err DS3231Driver::readRegisters(uint8_t reg, uint8_t *buf, uint8_t len) {
  if (buf == nullptr || len == 0) return DS3231Err::ERR_INVALID_ARG;

//định nghĩa phương thức (chức năng) readRegisters nhận vào 3 giá trị
//thanh ghi cần đọc (reg),số lượng cần đọc (len), nơi lưu trữ dữ liệu đọc được từ reg (buf)
//nếu buffer(bộ đệm chưa khởi tạo) hoặc số lượng cần đọc là 0 thì trả về giá trị ERR_INVALID_ARG (-1) định nghĩa trong DS3231Driver.h

  _wire.beginTransmission(_addr);
  _wire.write(reg);
  if (_wire.endTransmission(false) != 0) return DS3231Err::ERR_WIRE_FAIL;

//tiến hành beginTransmisson gửi lệnh start kèm địa chỉ DS3231 -> wire.write ghi xuống địa chỉ thanh ghi cần đọc
//_wire.endTransmission(false) ko gửi điều kiện stop để chuyển qua chế độ đọc tránh master khác can thiệp
 
  if (_wire.requestFrom(_addr, len) != len) {
    while (_wire.available()) _wire.read();
    return DS3231Err::ERR_SHORT_READ;
  }

  for (uint8_t i = 0; i < len; i++) {
    if (!_wire.available()) return DS3231Err::ERR_SHORT_READ;
    buf[i] = _wire.read();
  }
  return DS3231Err::OK;
}

DS3231Err DS3231Driver::writeRegisters(uint8_t reg, const uint8_t *buf, uint8_t len) {
  if (buf == nullptr || len == 0) return DS3231Err::ERR_INVALID_ARG;

  _wire.beginTransmission(_addr);
  _wire.write(reg);
  for (uint8_t i = 0; i < len; i++) {
    _wire.write(buf[i]);
  }
  if (_wire.endTransmission() != 0) return DS3231Err::ERR_WIRE_FAIL;
  return DS3231Err::OK;
}

// Layer 2
DS3231Err DS3231Driver::writeRegister8(uint8_t reg, uint8_t val) {
  return writeRegisters(reg, &val, 1);
}

DS3231Err DS3231Driver::readRegister8(uint8_t reg, uint8_t &val) {
  return readRegisters(reg, &val, 1);
}

// Layer 3
uint8_t DS3231Driver::bcd2dec(uint8_t val) {
  return ((val >> 4) * 10) + (val & 0x0F);
}

uint8_t DS3231Driver::dec2bcd(uint8_t val) {
  return ((val / 10) << 4) | (val % 10);
}

// Layer 4
DS3231Err DS3231Driver::setDateTime(const RTCDateTime &val) {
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

DS3231Err DS3231Driver::getDateTime(RTCDateTime &out) {
  uint8_t regs[7] = {0};
  DS3231Err err = readRegisters(DS3231_REG_SECONDS, regs, 7);
  if (err != DS3231Err::OK) return err;

  out.giay  = bcd2dec(regs[0]);
  out.phut  = bcd2dec(regs[1]);
  out.gio   = bcd2dec(regs[2] & DS3231_MASK_HOURS);
  out.thu   = bcd2dec(regs[3] & DS3231_MASK_DAY);
  out.ngay  = bcd2dec(regs[4] & DS3231_MASK_DATE);
  out.thang = bcd2dec(regs[5] & DS3231_MASK_MONTH);
  out.nam   = bcd2dec(regs[6]);
  return DS3231Err::OK;
}