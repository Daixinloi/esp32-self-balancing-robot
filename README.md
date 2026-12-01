# Xe tự cân bằng ESP32

Dự án học tập của **Trần Quốc Đại**, sinh viên Trường Đại học Công nghệ.
Mã nguồn điều khiển xe hai bánh tự cân bằng bằng ESP32 và MPU6050, có giao diện web điều chỉnh tham số qua Wi-Fi.

## Chức năng trong mã nguồn

- Đọc gia tốc và tốc độ góc MPU6050 qua I2C, địa chỉ `0x68`.
- Ước lượng góc nghiêng bằng lọc kết hợp gia tốc và con quay hồi chuyển.
- Điều khiển động cơ bằng PID; vòng điều khiển được lập lịch khoảng 5 ms.
- Điều chỉnh Kp, Ki, Kd, góc cân bằng, giới hạn thay đổi đầu ra, deadband và start boost qua web.
- Dừng động cơ khi góc lệch vượt 40 độ so với góc cân bằng.
- Xuất dữ liệu chẩn đoán qua Serial ở 115200 baud.

## Thành phần

ESP32, MPU6050, hai động cơ DC và driver hai kênh có đầu vào điều khiển chiều cùng ENA/ENB. Mã nguồn không xác định mẫu driver, động cơ hoặc bộ nguồn cụ thể.

## Chân kết nối theo code

| Tín hiệu | GPIO ESP32 |
|---|---:|
| MPU6050 SDA | 21 |
| MPU6050 SCL | 22 |
| IN1 | 26 |
| IN2 | 27 |
| IN3 | 16 |
| IN4 | 17 |
| ENA PWM | 25 |
| ENB PWM | 33 |

## Mở và chạy

1. Mở `xecanbang/xecanbang.ino` trong Arduino IDE.
2. Cài hỗ trợ board ESP32 và chọn đúng board/cổng của thiết bị.
3. Các header được sử dụng: `WiFi.h`, `WebServer.h`, `Wire.h`.
4. Nạp code; mở Serial Monitor ở 115200 baud.
5. Kết nối mạng do ESP32 phát: `ESP32_BALANCE`; mật khẩu mặc định trong code: `12345678`.
6. Mở địa chỉ IP được in qua Serial để truy cập giao diện chỉnh tham số.
7. Kiểm tra chiều động cơ, hướng lắp MPU và hiệu chỉnh tham số theo xe thực tế.

## Tham số ban đầu

Kp = 33.9; Ki = 3.38; Kd = 0.8; balance_offset = 1.4; maxChange = 25; deadband = 0.1; startBoost = 47.

## Trạng thái và phần cần bổ sung

Code được giữ nguyên từ file cung cấp. Bản đóng gói này chưa được biên dịch hoặc thử trên phần cứng; chưa xác định phiên bản ESP32 Arduino core đã dùng. Các ngưỡng điều khiển trong code không thay thế việc kiểm tra thực tế.

- Thời gian thực hiện: [Điền]
- Hình thức cá nhân / nhóm và đóng góp: [Điền]
- Kết quả đo, video demo và ảnh lắp ráp: [Bổ sung]
