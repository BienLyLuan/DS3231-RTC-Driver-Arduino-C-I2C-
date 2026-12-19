# DS3231 RTC Driver – Arduino (I2C, viết từ thanh ghi)

Driver C++ tham khảo cho IC thời gian thực **DS3231**, giao tiếp **I2C** trực tiếp ở mức thanh ghi (không dùng thư viện RTClib), chạy trên **Arduino Uno**. Đọc/ghi ngày giờ dạng BCD, xử lý lỗi bằng mã trả về `int8_t`, chia tầng rõ ràng (Wire → thanh ghi → chuyển đổi BCD → API ngày giờ).

> *A register-level, layered I2C driver for the DS3231 RTC written from the datasheet, with integer error codes and BCD conversion – no third-party RTC library.*

![Serial Monitor](docs/serial_monitor.png)

*Serial Monitor: kiểm tra chuyển đổi BCD với mọi giá trị 0..99 (`bcd2dec(dec2bcd(i)) == i`), sau đó đọc thời gian từ DS3231 mỗi giây.*

---

## Tính năng

- Đặt thời gian (`setDateTime`) và đọc thời gian (`getDateTime`) qua 7 thanh ghi `0x00–0x06`
- Đọc/ghi nhiều thanh ghi liên tiếp nhờ cơ chế tự tăng con trỏ thanh ghi của DS3231
- Repeated START (`endTransmission(false)`) khi đọc, không nhả bus giữa pha ghi địa chỉ và pha đọc
- Mã lỗi trả về kiểu `int8_t`:

  | Giá trị | Ý nghĩa |
  |---|---|
  | `0` | Thành công |
  | `-1` | Tham số sai (`buf` là `nullptr` hoặc `len` = 0) |
  | `-2` | Đọc thiếu byte (chip trả về ít hơn số byte yêu cầu) |
  | `-3` | Lỗi bus I2C (`endTransmission()` khác 0, VD: không có ACK) |

- Kiểm tra con trỏ `nullptr`, độ dài 0, xả buffer khi đọc thiếu byte
- Viết dạng hàm C thuần (không dùng class), dùng bus `Wire` mặc định và địa chỉ `0x68`

## Phần cứng

| Thiết bị | Ghi chú |
|---|---|
| Arduino Uno | MCU chính |
| Module DS3231 (VD: ZS-042) | Có sẵn điện trở kéo lên SDA/SCL, khe pin CR2032 |

| DS3231 | Arduino Uno |
|---|---|
| VCC | 5V |
| GND | GND |
| SDA | A4 |
| SCL | A5 |

![Sơ đồ nguyên lý tham khảo](docs/schematic_reference.png)

*Sơ đồ nguyên lý tham khảo của module DS3231: điện trở kéo lên 10 kΩ cho SDA/SCL, pin CR1220 ở VBAT, tụ lọc ở VCC.*

## Kiến trúc driver

```
┌──────────────────────────────────────────────┐
│ Layer 4  setDateTime() / getDateTime()       │  API ngày giờ (struct RTCDateTime)
├──────────────────────────────────────────────┤
│ Layer 3  bcd2dec() / dec2bcd()               │  Chuyển đổi BCD <-> thập phân
├──────────────────────────────────────────────┤
│ Layer 2  readRegister8() / writeRegister8()  │  Đọc/ghi 1 thanh ghi
├──────────────────────────────────────────────┤
│ Layer 1  readRegisters() / writeRegisters()  │  Tầng DUY NHẤT gọi Wire
└──────────────────────────────────────────────┘
```

Chỉ Layer 1 được phép gọi `Wire`; các tầng trên đều đi qua nó → dễ đổi bus, dễ kiểm tra lỗi tập trung một chỗ.

### Luồng đọc thanh ghi (I2C)

```
START → [0x68 | W] → [reg] → Repeated START → [0x68 | R] → data[0..len-1] → STOP
```

### Bản đồ thanh ghi thời gian

| Địa chỉ | Nội dung | Mask dùng khi đọc |
|---|---|---|
| 0x00 | Giây | – |
| 0x01 | Phút | – |
| 0x02 | Giờ | `0x3F` (bỏ bit 12/24h) |
| 0x03 | Thứ (1–7) | `0x07` |
| 0x04 | Ngày | `0x3F` |
| 0x05 | Tháng | `0x1F` (bỏ bit Century) |
| 0x06 | Năm (00–99) | – |

![Timekeeping Registers](docs/timekeeping_registers.png)

*Datasheet Figure 1: bản đồ thanh ghi của DS3231. Driver dùng 7 thanh ghi đầu `00h–06h`; các bit 12/24, AM/PM và Century bị bỏ qua bằng mask.*

## Tìm hiểu phần cứng DS3231 (từ datasheet)

### Block diagram – các cụm chức năng

![Block Diagram](docs/block_diagram.png)

*Datasheet: Block Diagram của DS3231.*

**1. Cụm nguồn – `VCC`, `VBAT`, `GND` → `POWER CONTROL`**
VCC là nguồn chính, VBAT là pin dự phòng. Khối Power Control tự động chọn nguồn để nuôi hệ thống, nên khi mất VCC đồng hồ vẫn tiếp tục chạy bằng pin.

**2. Cụm tạo xung và bù nhiệt – `OSCILLATOR AND CAPACITOR ARRAY` → `CONTROL LOGIC/DIVIDER` + `TEMPERATURE SENSOR`**
DS3231 tích hợp sẵn thạch anh 32.768 kHz bên trong (TCXO). Tần số thạch anh bị trôi khi nhiệt độ lệch khỏi khoảng 25 °C → cảm biến nhiệt độ đo định kỳ, logic điều khiển chỉnh mảng tụ (capacitor array) để bù, giữ cho tần số dao động luôn chuẩn. Bộ chia tạo ra xung 1 Hz cho bộ đếm thời gian.

**3. Cụm giao tiếp I2C – `I2C INTERFACE AND ADDRESS REGISTER DECODE`**
MCU giao tiếp với DS3231 qua 2 dây SCL và SDA:
- Đọc/ghi giây, phút, giờ, ngày, tháng, năm → `CLOCK AND CALENDAR REGISTERS`
- Đặt báo thức, bật INT/SQW, kiểm tra cờ lỗi → `ALARM, STATUS, AND CONTROL REGISTERS`
- `USER BUFFER (7 BYTES)`: khi bắt đầu đọc, 7 byte thời gian được chụp vào buffer này nên dữ liệu đọc ra luôn nhất quán, không bị lệch giữa chừng khi đồng hồ đang tăng.

**4. Cụm ngõ ra – `SQUARE-WAVE BUFFER; INT/SQW CONTROL`, `RST`**
- Các ngõ ra dùng transistor N-MOSFET kiểu open-drain: chỉ kéo được xuống mức thấp → cần điện trở pull-up.
- `32kHz`: xuất xung vuông 32.768 kHz.
- `INT/SQW`: ở chế độ INT, chân bình thường ở mức cao và kéo xuống thấp khi có ngắt; ở chế độ SQW, chân xuất xung vuông có thể chọn tần số.
- `RST`: đã có sẵn pull-up bên trong nên không cần gắn thêm.

### Lưu ý khi thiết kế mạch

![Pin Description](docs/pin_description.png)

*Datasheet: Pin Description.*

| Chân | Lưu ý |
|---|---|
| Pin 5–12 (N.C.) | Datasheet yêu cầu bắt buộc nối GND |
| Pin 4 (~RST) | Không gắn điện trở kéo lên ngoài, vì bên trong đã có pull-up lên VCC |
| Pin 2 (VCC) | Cần tụ lọc 0.1 µF – 1 µF đặt sát chân; nếu không dùng thì nối GND, không để thả nổi |
| Pin 14 (VBAT) | Không cần tụ khi chỉ làm nguồn dự phòng (khi làm nguồn chính thì dùng tụ rò thấp 0.1 µF – 1 µF). Có sẵn mạch chống sạc ngược cho pin lithium sơ cấp (CR2032) nên không cần diode ngoài. Nếu không dùng thì nối GND |
| Pin 3 (INT/SQW) | Open-drain đa chức năng, cần pull-up tới nguồn ≤ 5.5 V |

**Pin 3 (INT/SQW) chi tiết:**
- Mặc định khi cấp nguồn: `INTCN = 1` (chế độ ngắt, tích cực mức thấp), các báo thức đang tắt.
- `INTCN = 0` – chế độ SQW: xuất sóng vuông, tần số chọn bằng hai bit `RS2:RS1`.
- `INTCN = 1` – chế độ INT: chân kích hoạt khi thanh ghi thời gian khớp thanh ghi báo thức (và báo thức đó đang được bật).

## Cách chạy

1. Mở `DS3231/DS3231.ino` bằng Arduino IDE (3 file nằm cùng thư mục sketch).
2. Chọn board **Arduino Uno**, đúng cổng COM, nạp code.
3. Mở Serial Monitor ở **9600 baud**.

Sketch đặt thời gian ban đầu `2026-12-16 18:33:00` trong `setup()`, sau đó in thời gian mỗi giây:

```
Dat set time thanh cong
2026-12-16 18:33:01
2026-12-16 18:33:02
2026-12-16 18:33:03
```

> Lưu ý: vì `setDateTime()` nằm trong `setup()`, mỗi lần reset board thời gian sẽ bị đặt lại về giá trị trên. Muốn giữ giờ bằng pin, nạp một lần để set giờ rồi comment dòng đó và nạp lại.

## Cấu trúc thư mục

```
DS3231-RTC-Driver/
├── DS3231/
│   ├── DS3231.ino          # Sketch demo: set giờ, in ra Serial mỗi 1 s
│   ├── DS3231Driver_2.h    # Khai báo struct, hàm, địa chỉ & mask
│   └── DS3231Driver_2.cpp  # Cài đặt driver 4 tầng
├── docs/
│   ├── serial_monitor.png        # Kết quả chạy
│   └── *.png                     # Hình trích từ datasheet và sơ đồ tham khảo
└── README.md
```

## Hướng phát triển

- Hỗ trợ chế độ 12h (AM/PM) và bit Century
- Kiểm tra cờ OSF (Oscillator Stop Flag) để biết RTC có từng mất nguồn
- Báo thức Alarm 1/2 + ngắt INT trên chân Arduino
- Cấu hình SQW (1 Hz, 1.024 kHz, 4.096 kHz, 8.192 kHz)
- Đọc nhiệt độ từ thanh ghi `0x11–0x12`

## Tài liệu tham khảo

- [DS3231 Datasheet – Analog Devices (Maxim Integrated)](https://www.analog.com/media/en/technical-documentation/data-sheets/DS3231.pdf)
