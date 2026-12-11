# ESP32 HomeKit 5 LED – Điều khiển 5 đèn bằng Apple Home (Siri) và trang Web

Bài thực hành **IoT với ESP32**. Một ESP32 cung cấp **hai cách điều khiển song song** cho 5 LED:
1. **Apple HomeKit** qua thư viện **HomeSpan**: 5 LED xuất hiện thành 5 bóng đèn trong app **Home** trên iPhone/iPad/Mac. Có thể bật/tắt bằng **Siri**, tự động hoá (automation) và cảnh (scene).
2. **Trang Web** (`WebServer`, cổng 80): mở bằng trình duyệt bất kỳ, có nút BẬT/TẮT cho từng LED và hiển thị trạng thái hiện tại.

---

## 1. Kiến trúc

```
                     ┌──────────────────────────── ESP32 ─────────────────────────────┐
 iPhone (app Home,   │  HomeSpan (HAP, cổng 5556)                                       │
 Siri) ─── HAP/mDNS ─┼─► Accessory "ESP32 5LED" (Category Lighting)                     │
                     │     └─ 5 × Service::LightBulb (LEDLight) ─► update() ─► digitalWrite
 Trình duyệt ── HTTP ┼─► WebServer :80   /  /on1…/on5  /off1…/off5 ─────────► digitalWrite
                     │                                                                    │
                     │  GPIO 2, 4, 16, 17, 5  ──►  LED 1…5 (qua điện trở 220–330 Ω)       │
                     └──────────────────────────────────────────────────────────────────┘
```

### Cách hoạt động
- **Kết nối Wi-Fi** bằng SSID và mật khẩu trong code, sau đó in IP ra Serial (115200 baud).
- **HomeKit**:
  - Lớp `LEDLight` kế thừa `Service::LightBulb` và có đặc tính `Characteristic::On`.
  - Khi người dùng bật/tắt trong app Home, HomeSpan gọi `update()`. Hàm này đọc `getNewVal()` rồi `digitalWrite` ra chân tương ứng.
  - Cấu hình:
    - mã ghép nối (pairing code) 8 chữ số;
    - Setup ID `E32L` dùng để tạo mã QR;
    - cổng HAP **5556**, đổi để không trùng cổng 80 của WebServer;
    - bật OTA;
    - đèn trạng thái ở GPIO2.
  - Gọi `homeSpan.poll()` trong `loop()` để xử lý sự kiện HomeKit.
- **Web**:
  - `handleRoot()` tạo trang HTML responsive, đọc trạng thái từng chân bằng `digitalRead`, tô màu ON (xanh) / OFF (đỏ).
  - `/onN` và `/offN` bật/tắt LED thứ N rồi **chuyển hướng 303** về `/`, nên khi tải lại trang không gửi lệnh lặp lại.

## 2. Cài đặt và chạy
1. Arduino IDE + ESP32 core, cài thư viện **HomeSpan** (Library Manager).
2. Mở `ESP32_HomeKit_5LED/ESP32_HomeKit_5LED.ino`, điền `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`, **đổi mã ghép nối** `setPairingCode("…")` thành 8 chữ số của riêng bạn, rồi nạp code.
3. Mở Serial Monitor để lấy IP. Truy cập `http://<IP>/` để điều khiển bằng web.
4. Trên iPhone (cùng mạng Wi-Fi): app **Home** → **Thêm phụ kiện** → **Tuỳ chọn khác** → chọn *ESP32 5LED* → nhập mã ghép nối.

> Wi-Fi và mã ghép nối trong repo đã được thay bằng giá trị mẫu. Mã `466-37-726` là mã mặc định của HomeSpan, **nên đổi sang mã riêng**.

## 3. Ưu điểm
- **Tích hợp hệ sinh thái Apple** không cần cầu nối (bridge) như Homebridge hay cloud: điều khiển bằng Siri, widget, automation và cả từ xa nếu có Home Hub (Apple TV/HomePod).
- Có thêm **giao diện web** cho thiết bị không dùng Apple (Android, PC).
- Code gọn, hướng đối tượng: thêm LED chỉ cần thêm chân vào mảng `gpioPins`.
- Web dùng **redirect 303** (mẫu PRG – Post/Redirect/Get) nên tránh gửi lệnh lặp khi tải lại trang. Đổi cổng HAP để hai server cùng chạy được.

## 4. Nhược điểm / lỗi còn tồn tại
1. **Xung đột GPIO2**: `homeSpan.setStatusPin(2)` dùng GPIO2 làm đèn trạng thái nhấp nháy của HomeSpan, trong khi **LED 1 cũng nằm ở GPIO2**. Đèn trạng thái và LED 1 ghi đè lẫn nhau, nên LED 1 có thể tự nhấp nháy hoặc sai trạng thái.
2. **Hai kênh điều khiển không đồng bộ**: khi bật/tắt LED trên web, code chỉ `digitalWrite` mà **không cập nhật đặc tính HomeKit** (`power->setVal()`). App Home tiếp tục hiển thị trạng thái cũ cho đến khi người dùng tự bấm lại.
3. **Wi-Fi ghi cứng** và vòng `while` chờ Wi-Fi không có timeout. Nếu sai mật khẩu, ESP32 treo ở `setup()` mãi mãi. HomeSpan vốn có cơ chế nhập Wi-Fi riêng (lệnh `W` trên Serial / AP setup) nhưng chưa được dùng.
4. **Trang web không có xác thực**: ai trong mạng LAN cũng bật/tắt được. Thao tác bằng GET với URL dễ đoán.
5. **OTA bật mà không đặt mật khẩu riêng** (`enableOTA()` dùng mật khẩu mặc định), nên người khác trong mạng có thể nạp firmware lạ.
6. Chỉ bật/tắt, chưa có **chỉnh độ sáng** (PWM + `Characteristic::Brightness`). Không lưu trạng thái khi mất điện.
7. Mỗi lần tải trang lại ghép chuỗi `String` dài, gây phân mảnh heap nếu chạy lâu. Trang không tự cập nhật trạng thái (phải tải lại).
8. GPIO16/17 không dùng được trên module có PSRAM (WROVER). GPIO2 và GPIO5 là chân strapping, cần cẩn thận khi gắn tải lúc khởi động.

## 5. Hướng khắc phục & tối ưu
- Chuyển đèn trạng thái sang chân khác hoặc bỏ `setStatusPin`, hoặc dời LED 1 sang GPIO khác (ví dụ 18, 19, 21, 22, 23).
- Khi điều khiển từ web, gọi `led[i]->power->setVal(state)` để HomeKit nhận thông báo và đồng bộ. Ngược lại, trang web đọc trạng thái từ đặc tính HomeKit.
- Dùng cấu hình Wi-Fi của HomeSpan (`homeSpan.setApSSID`, lệnh `W`) hoặc WiFiManager. Thêm timeout và tự khởi động lại.
- Thêm **Basic Auth** cho web, đổi sang POST, đặt mật khẩu OTA (`enableOTA("mật-khẩu")`).
- Hỗ trợ **dimmer**: `ledcWrite` + `Characteristic::Brightness`. Lưu trạng thái vào NVS (`homeSpan` hỗ trợ lưu sẵn bằng tham số `true` trong `Characteristic::On(0, true)`).
- Trang web dùng **AJAX/WebSocket** để cập nhật trạng thái thời gian thực, gửi HTML bằng `PROGMEM` hoặc từ LittleFS.

---
*Bài thực hành IoT · ESP32, HomeSpan (Apple HomeKit), WebServer.*
