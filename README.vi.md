# Thiết bị hiển thị trạng thái phần cứng

[English](README.md) | **Tiếng Việt**

Một thiết bị để bàn dùng ESP32-C3 SuperMini và FreeRTOS. Nó hiển thị thông số máy tính (CPU, RAM, GPU), nhiệt độ và độ ẩm phòng trên màn OLED nhỏ, điều khiển bằng núm xoay.

<!-- TODO: GIF demo -->
<!-- ![Demo](Document/GIF/demo.gif) -->

## Tính năng

- Năm màn hình, chuyển bằng encoder:
  1. Nhiệt độ và độ ẩm phòng
  2. Mức dùng CPU và RAM
  3. Tải và nhiệt độ GPU
  4. Biểu đồ CPU (20 mẫu gần nhất)
  5. Biểu đồ GPU (20 mẫu gần nhất)
- Cảnh báo GPU quá nhiệt (≥ 90 °C) bằng còi và màn hình; nhấn núm để tắt.
- Nhận dữ liệu từ PC qua Wi-Fi (UDP), tìm thiết bị bằng tên qua mDNS (`smartmonitor.local`).
- Cấu hình được hai mạng Wi-Fi.

<!-- TODO: ảnh thiết bị hoàn thiện -->
<!-- ![Thiết bị](Document/Image/device.jpg) -->

## Phần cứng

| Linh kiện | Vai trò |
| --- | --- |
| ESP32-C3 SuperMini | Vi điều khiển |
| OLED SSD1306 128×64 (I2C) | Hiển thị |
| Encoder KY-040 | Điều khiển |
| DHT11 | Đo nhiệt độ, độ ẩm |
| Còi buzzer | Cảnh báo |

### Nối dây

| Chân linh kiện | ESP32-C3 |
| --- | --- |
| OLED SDA / SCL | GPIO8 / GPIO9 |
| Encoder CLK / DT / SW | GPIO5 / GPIO6 / GPIO7 |
| DHT11 DATA | GPIO4 |
| Buzzer (+) | GPIO0 |
| VCC của các module | 3V3 |
| GND | GND |

![Sơ đồ nối dây](Document/Image/wiring.png)

*Sơ đồ mang tính minh họa: mạch thật dùng DHT11 và ESP32-C3 SuperMini. Hãy nối theo số GPIO ở trên.*

Vỏ hộp: [bản vẽ cắt Formex](Document/Image/Formex_cutting_layout.png)

## Cách hoạt động

```mermaid
flowchart LR
    PC["PC: pc_monitor.py"] -- "UDP :4210, mỗi 1 s" --> Net[Task mạng]
    DHT[DHT11] --> Sensor[Task cảm biến]
    Enc[Encoder] --> ISR[Ngắt GPIO]
    Net --> Data[("Dữ liệu chung + mutex")]
    Sensor --> Data
    ISR -- queue --> UI[Task giao diện]
    Data --> UI
    UI --> OLED[OLED]
    Net -- semaphore --> Alarm[Task cảnh báo]
    Alarm --> Buzzer[Còi]
```

| Task | Ưu tiên | Nhiệm vụ |
| --- | --- | --- |
| Cảnh báo | 3 | Chờ semaphore rồi bật còi |
| Giao diện | 2 | Xử lý thao tác và vẽ màn hình |
| Cảm biến | 1 | Đọc DHT11 mỗi 2 giây |
| Mạng | 1 | Giữ kết nối Wi-Fi, nhận dữ liệu từ PC |

## Cài đặt

Cần có: PlatformIO, Python 3, mạng Wi-Fi 2.4 GHz mà PC và thiết bị cùng kết nối. Thông số GPU cần card NVIDIA, nếu không sẽ hiện 0.

```bash
git clone https://github.com/BNTGIB/Smart-Hardware-Status-Display-Device.git
cd Smart-Hardware-Status-Display-Device/Smart-desk-monitor
cp include/secrets.example.h include/secrets.h   # rồi điền thông tin Wi-Fi
pio run -t upload
pip install -r PythonScript/requirements.txt
python PythonScript/pc_monitor.py
```

## Những gì mình học được

**Đọc encoder bị nhiễu.** Bản đầu tiên của mình so sánh hai tín hiệu CLK và DT để chọn hướng xoay. Tiếp điểm cơ khí bị dội làm màn hình nhảy lung tung. Nhờ AI, mình biết đến phương pháp Gray code rồi tìm hiểu cách nó hoạt động: trạng thái 2 bit cũ và mới tạo thành chỉ số tra bảng 16 phần tử, trả về +1, −1 hoặc 0. Chuyển trạng thái không hợp lệ được tính là 0, và chỉ gửi sự kiện sau hai bước hợp lệ cùng chiều.

**Chia task với FreeRTOS.** Đây là phần mình đọc lâu nhất. Ngắt chỉ đẩy sự kiện vào queue, dữ liệu chung được bảo vệ bằng mutex, và binary semaphore đánh thức task cảnh báo.

Trong quá trình học, mình cũng dùng AI để hỗ trợ cú pháp và sửa lỗi.

## Tài liệu tham khảo

- [Sơ đồ chân ESP32-C3 SuperMini](https://lastminuteengineers.com/esp32-c3-super-mini-pinout-reference/)
- [Datasheet SSD1306](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf)
- [Cảm biến DHT11](https://www.adafruit.com/product/386)
- [Encoder KY-040](https://www.handsontec.com/dataspecs/module/Rotary%20Encoder.pdf)

## Giấy phép

[MIT](LICENSE)
