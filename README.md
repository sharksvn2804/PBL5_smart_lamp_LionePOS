# LionePOS — Đèn ngủ thông minh ESP32-C3

Dự án PBL5 sử dụng **ESP32-C3 DevKitM-1** để điều khiển vòng **24 LED WS2812 RGB**, kết hợp cảm biến chuyển động **HC-SR501**, cảm biến ánh sáng **BH1750/GY-302** và cảm biến chạm **TTP223**. Điều khiển từ điện thoại qua ESP RainMaker hoặc chạm trực tiếp trên đèn.

Tài liệu mô tả cấu hình chân và bản firmware gần nhất của dự án. Khi sửa chân, ngưỡng hoặc thời gian trong mã nguồn, cần cập nhật README tương ứng. Các phần Insights, OTA và light-sleep cần được cấu hình và kiểm tra trên thiết bị, không chỉ khai báo thư viện.

## 1. Chức năng

- Bật/tắt, đổi màu và chỉnh độ sáng qua ứng dụng RainMaker/LionePOS.
- Khi `Auto = ON`: trời tối và có chuyển động thì tự bật đèn; không còn chuyển động liên tục đủ thời gian `Timeout` thì tắt.
- Ngưỡng theo **lux đã lọc**: **lux < 5 là tối**, **lux >= 5 là sáng**.
- Khi chuyển sang sáng, đèn đang do chế độ tự động bật sẽ tắt. Người dùng vẫn có thể bật/tắt bằng tay khi trời sáng.
- Khi `Auto = OFF`: cảm biến tiếp tục được đọc và ghi log, nhưng không tự điều khiển đèn.
- Chạm một lần để bật đèn hoặc đổi màu; chạm hai lần để tắt; giữ để tăng/giảm độ sáng luân phiên giữa các lần giữ.
- Hẹn giờ giảm sáng qua `Sleep minutes`, lịch RainMaker và lưu các thiết lập vào NVS.
- Tích hợp dịch vụ OTA, ESP Insights và quản lý nguồn để sử dụng automatic light-sleep khi hệ thống cho phép.

> `Sleep minutes` là hẹn giờ giảm sáng/tắt đèn. **Light-sleep** là trạng thái tiết kiệm điện của ESP32-C3. Đây là hai chức năng khác nhau.

## 2. Phần cứng

| Thiết bị | Số lượng | Ghi chú |
|---|---:|---|
| ESP32-C3 DevKitM-1 | 1 | Chọn đúng target `esp32c3` |
| Vòng WS2812 RGB 24 LED | 1 | Nguồn 5V; đầu vào dữ liệu là `DIN`/`DI` |
| HC-SR501 | 1 | PIR phát hiện chuyển động |
| BH1750/GY-302 | 1 | Đo độ rọi; giao tiếp I2C |
| TTP223 | 1 | Module chạm, chế độ momentary active-HIGH |
| Breadboard mini | 2 | Dùng giữ board và đấu nối |
| Adapter 5V ổn định | 1 | Chọn theo tải; 5V–2A là mốc thực hành cho bộ 24 LED này |
| Điện trở 330–470 Ω | 1 | Nối tiếp đường DATA đến LED |
| Dây nối và cáp USB truyền dữ liệu | Theo nhu cầu | Các thiết bị phải chung GND |
| Bộ chuyển mức 74AHCT125 hoặc tương đương phù hợp | Khuyến nghị | Chuyển DATA 3,3V của ESP thành mức phù hợp LED 5V |
| Tụ 500–1000 µF, điện áp định mức >= 6,3V | Khuyến nghị | Đặt gần đầu nguồn vòng LED, đúng cực |

Nguồn 5V–2A là lựa chọn khởi đầu, không thay thế kiểm tra điện áp và dòng thực tế. Không lấy công suất vòng LED từ GPIO hoặc chân 3V3 của ESP32.

## 3. Bảng nối GPIO

Cấu hình trong `main/hardware.h`:

```c
#define LED_GPIO           7
#define LED_COUNT          24
#define PIR_GPIO           4
#define TOUCH_GPIO         5
#define LIGHT_SDA_GPIO     0
#define LIGHT_SCL_GPIO     1
#define LIGHT_I2C_ADDRESS  0x23
```

| Khối | Chân module | Nối đến |
|---|---|---|
| WS2812 | DIN / DI | GPIO7, qua đường DATA mô tả ở mục 4 |
| WS2812 | 5V / VCC | +5V từ nguồn LED |
| WS2812 | GND | GND chung |
| HC-SR501 | OUT | GPIO4 |
| HC-SR501 | VCC | +5V |
| HC-SR501 | GND | GND chung |
| TTP223 | OUT / I/O / SIG | GPIO5 |
| TTP223 | VCC | 3V3 ESP32 |
| TTP223 | GND | GND ESP32 |
| BH1750 | SDA | GPIO0 |
| BH1750 | SCL | GPIO1 |
| BH1750 | VCC | 3V3 ESP32 |
| BH1750 | GND | GND ESP32 |
| BH1750 | ADDR | GND, chọn địa chỉ `0x23` |

Dự án dùng **5 GPIO khác nhau: 0, 1, 4, 5, 7**. Đây là số GPIO, không phải thứ tự chân vật lý trên hàng header. Đọc ký hiệu in trên board trước khi nối; GPIO8/LED onboard không dùng cho vòng LED ngoài.

### 3.1. BH1750

- SDA nối GPIO0; SCL nối GPIO1; cấp 3,3V; ADDR nối GND.
- Mặt có chip nhận sáng hướng ra phòng; cửa vỏ cần nằm trước chip, không chỉ trước hàng chân cắm.
- Tránh đặt sau nhựa đục hoặc để vòng LED chiếu trực tiếp vào cảm biến. Kiểm tra cả ánh sáng phản xạ khi LED bật.
- Driver dùng địa chỉ `0x23`, I2C 100 kHz. Đọc thất bại hoặc đang chờ phép đo đầu tiên trả về giá trị âm; **không hiểu giá trị âm là trời tối**.

### 3.2. HC-SR501

- Đọc đúng nhãn VCC/OUT/GND; không suy ra thứ tự chân từ một ảnh khác vì module có thể khác hướng lắp.
- Cấp VCC 5V; OUT đưa về GPIO4. Ngõ vào ESP32 phải ở mức logic phù hợp 3,3V, không đưa tín hiệu 5V vào GPIO.
- Firmware chờ PIR ổn định khoảng **60 giây** sau khởi động.
- Để thử timeout ngắn, chỉnh biến trở TIME trên module về thời gian giữ ngắn. Dùng chế độ H nếu muốn module có thể kích lại khi tiếp tục phát hiện chuyển động.
- `HIGH` có thể là khoảng giữ tín hiệu của module, không có nghĩa mỗi dòng HIGH đều là một chuyển động mới.

### 3.3. TTP223

- Cấp VCC 3,3V; OUT nối GPIO5; GND chung.
- Cần chế độ **momentary active-HIGH**: không chạm là LOW, chạm là HIGH và giữ HIGH trong lúc giữ tay.
- Với bản mini đỏ thông dụng, A/B để hở thường tương ứng chế độ này; kiểm tra đúng module trước khi sử dụng. Không chọn chế độ toggle/latching vì firmware cần tự nhận chạm đơn, chạm đôi và giữ.
- Có thể đặt điện cực phía sau một vùng nhựa mỏng, áp sát nhựa và thử độ nhạy trước khi cố định vỏ.

## 4. Nối nguồn và vòng LED

### Khi đang nạp code/xem log bằng USB máy tính

| Nguồn hoặc tín hiệu | Cách nối |
|---|---|
| USB máy tính | Cổng Micro-USB của ESP32 |
| +5V adapter | Chân 5V vòng LED; có thể cấp HC-SR501 |
| GND adapter | GND vòng LED, GND PIR và GND ESP32 |
| 3V3 ESP32 | VCC BH1750 và VCC TTP223 |
| GPIO7 | DATA đến vòng LED |

**Không nối thêm +5V adapter vào chân 5V của ESP32 khi USB máy tính đang cấp nguồn cho board.** Cũng không nối chung đường +5V LED với +5V ESP qua thanh nguồn breadboard trong trường hợp này. Các GND vẫn nối chung.

### Khi chạy độc lập, không nối máy tính

Adapter 5V có thể cấp đồng thời cho chân 5V của ESP32, chân 5V vòng LED và VCC PIR; tất cả chung GND. Rút USB máy tính trước khi dùng cách cấp này. Chương trình đã nạp trong Flash sẽ tự chạy khi cấp nguồn; điều khiển bằng chạm/cảm biến hoạt động tại chỗ, còn điều khiển từ xa cần kết nối mạng phù hợp.

### Đường dữ liệu LED

Cách khuyến nghị cho LED cấp 5V:

**GPIO7 → bộ chuyển mức 3,3V sang 5V → điện trở 330–470 Ω → DIN vòng LED.**

- Bộ chuyển mức, ESP32 và LED phải chung GND; nối theo sơ đồ của bộ chuyển mức đang dùng.
- Nếu thử trực tiếp GPIO7 qua điện trở tới DIN, một số vòng LED vẫn chạy, nhưng không bảo đảm mức logic/độ ổn định. Điện trở không thay chức năng chuyển mức.
- Đặt điện trở gần DIN. Không dùng trở vài kΩ thay cho giá trị trên khi đang kiểm tra độ ổn định.
- `DO`/`DOUT` để trống nếu không nối tiếp một vòng LED khác.
- Dùng dây nguồn LED đủ tiết diện; không cho dòng công suất LED đi vòng qua board ESP32.

## 5. Những file cần có trong repository

Mở terminal tại thư mục chứa `CMakeLists.txt` cấp project và `sdkconfig`.

| Đường dẫn | Vai trò |
|---|---|
| `CMakeLists.txt` | Project ESP-IDF, target ESP32-C3 và đường dẫn RainMaker |
| `sdkconfig` | Cấu hình hiện tại |
| `sdkconfig.defaults` | Cấu hình mặc định nếu dự án sử dụng |
| `partitions.csv` | Cần đưa lên nếu `sdkconfig` chọn bảng partition tùy chỉnh này |
| `main/CMakeLists.txt` | Danh sách file C và component phụ thuộc |
| `main/idf_component.yml` | Manifest cho các component do Component Manager quản lý |
| `dependencies.lock` | Giữ phiên bản dependency đã resolve nếu dự án sử dụng Component Manager |
| `main/app_main.c` | Khởi tạo hệ thống, RainMaker, Insights, PM, OTA |
| `main/hardware.c`, `main/hardware.h` | Driver và cấu hình chân |
| `main/lamp.c`, `main/lamp.h` | Tham số đèn và logic điều khiển |
| `main/touch_input.c`, `main/touch_input.h` | Nhận cử chỉ TTP223 |
| `main/night_pm.c`, `main/night_pm.h` | Quản lý nguồn |
| `main/night_diagnostics.c`, `main/night_diagnostics.h` | Diagnostics/Insights và kiểm tra layout OTA |
| `components/app_wifi/` | Cấu hình Wi-Fi/provisioning của dự án |

Không cần upload `build/`, cache IDE hoặc môi trường Python. Nếu repository mới chỉ có `components/app_wifi`, `main`, `CMakeLists.txt`, `sdkconfig`, hãy kiểm tra các manifest và bảng partition được cấu hình có được đưa lên đầy đủ hay chưa.

## 6. Chuẩn bị môi trường

- Cài Git và ESP-IDF bằng hướng dẫn chính thức của Espressif.
- Môi trường được dùng trong quá trình phát triển dự án là **ESP-IDF v6.0.2**, target **ESP32-C3**. Không mặc định dùng ESP-IDF 4.3.2 từ ví dụ gốc trong sách cho bản firmware này.
- Mở **ESP-IDF Command Prompt** trên Windows để có `idf.py` và toolchain trong PATH.
- Giữ manifest, lockfile và phiên bản RainMaker của bản dự án đã build được. Chưa có commit RainMaker/lockfile hoàn chỉnh trong các nguồn dùng để soạn README này, nên không khẳng định checkout mới nhất nào cũng tương thích.

Kiểm tra terminal:

```bat
idf.py --version
python --version
git --version
```

### 6.1. RainMaker

Nếu đã có checkout `esp-rainmaker`, dùng lại nó. Nếu cần tải mới, thực hiện ở thư mục làm việc mong muốn:

```bat
git clone --recursive https://github.com/espressif/esp-rainmaker.git
```

Lệnh trên lấy checkout mới tại thời điểm tải, chưa bảo đảm tương thích với bản dự án này. Người duy trì nên chốt commit đã build được rồi ghi nó vào tài liệu/release. Với một checkout đã chọn đúng phiên bản, tải đủ submodule:

```bat
git -C "D:\PBL5\esp-rainmaker" submodule update --init --recursive
```

Các đường dẫn `D:\PBL5\...` trong README là ví dụ; thay bằng đường dẫn thực tế trên máy.

## 7. Build, nạp và xem log

### 7.1. Đi tới thư mục firmware

Trong ESP-IDF Command Prompt:

```bat
cd /d "D:\PBL5\firmware"
```

Thư mục này phải chứa `CMakeLists.txt` cấp project, `sdkconfig` và thư mục `main`.

### 7.2. Đặt đường dẫn RainMaker

**CMD:**

```bat
set "RMAKER_PATH=D:\PBL5\esp-rainmaker"
```

**PowerShell:**

```powershell
$env:RMAKER_PATH = "D:\PBL5\esp-rainmaker"
```

Tên đúng là **`RMAKER_PATH`**, không phải `RAIMAKER_PATH`. Biến chỉ áp dụng cho cửa sổ terminal đang đặt nó. Đường dẫn phải trỏ tới thư mục chứa:

```text
components/esp_rainmaker/CMakeLists.txt
```

Nếu CMakeLists hiện tại hard-code đường dẫn của máy cũ, sửa nó để đọc biến trên hoặc chỉnh đường dẫn đúng trên máy mới.

### 7.3. Kiểm tra cấu hình và build

```bat
idf.py menuconfig
idf.py reconfigure
idf.py build
```

- Giữ target `esp32c3`; bản CMake của dự án đã đặt target này.
- Nếu đang dùng `sdkconfig` đã chạy được, không cần chạy lại `set-target` hoặc xóa cấu hình chỉ để build.
- Chỉ với project mới cần thiết lập target lại, có thể dùng `idf.py set-target esp32c3`; lệnh này tái tạo cấu hình target, nên sao lưu cấu hình trước khi dùng.
- Giữ các dependency `led_strip`, `esp_rainmaker`, `esp_insights`, `esp_diagnostics`, `qrcode` và `app_wifi` theo nhu cầu thực tế của mã nguồn. Đừng thêm cùng một component vừa từ checkout ngoài vừa từ managed component nếu chưa xử lý override.

Sau khi build thành công, thư mục `build/` có firmware ứng dụng `.bin` và các file cần nạp.

### 7.4. Nạp firmware

Xem cổng của ESP32 trong **Device Manager → Ports (COM & LPT)**. Ví dụ thiết bị là COM5:

```bat
idf.py -p COM5 -b 460800 flash monitor
```

Thay COM5 bằng cổng thật. Nếu tốc độ nạp không ổn định, thử:

```bat
idf.py -p COM5 -b 115200 flash monitor
```

- Nếu không tự vào chế độ nạp: giữ BOOT, nhấn/thả RESET rồi thả BOOT và nạp lại.
- Đóng chương trình khác đang giữ cổng COM.
- Thoát monitor bằng **Ctrl + ]**.
- Chỉ mở log, không nạp lại: `idf.py -p COM5 monitor`.
- Không dùng `erase-flash` như bước build thông thường vì sẽ xóa dữ liệu trong Flash, gồm cấu hình/NVS và có thể cả dữ liệu nhận diện thiết bị.

## 8. Kết nối ứng dụng RainMaker/LionePOS

1. Nạp firmware và mở monitor.
2. Khi thiết bị chưa có cấu hình Wi-Fi, theo dõi tên provisioning, QR hoặc PoP mà `app_wifi` in ra.
3. Mở ứng dụng ESP RainMaker hoặc bản Android LionePOS của dự án, đăng nhập và chọn thêm thiết bị.
4. Bật Bluetooth và cấp quyền ứng dụng yêu cầu cho quá trình provisioning. Dùng QR hoặc tìm thiết bị theo cơ chế của firmware.
5. Nhập Wi-Fi **2,4 GHz** và mật khẩu. ESP32-C3 không kết nối Wi-Fi 5 GHz.
6. Chờ log nhận IP/MQTT và thiết bị xuất hiện trong danh sách; tên thiết bị trong firmware là `Night Light`.
7. Thử Power, màu, độ sáng, Auto và Timeout.

PoP phụ thuộc cấu hình provisioning; bản khởi tạo dùng `POP_TYPE_RANDOM`, vì vậy đọc log/QR của đúng thiết bị thay vì tự đoán mật khẩu cố định.

Nếu thiết bị đã nhớ Wi-Fi, lần khởi động sau có thể tự kết nối mà không mở provisioning. Khi cần đổi Wi-Fi, dùng cơ chế reset/provisioning thực sự được cài trong `app_wifi`; **không mặc định giữ TTP223 5 giây sẽ reset Wi-Fi** vì bản này dùng giữ để chỉnh độ sáng.

## 9. Sử dụng và kiểm tra cảm biến

### 9.1. Điều khiển bằng chạm

| Thao tác | Kết quả |
|---|---|
| Chạm một lần khi đèn tắt | Bật đèn |
| Chạm một lần khi đèn sáng | Chuyển màu |
| Chạm hai lần nhanh | Tắt đèn |
| Giữ khoảng 700 ms trở lên | Bắt đầu chỉnh độ sáng |
| Thả rồi giữ lần tiếp theo | Đảo chiều tăng/giảm; tại giới hạn firmware chọn chiều còn khả dụng |

Cửa sổ chạm đôi khoảng 500 ms, nên chạm đơn có độ trễ ngắn để phân biệt với chạm đôi. Độ sáng trong bản mã này giới hạn **1–50%**.

### 9.2. Tự động theo ánh sáng/chuyển động

| Điều kiện | Hành vi khi Auto bật |
|---|---|
| Lux đã lọc < 5 và PIR phát hiện chuyển động | Tự bật đèn |
| Đang tối, PIR về LOW liên tục đủ Timeout | Tắt đèn; áp dụng cả đèn bật tay khi vẫn bật Auto |
| Lux đã lọc >= 5 | Không tự bật bằng PIR; đèn do Auto bật sẽ tắt |
| Bật bằng tay khi trời sáng | Đèn vẫn có thể sáng, không bị điều khiển sáng/tối tự tắt ngay |
| Tắt bằng tay | Chặn tự bật lại tức thời; chờ PIR về LOW và hết khoảng bảo vệ |
| Auto tắt | Cảm biến chỉ đo/log; điều khiển bằng tay |

Timeout mặc định là **10 giây**; app có thể đổi và lưu lại, nên thiết bị đã sử dụng có thể đang chạy giá trị khác. Thời gian này được tính khi **PIR ổn định về LOW**, không tính ngay từ lần HIGH đầu tiên. Nếu PIR lại HIGH thì thời gian chờ được bắt đầu lại khi nó về LOW.

`Sleep minutes` đang hoạt động được ưu tiên hơn logic cảm biến. Ngưỡng tối 5 lux của bản firmware gần nhất là cố định, chỉ đọc trên app.

### 9.3. Quy trình thử nhanh

1. Khởi động, chờ PIR ổn định khoảng 60 giây.
2. Bật Auto, kiểm tra Timeout trên app là 10 giây và Sleep minutes bằng 0.
3. Chiếu sáng BH1750 để log có `ambient=BRIGHT`; di chuyển trước PIR: đèn không tự bật.
4. Che ánh sáng trước mắt BH1750 để lux xuống dưới 5; di chuyển trước PIR: đèn bật.
5. Đứng ngoài vùng phát hiện, chờ PIR LOW liên tục 10 giây: đèn tắt.
6. Bật bằng tay khi môi trường sáng: kiểm tra điều khiển tay vẫn hoạt động.
7. Thử chạm đơn, đôi, giữ và điều khiển lại từ app.

Ví dụ log cảm biến (giá trị minh họa):

```text
BH1750: raw=2.10 lux filtered=2.10 lux valid=1 ambient=DARK dark<5 bright>=5.0
PIR: raw=0 stable=0 warmup=0s | Auto=1 Power=1 owner=AUTO block=0 off_in=9s
```

`raw`/`filtered` của dòng BH1750 là lux trước/sau lọc trong ứng dụng, không phải số ADC thô. `off_in=-1s` nghĩa là hiện không có bộ đếm tắt do không chuyển động đang áp dụng, không tự nó chỉ ra lỗi.

## 10. Insights, OTA và power management

### 10.1. Cấu hình PM và Insights

Các tùy chọn chính cần đối chiếu trong `sdkconfig`/`idf.py menuconfig`:

```ini
CONFIG_PM_ENABLE=y
CONFIG_FREERTOS_USE_TICKLESS_IDLE=y
CONFIG_ESP_INSIGHTS_ENABLED=y
CONFIG_ESP_INSIGHTS_TRANSPORT_MQTT=y
```

Nếu component/SDK có hỗ trợ và cần thống kê chi tiết:

```ini
CONFIG_PM_PROFILING=y
CONFIG_PM_LIGHT_SLEEP_CALLBACKS=y
```

Tên và sự xuất hiện của tùy chọn phụ thuộc SDK/component đang dùng. Nếu không tìm thấy, kiểm tra đúng môi trường ESP-IDF và dependency trước; đừng chỉ thêm một dòng cấu hình không được Kconfig định nghĩa. `sdkconfig.defaults` không tự ghi đè lựa chọn đã lưu trong `sdkconfig`.

### 10.2. Insights

Module `night_diagnostics` dùng transport MQTT RainMaker để gửi diagnostics. Đối chiếu quyền node/claiming và tài khoản dashboard theo hướng dẫn Espressif; việc đăng nhập được app điện thoại chưa đủ để bảo đảm xem được diagnostics của mọi node.

Kiểm tra có dữ liệu/sự kiện mới trên dashboard sau khi thiết bị kết nối. Snapshot Power, brightness, motion, lux trong mã này là sự kiện ứng dụng; không mặc định coi chúng là đồ thị custom metric. Heap/RSSI phụ thuộc collector được bật.

### 10.3. OTA

- Giữ dịch vụ OTA đã được bật trong `app_main.c`.
- Bảng partition cần có `otadata` dung lượng tối thiểu `0x2000` và hai app slot `ota_0`, `ota_1` theo kiểm tra runtime của dự án.
- Firmware mới phải vừa slot đích. Giữ các phân vùng NVS/factory/claiming đang dùng; không chép bảng partition của board khác một cách tùy ý.
- Build bản mới, tăng `PROJECT_VER`, dùng quy trình OTA phù hợp cấu hình RainMaker (params hoặc topics/dashboard). Đối chiếu cấu hình OTA thực tế; không mặc định mọi chế độ đều dùng cùng một cách tạo job.
- Kiểm tra thiết bị tải, khởi động lại và báo phiên bản mới thành công. Chỉ thấy dịch vụ OTA trong app chưa chứng minh cập nhật đã chạy.
- OTA dùng file ứng dụng `.bin`, không thay bằng bootloader hoặc partition-table `.bin`. Nếu thay layout partition, lên kế hoạch nạp qua USB thay vì chỉ cập nhật app OTA.

### 10.4. Automatic light-sleep

Mã PM cấu hình DFS khoảng 40–160 MHz và cho phép tự light-sleep; Wi-Fi power-save được yêu cầu khi nhận IP. ESP32 chỉ thực sự ngủ khi lịch task, timer, driver và PM lock cho phép.

Quan sát bộ đếm light-sleep/actual sleep exits tăng qua nhiều lần log. PM lock profiling hỗ trợ kiểm tra nguyên nhân không ngủ. CPU ngủ không làm WS2812 tự tắt: LED vẫn giữ màu và tiếp tục tiêu thụ điện. Muốn đánh giá điện năng toàn bộ đèn cần đo dòng/điện áp thực tế; Insights không thay đồng hồ đo dòng.

## 11. Lỗi thường gặp

| Hiện tượng | Kiểm tra/cách xử lý |
|---|---|
| `Set RMAKER_PATH...` | Tên biến đúng, cùng terminal build; đường dẫn có `components/esp_rainmaker/CMakeLists.txt` |
| `idf.py` không được nhận diện | Mở ESP-IDF terminal hoặc kích hoạt môi trường đúng phiên bản |
| `esp_diagnostics.h: No such file` | Dependency `esp_diagnostics` có được resolve và khai báo cho component dùng nó hay chưa |
| `undefined reference to touch_input_update`, `night_pm_init`... | Thêm file C tương ứng vào `SRCS` của `main/CMakeLists.txt`; chỉ chép header là chưa đủ |
| Không thấy tùy chọn PM/Insights | Kiểm tra SDK, dependency, lựa chọn liên quan và tìm trong menuconfig bằng `/` |
| COM bị bận hoặc không nạp được | Đóng serial monitor khác, kiểm tra dây dữ liệu/cổng COM, thử BOOT/RESET |
| BH1750 đọc lỗi/giá trị âm | Kiểm tra 3V3, GND, SDA0, SCL1, ADDR=GND và đầu nối |
| BH1750 luôn 0 lux | Chiếu sáng trực tiếp vào đúng mắt sensor, kiểm tra vị trí gá, dây/nguồn và dữ liệu đọc; chưa đủ kết luận chip hỏng |
| PIR HIGH nhưng đèn không bật | Kiểm tra Auto, lux hợp lệ, thời gian warm-up, chặn sau tắt tay và hẹn giờ ngủ |
| Đèn không tắt sau 10 giây | PIR còn HIGH/kích lại, TIME phần cứng giữ lâu hoặc Timeout app đang khác 10 giây |
| Đèn tự bật/tắt lặp lại | Kiểm tra ánh sáng LED lọt vào BH1750; ngưỡng duy nhất 5 lux có thể nhạy khi môi trường dao động sát ngưỡng |
| LED nhấp nháy, sai màu hoặc ESP reset | Kiểm tra nguồn 5V, chung GND, DIN/DO, chuyển mức DATA, điện trở và thứ tự màu GRB |
| Giữ TTP223 không chỉnh sáng đúng | Kiểm tra module active-HIGH/momentary, nguồn 3V3, OUT GPIO5 và độ nhạy qua vỏ |
| App báo Offline | Kiểm tra Wi-Fi 2,4 GHz, Internet/MQTT, log reconnect và tài khoản sở hữu node |
| OTA từ chối/lỗi layout | Kiểm tra otadata, hai app slot, kích thước binary, phiên bản và chứng chỉ/kết nối |

## 12. Tài liệu tham khảo

- [ESP32-C3 DevKitM-1 — hướng dẫn board và các cách cấp nguồn](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c3/esp32-c3-devkitm-1/user_guide.html)
- [ESP-IDF — bắt đầu với ESP32-C3](https://docs.espressif.com/projects/esp-idf/en/v6.0.2/esp32c3/get-started/)
- [ESP RainMaker — mã nguồn firmware](https://github.com/espressif/esp-rainmaker)
- [ESP RainMaker — ESP Insights](https://docs.rainmaker.espressif.com/docs/product_overview_section/integrated_solutions/esp-insights/)
- [ESP RainMaker — OTA dashboard](https://docs.rainmaker.espressif.com/docs/dev/dashboard-cli/dashboard-user-guide-ota/)
- [Adafruit NeoPixel — nguồn, điện trở DATA và chuyển mức](https://learn.adafruit.com/adafruit-neopixel-uberguide/best-practices/)

---

**Ghi chú tái lập bản build:** khi phát hành repository, bổ sung commit RainMaker đã dùng và giữ `dependencies.lock` của lần build thành công. Có thể lấy commit bằng `git -C "%RMAKER_PATH%" rev-parse HEAD` trong CMD. README không phải báo cáo rằng checkout GitHub hiện tại đã được build/flash lại và kiểm thử phần cứng độc lập.
