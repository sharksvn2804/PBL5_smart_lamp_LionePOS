# Đấu dây đèn ngủ ESP32-C3-DevKitM-1

| Module | Chân module | Kết nối |
|---|---|---|
| WS2812 RGB 24 LED | DIN | GPIO7 qua 74AHCT125 và điện trở 330 Ω |
| HC-SR501 | VCC / GND / OUT | 5 V / GND / GPIO4 |
| TTP223 | VCC / GND / OUT | 3.3 V / GND / GPIO5 |
| BH1750 (GY-302) | VCC / GND | 3.3 V / GND |
| BH1750 | SDA / SCL | GPIO0 / GPIO1 |
| BH1750 | ADDR | GND, địa chỉ 0x23 |

Nối chung GND. Kiểm tra nhãn chân trên module thực tế trước khi cấp nguồn.
Không đưa tín hiệu 5 V vào GPIO ESP32-C3. Tránh GPIO2/8/9 (strapping),
giữ GPIO20/21 cho UART và GPIO18/19 cho USB.

## Nguồn và LED

Dùng nguồn 5 V / 3 A cho cụm LED và board. Dự toán bảo thủ 24 × 60 mA = 1.44 A
cho LED khi trắng toàn phần, cộng dòng board và dự phòng. Không cấp LED qua 3V3.
Cấp 74AHCT125 bằng 5 V, kéo /OE xuống GND, A nhận GPIO7, Y tới DIN qua 330 Ω.
Thêm tụ bypass 100 nF cạnh IC và tụ 470–1000 µF gần nguồn LED.
Nếu board nhận nguồn USB máy tính, cấp nguồn ngoài riêng cho LED và nối chung GND;
không nối chập hai nguồn 5 V. Dùng chụp tán sáng và tránh LED chiếu vào BH1750.

## HC-SR501

OUT module chuẩn là mức 3.3 V. Chọn jumper H (kích hoạt lặp), đặt núm thời gian
giữ tín hiệu ở mức tối thiểu, chỉnh độ nhạy theo phòng. Firmware bỏ qua PIR trong
60 giây đầu. Timeout mặc định 60 giây tính từ lần cuối đọc OUT HIGH, nên thời gian
giữ HIGH của module cộng thêm vào thời gian tắt thực tế. PIR phát hiện chuyển động,
không đảm bảo phát hiện người nằm yên.

## TTP223

Chọn direct/momentary, active HIGH: chạm thì HIGH, thả thì LOW. Không chọn toggle.
Đối chiếu cầu hàn A/B theo module mua được. Cấp 3.3 V để đầu ra phù hợp ESP32-C3.
Chạm ngắn bật/tắt; giữ 5 giây xóa Wi-Fi. Kiểm tra OUT giữ HIGH đủ 5 giây.
Không chạm điện cực trong lúc module tự hiệu chỉnh ngay sau cấp nguồn.

## BH1750

Dùng module có mạch phụ trợ như GY-302, không đấu IC trần theo sơ đồ module.
SDA/SCL cần kéo lên 3.3 V; nếu module chưa có điện trở kéo lên, thêm 4.7 kΩ
cho mỗi đường. Không kéo lên 5 V. Nếu ADDR nối HIGH, đổi LIGHT_I2C_ADDRESS
thành 0x5C trong firmware/main/hardware.h. Bỏ mạch phototransistor cũ.

Dark threshold (lux) trên app có khoảng 0–1000, mặc định 10 lux. Auto bật khi có
chuyển động và 0 <= lux < ngưỡng. Ngưỡng 0 không cho Auto bật đèn mới.
Monitor in PIR, lux, threshold mỗi 10 giây; lux=-1 báo chưa có số đo hoặc lỗi.
Lỗi đọc không bật đèn mới; firmware thử lại sau 5 giây, chạm/app vẫn hoạt động.
Khi nâng cấp, ngưỡng ADC cũ được thay bằng 10 lux; giữ các thiết lập hợp lệ khác.

## Tài liệu

- [ESP32-C3-DevKitM-1](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c3/esp32-c3-devkitm-1/user_guide.html)
- [Nguồn NeoPixel](https://learn.adafruit.com/adafruit-neopixel-uberguide/powering-neopixels)
- [BH1750 ROHM](https://www.mouser.com/datasheet/2/348/bh1750fvi-e-186247.pdf)
- [HC-SR501 SunFounder](https://docs.sunfounder.com/projects/umsk/en/latest/01_components_basic/12-component_pir_motion.html)
- [TTP223 Tontek](https://www.tontek.com.tw/product/category?lang=en&lv1=4&lv2=8)
