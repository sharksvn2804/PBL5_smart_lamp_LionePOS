# Kiến trúc và hành vi

`app_main` khởi tạo NVS, mạng, node RainMaker, phần cứng và controller;
sau đó bật timezone, lịch, OTA và provisioning. Task lamp bắt đầu trước khi chờ kết nối.

Callback RainMaker kiểm tra kiểu/range, chuyển lệnh vào queue tối đa 16 phần tử.
Task lamp là nơi duy nhất thay đổi trạng thái, ghi LED và lưu cấu hình.
Queue đầy trả lỗi thay vì báo thành công khi lệnh chưa được nhận.

Chu kỳ 30 ms: xử lý lệnh, debounce cảm ứng, cập nhật hẹn giờ, chuyển độ sáng và LED.
Chu kỳ cảm biến 250 ms: đọc PIR và BH1750 qua I²C; lỗi đọc không kích hoạt đèn.
BH1750 dùng continuous H-resolution, MTreg 69, chờ 180 ms sau khởi tạo;
hai byte dữ liệu ghép lại rồi chia 1.2 để ra lux. Lỗi được thử lại sau 5 giây.
PIR có 60 giây ổn định đầu tiên. Khi đèn đã được Auto bật, chỉ thời gian không chuyển động
tắt nó; ánh sáng do chính LED phát ra không gây vòng lặp bật/tắt.

Thứ tự ưu tiên: thao tác nguồn bằng tay/cloud hủy sleep và ngưng Auto 60 phút;
sleep đang chạy ngăn Auto; Auto chỉ tắt đèn do chính Auto đã bật.
Sleep bắt đầu sẽ bật đèn, giảm sáng trên toàn khoảng thời gian đã chọn rồi tắt.
Thời gian dùng esp_timer đơn điệu, không phụ thuộc việc đồng bộ Internet.

Power và Sleep không được phục hồi khi reboot. Các cấu hình khác ghi NVS theo nhóm
sau 3 giây, tránh ghi flash liên tục khi kéo slider. Scene và HSV cùng được lưu;
HSV chỉ áp dụng ở Scene 0. Mỗi scene sử dụng độ sáng người dùng đã đặt.

OTA dùng RainMaker default và hai slot 1728 KiB. Firmware phải vừa slot;
idf.py build kiểm tra kích thước. Không khẳng định OTA/provisioning đã chạy trên thiết bị
nếu chưa thực hiện với board và tài khoản thực tế.

Ngưỡng tối là lux (0–1000, mặc định 10); chỉ bật khi 0 <= lux < ngưỡng.
NVS dùng settings_lux; nâng cấp giữ các thiết lập cũ khác, bỏ ngưỡng ADC cũ.
HC-SR501 đặt H và thời gian giữ tối thiểu; Timeout tính từ lần cuối đọc HIGH.

Giới hạn: không Flutter riêng, ESP-NOW, đo lux hiệu chuẩn bằng thiết bị chuẩn, CCT chuẩn hoặc
circadian tự động. Wi-Fi reset bằng giữ cảm ứng 5 giây không xóa thiết lập đèn.
