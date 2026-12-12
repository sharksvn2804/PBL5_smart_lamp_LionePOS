# LionePOS — Đèn ngủ thông minh ESP32-C3

Dự án PBL5 sử dụng **ESP32-C3 DevKitM-1**, vòng **24 LED WS2812 RGB**, cảm biến chuyển động **HC-SR501**, cảm biến ánh sáng **BH1750** và cảm biến chạm **TTP223**. Ứng dụng Android **LionePOS** được tùy biến từ ESP RainMaker để điều khiển đèn.

> **Chọn đúng thư mục trước khi chạy:** firmware ESP-IDF nằm **ngay tại thư mục gốc repository**, nơi có `CMakeLists.txt`, `sdkconfig`, `main/` và `components/`. App Android là project riêng trong **`app_android/`**. Không chạy `idf.py` bên trong `main/` hoặc `app_android/`; không tìm thêm đường dẫn `final/firmware/` trong repo này.

## Bắt đầu nhanh

1. Trên trang repository, chọn **Code → Download ZIP**, giải nén toàn bộ. Ví dụ đặt thư mục gốc dự án thành `D:\PBL5\LionePOS`.
2. Cài/kích hoạt **ESP-IDF v6.0.2**, tải checkout **ESP RainMaker** và đặt `RMAKER_PATH` theo mục 6–7.
3. Mở **ESP-IDF Command Prompt**, vào thư mục gốc repo, build rồi flash ESP32-C3.
4. Mở **`app_android/`** bằng Android Studio để build/cài LionePOS; xem mục 8. Nếu chỉ muốn thử firmware, có thể dùng ứng dụng ESP RainMaker tương thích với cùng dịch vụ cloud.
5. Thêm đèn trong app, cấu hình Wi-Fi **2,4 GHz**, chờ PIR ổn định rồi thử các chức năng theo mục 9.

**Hai bản build độc lập:** `idf.py build` tạo firmware cho ESP32; Android Studio/Gradle tạo APK cho điện thoại. Build một bên không tự cập nhật bên còn lại.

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

## 5. Cấu trúc repository và cách tải mã nguồn

### 5.1. Cấu trúc thư mục

Các mục chính ở **thư mục gốc repository**:

```text
LionePOS/                         ← thư mục gốc firmware; tên có thể khác sau khi tải
├── app_android/                  ← project Android LionePOS
├── artifacts/                    ← sản phẩm build/tệp đính kèm nếu được cung cấp
├── components/
│   └── app_wifi/                 ← component Wi-Fi/provisioning nội bộ
├── docs/                         ← tài liệu, sơ đồ, hình ảnh của dự án
├── main/                         ← mã nguồn firmware ESP32-C3
│   ├── CMakeLists.txt
│   ├── idf_component.yml
│   ├── app_main.c
│   ├── hardware.c / hardware.h
│   ├── lamp.c / lamp.h
│   ├── touch_input.c / touch_input.h
│   ├── night_pm.c / night_pm.h
│   └── night_diagnostics.c / night_diagnostics.h
├── CMakeLists.txt                ← chạy idf.py tại thư mục chứa file này
├── README.md
├── dependencies.lock
├── partitions.csv
└── sdkconfig
```

Các tên file trong `main/` là các module mà bản firmware được mô tả trong tài liệu sử dụng. Nếu bản tải về thiếu file mà `main/CMakeLists.txt` đăng ký, cần lấy lại đầy đủ cùng một phiên bản mã nguồn. `sdkconfig.defaults` chỉ cần giữ nếu bản repo/release có cung cấp; không bắt buộc tự tạo thêm.

GitHub có thể hiển thị `components/app_wifi` trên cùng một dòng do gộp thư mục. Khi tải về, đường dẫn thực vẫn là `components\app_wifi`.

### 5.2. Tải bằng ZIP — cách dễ nhất

1. Mở trang repository GitHub của dự án, chọn branch hoặc release muốn sử dụng.
2. Bấm **Code → Download ZIP** để lấy **toàn bộ repository**.
3. Dùng **Extract All/Giải nén tất cả**. Không build trực tiếp từ cửa sổ xem tệp ZIP.
4. Có thể đổi tên thư mục đã giải nén thành `LionePOS` và đặt tại `D:\PBL5\LionePOS` để dùng nguyên các đường dẫn ví dụ bên dưới.
5. Mở thư mục đó và xác nhận nhìn thấy cùng lúc `CMakeLists.txt`, `sdkconfig`, `main/`, `components/` và `app_android/`.

**Không chỉ tải riêng `main/`, file C hoặc thư mục `artifacts/`.** Firmware cần cả cấu hình CMake, dependency manifest, lockfile, component Wi-Fi và partition table của cùng phiên bản.

Nếu repo sử dụng Git submodule, ZIP không cung cấp nội dung đầy đủ của submodule; khi đó dùng cách Git dưới đây. Checkout `esp-rainmaker` ngoài dự án cũng cần được chuẩn bị riêng theo mục 6.2.

### 5.3. Tải bằng Git

Trên GitHub chọn **Code → HTTPS → Copy URL**, sau đó chạy trong CMD:

```bat
cd /d "D:\PBL5"
git clone --recursive <REPOSITORY_URL> LionePOS
cd LionePOS
git submodule update --init --recursive
```

Thay **toàn bộ** `<REPOSITORY_URL>` bằng URL HTTPS vừa sao chép, bỏ cả dấu `<` và `>`; không dán nguyên placeholder vào CMD. Nếu chưa có `D:\PBL5`, tạo thư mục đó trước. Không clone đè vào một thư mục `LionePOS` đã có dữ liệu.

Muốn cập nhật checkout đã có, giữ lại thay đổi riêng của bạn trước, rồi chạy tại thư mục gốc:

```bat
git pull --ff-only
git submodule update --init --recursive
```

### 5.4. Các thư mục được tạo khi build

- `build/`: CMake/Ninja tạo ra; không cần tải từ máy người khác.
- `managed_components/`: Component Manager tải dựa trên `idf_component.yml` và `dependencies.lock`; cần Internet ở lần resolve đầu.
- `.gradle/` và các thư mục Android `build/`: Gradle tạo ra.

Giữ `dependencies.lock` của bản repo. Không xóa lockfile để chữa mọi lỗi dependency, và không tự sửa mã nguồn trong `managed_components/` làm cách cài đặt thông thường.

## 6. Chuẩn bị môi trường

### 6.1. ESP-IDF và công cụ

- Board: **ESP32-C3 DevKitM-1**, target **`esp32c3`**.
- Phiên bản ESP-IDF đã dùng trong các log phát triển dự án: **v6.0.2**. Đây là mốc môi trường để tái lập; không dùng mặc định ESP-IDF 4.x theo ví dụ gốc trong sách.
- Cài Git, ESP-IDF cùng toolchain/Python được trình cài đặt hỗ trợ và driver USB-UART nếu máy chưa nhận board.
- Dùng **ESP-IDF Command Prompt** hoặc terminal ESP-IDF trong VS Code đã kích hoạt đúng bộ công cụ. CMD thường chưa kích hoạt IDF sẽ không tìm được `idf.py`.

Kiểm tra:

```bat
idf.py --version
python --version
git --version
```

Kết quả đầu tiên cần đúng ESP-IDF bạn định dùng. Không cài ngẫu nhiên thêm Python/toolchain riêng nếu môi trường ESP-IDF đã cung cấp chúng.

### 6.2. Checkout ESP RainMaker ngoài dự án

Với cấu hình CMake đọc `RMAKER_PATH`, đặt RainMaker cạnh repo để dễ quản lý:

```text
D:\PBL5\
├── LionePOS\          ← mã dự án vừa tải
└── esp-rainmaker\     ← dependency bên ngoài
```

Nếu đã có checkout RainMaker từng build thành công với dự án, dùng lại checkout đó. Nếu chưa có:

```bat
cd /d "D:\PBL5"
git clone --recursive https://github.com/espressif/esp-rainmaker.git
```

Sau khi tải hoặc chuyển sang revision phù hợp:

```bat
git -C "D:\PBL5\esp-rainmaker" submodule update --init --recursive
```

**Lưu ý phiên bản:** README nguồn chưa chốt commit/tag RainMaker đã kiểm thử. Lệnh clone mặc định lấy branch hiện tại nên chưa bảo đảm cùng phiên bản dependency như máy phát triển. Nếu release cung cấp commit/tag, checkout đúng revision đó rồi cập nhật submodule; không tự nâng toàn bộ dependency lên bản mới nhất chỉ để build.

Nếu manifest/CMake của một release đã chuyển sang dùng RainMaker hoàn toàn qua Component Manager, làm theo release đó; không đồng thời thêm một bản RainMaker trùng tên từ checkout ngoài.

## 7. Build, flash và monitor firmware

Các lệnh CMD bên dưới giả sử repo nằm ở `D:\PBL5\LionePOS`, RainMaker nằm ở `D:\PBL5\esp-rainmaker`. Thay đường dẫn nếu máy bạn khác.

### 7.1. Vào đúng thư mục và đặt RMAKER_PATH

Mở **ESP-IDF Command Prompt**, chạy:

```bat
cd /d "D:\PBL5\LionePOS"
set "RMAKER_PATH=D:\PBL5\esp-rainmaker"
dir CMakeLists.txt sdkconfig main\CMakeLists.txt main\idf_component.yml partitions.csv dependencies.lock
dir "%RMAKER_PATH%\components\esp_rainmaker\CMakeLists.txt"
```

Các lệnh `dir` phải tìm thấy các file tương ứng. Nếu không thấy, kiểm tra xem bạn có đang ở lớp thư mục cha của ZIP đã giải nén hay không.

Tên biến chính xác là **`RMAKER_PATH`**, không phải `RAIMAKER_PATH`. Cú pháp `set "TÊN=giá trị"` tránh đưa khoảng trắng cuối dòng vào đường dẫn. Biến chỉ có hiệu lực trong terminal đang đặt; mở terminal mới phải đặt lại.

Nếu dùng **PowerShell đã kích hoạt ESP-IDF**, dùng cú pháp khác:

```powershell
Set-Location "D:\PBL5\LionePOS"
$env:RMAKER_PATH = "D:\PBL5\esp-rainmaker"
Test-Path "$env:RMAKER_PATH/components/esp_rainmaker/CMakeLists.txt"
```

`Test-Path` cần trả về `True`. Không dùng lệnh `set` của CMD để đặt biến môi trường trong PowerShell.

### 7.2. Cấu hình và build

Tại **thư mục gốc repository**:

```bat
idf.py reconfigure
idf.py build
```

Lần đầu Component Manager có thể cần thời gian tải dependency. File đúng là **`main/idf_component.yml`**; `dependencies.lock` không thay thế manifest này. Không cần tự chép `led_strip`, `qrcode`, Insights hoặc Diagnostics từ một project khác.

- Dùng `sdkconfig` đi kèm repo làm điểm xuất phát.
- Nếu CMake đã đặt `IDF_TARGET=esp32c3` và cấu hình đúng, không cần `set-target` mỗi lần build.
- Chỉ khi thực sự cần đổi/chọn lại target, sao lưu cấu hình trước rồi dùng `idf.py set-target esp32c3`; lệnh này tái tạo cấu hình và có thể thay đổi thiết lập đã lưu.
- Muốn xem/chỉnh cấu hình: `idf.py menuconfig`, lưu rồi build lại. Không bắt buộc mở menuconfig khi chỉ build lại bản cấu hình đã có.
- Khi lỗi cấu hình do đường dẫn cache từ máy khác, bỏ cache build bằng `idf.py fullclean`, sau đó `idf.py reconfigure` và `idf.py build`. Nếu công cụ từ chối fullclean vì `build/` không phải thư mục build hợp lệ, di chuyển/đổi tên riêng thư mục `build/` cũ rồi chạy lại; không xóa `main/`, `sdkconfig` hay `dependencies.lock`.

Build thành công cần hiện **`Project build complete`**. Firmware ứng dụng nằm ở `build/<project_name>.bin`; nếu `project()` vẫn là `pbl5_night_light`, file là `build/pbl5_night_light.bin`.

Nếu lỗi thiếu `esp_diagnostics.h`, hãy kiểm tra manifest, dependency component và `REQUIRES`/`PRIV_REQUIRES`; không bỏ module chẩn đoán chỉ để vượt qua lỗi. Các file `.c` của touch/PM/diagnostics phải có trong `SRCS` của `main/CMakeLists.txt`.

### 7.3. Nạp firmware qua USB

1. Nối ESP32 với máy tính bằng cáp USB **truyền dữ liệu**.
2. Xem số COM trong **Device Manager → Ports (COM & LPT)**.
3. Đóng các serial monitor khác đang dùng cùng COM.
4. Ngắt nhánh adapter +5V vào ESP khi USB đang cấp nguồn, theo mục 4.

Ví dụ board là **COM5**:

```bat
idf.py -p COM5 -b 460800 flash monitor
```

Thay COM5 bằng cổng thật. Nếu kết nối nạp không ổn định:

```bat
idf.py -p COM5 -b 115200 flash monitor
```

Nếu không vào download mode, thử giữ BOOT, nhấn/thả RESET rồi thả BOOT và nạp lại.

- Thoát monitor: **Ctrl + ]**.
- Chỉ mở log, không nạp lại: `idf.py -p COM5 monitor`.
- `idf.py monitor` chỉ xem log, không cập nhật firmware đã sửa.
- Không dùng `erase-flash` trong quy trình chạy thông thường: thao tác này xóa dữ liệu flash, gồm NVS/Wi-Fi và có thể dữ liệu nhận diện thiết bị.

Lần nạp đầu dùng `idf.py flash` để nạp cả bootloader, partition table và application đúng cấu hình. Không tự lấy một file app `.bin` rồi đoán địa chỉ nạp. Tệp trong `artifacts/` chỉ dùng trực tiếp nếu đi kèm hướng dẫn loại firmware, phiên bản và sơ đồ nạp tương ứng.

## 8. Build app Android và kết nối đèn

### 8.1. Mở đúng project Android

1. Cài Android Studio và Android SDK theo yêu cầu của project.
2. Chọn **File → Open** và mở **`D:\PBL5\LionePOS\app_android`**.
3. Mở đúng thư mục chứa `settings.gradle` hoặc `settings.gradle.kts`, Gradle wrapper và module `app/`. Nếu bản đóng gói có thêm một lớp thư mục, chọn thư mục con chứa các file đó.
4. Chờ **Gradle Sync** hoàn tất. Không mở `app_android/app/src/main/` như một project độc lập.
5. Cài SDK mà `compileSdk` trong Gradle yêu cầu. Giữ phiên bản Gradle wrapper/Android Gradle Plugin của repo, tránh tự động nâng cấp cả project trong lần chạy đầu.
6. Chọn **Gradle JDK** tương thích với plugin và wrapper trong **Settings → Build, Execution, Deployment → Build Tools → Gradle**. Nếu bản app vẫn dùng AGP 7.2.2 và Gradle 7.3.3 như cấu hình phát triển trước, dùng JDK 11 là điểm xuất phát phù hợp; nếu phiên bản đã đổi, theo yêu cầu của bản đó.

`local.properties` chứa đường dẫn Android SDK trên **máy của bạn**; để Android Studio tạo hoặc sửa cho đúng, không giữ nguyên đường dẫn SDK của máy người viết. Nếu Google Services/Firebase được bật mà build báo thiếu `google-services.json` hoặc package không khớp, cần cấu hình phù hợp `applicationId`; xem cấu hình app/release được cung cấp, không chép một file Firebase ngẫu nhiên.

### 8.2. Build và cài lên điện thoại

1. Trên điện thoại Android, bật **Developer options → USB debugging**.
2. Cắm cáp dữ liệu, đồng ý hộp thoại cấp quyền gỡ lỗi RSA trên điện thoại.
3. Trong Android Studio, chọn module **app**, chọn thiết bị đang **Online**, bấm **Run ▶**.
4. Chờ build và cài thành công, rồi mở **LionePOS**.

Một số điện thoại Xiaomi có thêm quyền **Install via USB**. Nếu báo `INSTALL_FAILED_USER_RESTRICTED`, cấp quyền cài đặt theo yêu cầu hệ điều hành, hoặc build APK debug và chuyển sang điện thoại để cài thủ công bằng quyền cài ứng dụng từ nguồn đó.

Có thể build bằng Gradle tại **`app_android/`**, sau khi Android SDK và JDK đã cấu hình:

```bat
cd /d "D:\PBL5\LionePOS\app_android"
gradlew.bat assembleDebug
```

Với project không có product flavor hoặc đường dẫn output tùy chỉnh, APK debug thường nằm tại:

```text
app_android/app/build/outputs/apk/debug/app-debug.apk
```

Nếu cấu hình có flavor, tìm APK tương ứng dưới `app/build/outputs/apk/`. Nếu `artifacts/` có APK phát hành đi kèm hướng dẫn, có thể dùng APK đó thay cho tự build; không mặc định repo luôn chứa APK có thể cài ngay.

**Build APK không tự cài app lên điện thoại.** Bấm Run hoặc cài đúng APK mới. Khi app vẫn hiển thị bản cũ, kiểm tra thiết bị đích, `applicationId`, build variant và APK đang mở. Nếu báo chữ ký không tương thích, cần bản ký cùng khóa hoặc gỡ app cũ sau khi cân nhắc mất dữ liệu đăng nhập/cấu hình cục bộ.

### 8.3. Provisioning Wi-Fi và liên kết tài khoản

1. Giữ ESP32 chạy firmware và mở monitor để đọc tên thiết bị provisioning, QR hoặc PoP.
2. Mở LionePOS, đăng nhập tài khoản RainMaker đúng dịch vụ cloud của firmware.
3. Chọn dấu **+ / Add device**, bật Bluetooth và cấp quyền app yêu cầu.
4. Quét QR hoặc tìm thiết bị theo cơ chế provisioning của firmware; dùng PoP của **đúng thiết bị**. Bản mô tả này dùng `POP_TYPE_RANDOM`, không đoán PoP cố định.
5. Chọn Wi-Fi **2,4 GHz**, nhập mật khẩu. ESP32-C3 không kết nối Wi-Fi 5 GHz.
6. Chờ thiết bị nhận IP/kết nối RainMaker và xuất hiện **Online** trong app. Tên thiết bị của bản firmware được mô tả là **Night Light**.
7. Thử Power, màu, độ sáng, Auto và Timeout; sau đó kiểm tra cảm biến theo mục 9.

Nếu Wi-Fi đã được lưu, ESP32 sẽ dùng cấu hình đó ở lần bật nguồn sau; không cần thêm thiết bị mỗi lần khởi động. Khi cần đổi Wi-Fi, dùng cơ chế reset/provisioning thực sự được cài trong `components/app_wifi/`. Không mặc định giữ TTP223 5 giây sẽ reset mạng: bản này dùng giữ để chỉnh độ sáng.

### 8.4. Google Home / Gemini

Sau khi app điều khiển đèn ổn định:

1. Mở Google Home, thêm thiết bị qua **Works with Google**, tìm **ESP RainMaker**.
2. Liên kết đúng tài khoản RainMaker đang sở hữu đèn; thêm đèn vào Nhà/phòng.
3. Thử bật/tắt trực tiếp trong Google Home.
4. Trong Gemini trên điện thoại, dùng cùng tài khoản Google với Google Home và kết nối Google Home trong phần ứng dụng đã kết nối.
5. Thử lệnh `@Google Home bật Night Light`, đổi màu hoặc độ sáng trong phạm vi firmware cho phép.

Tên app trên điện thoại đã đổi thành LionePOS, nhưng dịch vụ cloud để liên kết vẫn là ESP RainMaker. Việc chỉ đổi logo/tên app không tự tạo một dịch vụ Google Home mới.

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

## 12. Phạm vi kiểm thử và giới hạn

- Bản hướng dẫn này được cập nhật theo cấu trúc repository có firmware ở gốc và app trong `app_android/`.
- Chưa chốt revision RainMaker trong tài liệu nguồn; lockfile cần được giữ cùng source và phiên bản ESP-IDF để hỗ trợ tái lập.
- Chuyển nguồn USB/adapter hiện cần xử lý thủ công; chưa có mạch tự chọn nguồn/chống cấp ngược được xác nhận.
- Đồng bộ trạng thái giữa thiết bị, app và dịch vụ bên thứ ba chưa được xác nhận ổn định trong mọi tình huống.
- PM/light-sleep chưa được kiểm thử đầy đủ ở tất cả chế độ; chưa kết luận mức tiết kiệm năng lượng nếu chưa đo dòng thực tế.
- README hướng dẫn thao tác; không thay thế kết quả build/flash/đo kiểm trên thiết bị của đúng revision đã tải.

## 13. Tài liệu tham khảo

- [ESP32-C3 DevKitM-1 — hướng dẫn board và các cách cấp nguồn](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c3/esp32-c3-devkitm-1/user_guide.html)
- [ESP-IDF — bắt đầu với ESP32-C3](https://docs.espressif.com/projects/esp-idf/en/v6.0.2/esp32c3/get-started/)
- [Android Studio — build và chạy app](https://developer.android.com/studio/run)
- [Android — chọn JDK cho Gradle](https://developer.android.com/build/jdks)
- [ESP-IDF Component Manager — dependency manifest](https://docs.espressif.com/projects/idf-component-manager/en/latest/reference/manifest_file.html)
- [ESP RainMaker — mã nguồn firmware](https://github.com/espressif/esp-rainmaker)
- [ESP RainMaker — ESP Insights](https://docs.rainmaker.espressif.com/docs/product_overview_section/integrated_solutions/esp-insights/)
- [ESP RainMaker — OTA dashboard](https://docs.rainmaker.espressif.com/docs/dev/dashboard-cli/dashboard-user-guide-ota/)
- [Adafruit NeoPixel — nguồn, điện trở DATA và chuyển mức](https://learn.adafruit.com/adafruit-neopixel-uberguide/best-practices/)

---

**Thông tin nên ghi trong mỗi release:** commit repository, phiên bản ESP-IDF, commit RainMaker, lockfile, loại board/flash và phiên bản APK. Trong CMD, có thể thu thập thông tin tại thư mục gốc bằng:

```bat
git rev-parse HEAD
idf.py --version
git -C "%RMAKER_PATH%" rev-parse HEAD
```

Nếu tải bằng ZIP, thư mục có thể không có lịch sử Git; xem commit/tag ngay trên trang GitHub tương ứng.
