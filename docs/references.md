# Nguồn tham chiếu

1. `PBL5/ref/device_firmware`: cấu trúc ESP-IDF ESP32-C3, tích hợp RainMaker,
   bảng phân vùng OTA và component app_wifi. Các header CC0/public-domain của
   app_wifi được giữ nguyên. Bản final bổ sung PoP ngẫu nhiên lưu NVS khi thiếu dữ liệu factory.
2. `PBL5/ref/smart-lamp-main`: tham khảo thiết kế controller trung tâm, motion + darkness,
   manual override, scenes và fade. Phần điều khiển đèn và cảm biến trong final được viết lại
   cho ESP32-C3/WS2812; không sao chép driver DAC hoặc ESP-NOW của ESP32-WROOM.
3. `PBL5/esp-rainmaker`: dependency ngoài dự án; giữ LICENSE và nguồn upstream tại checkout đó.
   Component Manager quản lý các dependency Espressif và giấy phép tương ứng.
4. Phần cứng LED được người dùng cập nhật sang 24 WS2812 RGB. Module 7 LED ở trao đổi
   ban đầu không còn là cấu hình của bản final.

Final chưa có giấy phép phân phối tổng thể; cần rà soát license của mọi dependency
nếu phát hành lại ngoài phạm vi đồ án.
