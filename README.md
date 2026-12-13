# ESP32 HomeKit 5 LED – Điều khiển 5 đèn bằng Apple Home (Siri) và trang Web

Bài thực hành **IoT với ESP32**. Một ESP32 cung cấp **hai cách điều khiển song song** cho 5 LED:
1. **Apple HomeKit** qua thư viện **HomeSpan**: 5 LED xuất hiện thành 5 bóng đèn trong app **Home** trên iPhone/iPad/Mac. Có thể bật/tắt bằng **Siri**, tự động hoá (automation) và cảnh (scene).
2. **Trang Web** (`WebServer`, cổng 80): mở bằng trình duyệt bất kỳ, có nút BẬT/TẮT cho từng LED và hiển thị trạng thái hiện tại.
3. **(Bài 2) Ứng dụng Streamlit + mã QR** (`streamlit_controller/`): điều khiển 5 LED từ thiết bị **cùng mạng (LAN)** hoặc **khác mạng (Internet qua ngrok)**.

---

## 👥 Sinh viên thực hiện

| STT | Họ và tên | GitHub |
|:-:|---|---|
| 1 | Lại Đỗ Minh Quân | [@MinhQuan1411](https://github.com/MinhQuan1411) |
| 2 | Nguyễn Vũ Thanh | [@JustStarbon112](https://github.com/JustStarbon112) |
| 3 | Hồ Ấn Triệu | [@HoAnTrieu](https://github.com/HoAnTrieu) |
| 4 | Nguyễn Thị Thủy Tiên | [@ohgum998-max](https://github.com/ohgum998-max) |

## 1. Kiến trúc

```mermaid
flowchart LR
    subgraph CLI["📱 Thiết bị điều khiển"]
        IP["📱 iPhone<br/>app Home · Siri"]
        BR["🌐 Trình duyệt"]
    end
    subgraph ESP["🎛️ ESP32"]
        HS["HomeSpan HAP · cổng 5556<br/>Accessory 'ESP32 5LED' (Lighting)"]
        LB["5 × Service::LightBulb<br/>LEDLight.update()"]
        WS["WebServer :80<br/>/ · /on1…/on5 · /off1…/off5"]
        GP["digitalWrite<br/>GPIO 2 · 4 · 16 · 17 · 5"]
    end
    LEDS["💡 LED 1…5<br/>qua điện trở 220–330 Ω"]
    IP -->|"HAP / mDNS"| HS --> LB --> GP
    BR -->|"HTTP"| WS --> GP
    GP --> LEDS

    classDef input fill:#E3F2FD,stroke:#1E88E5,stroke-width:2px,color:#0D47A1
    classDef ctrl fill:#E8F5E9,stroke:#43A047,stroke-width:2px,color:#1B5E20
    classDef comm fill:#FFF8E1,stroke:#F9A825,stroke-width:2px,color:#E65100
    classDef proc fill:#EDE7F6,stroke:#5E35B1,stroke-width:2px,color:#311B92
    classDef store fill:#E0F7FA,stroke:#00ACC1,stroke-width:2px,color:#006064
    classDef out fill:#FFEBEE,stroke:#E53935,stroke-width:2px,color:#B71C1C
    class IP,BR input
    class HS,WS comm
    class LB,GP ctrl
    class LEDS out
    style CLI fill:#F8FAFC,stroke:#94A3B8,stroke-width:1px,stroke-dasharray:5 3,color:#334155
    style ESP fill:#F8FAFC,stroke:#94A3B8,stroke-width:1px,stroke-dasharray:5 3,color:#334155
```

<sub>🟦 Đầu vào / cảm biến · 🟩 Vi điều khiển / bộ điều khiển · 🟨 Truyền thông · 🟪 Xử lý / AI · 🩵 Lưu trữ / Cloud · 🟥 Đầu ra / cơ cấu chấp hành</sub>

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

### Bài 2 – Điều khiển cùng mạng / khác mạng bằng Streamlit (`streamlit_controller/esp32_led_controller.py`)

```mermaid
flowchart TB
    P1["📱 Điện thoại khác mạng<br/>quét QR"] -->|"HTTPS"| NG["🌍 ngrok<br/>subdomain.ngrok-free.app"]
    P2["📱 Điện thoại cùng Wi-Fi<br/>quét QR"] -->|"HTTP :8501"| ST
    NG --> ST["💻 Streamlit trên máy tính<br/>cùng LAN với ESP32 · nút BẬT i / TẮT i"]
    ST -->|"requests.get /on{i} hoặc /off{i}<br/>timeout 2 s"| E["🎛️ ESP32 WebServer :80<br/>digitalWrite"]
    E -->|"303 về '/'"| R["✅ / ❌ Streamlit báo kết quả"]

    classDef input fill:#E3F2FD,stroke:#1E88E5,stroke-width:2px,color:#0D47A1
    classDef ctrl fill:#E8F5E9,stroke:#43A047,stroke-width:2px,color:#1B5E20
    classDef comm fill:#FFF8E1,stroke:#F9A825,stroke-width:2px,color:#E65100
    classDef proc fill:#EDE7F6,stroke:#5E35B1,stroke-width:2px,color:#311B92
    classDef store fill:#E0F7FA,stroke:#00ACC1,stroke-width:2px,color:#006064
    classDef out fill:#FFEBEE,stroke:#E53935,stroke-width:2px,color:#B71C1C
    class P1,P2 input
    class NG comm
    class ST proc
    class E ctrl
    class R out
```
- Trang tạo **2 mã QR** bằng thư viện `qrcode`: một cho địa chỉ LAN, một cho đường hầm **ngrok** (`ngrok http 8501`).
- Máy tính chạy Streamlit đóng vai trò **cầu nối (relay)**. ESP32 không cần mở cổng ra Internet, chỉ cần cùng mạng LAN với máy tính.
- Mỗi LED có cặp nút BẬT/TẮT. Kết quả gửi lệnh (thành công / mã lỗi HTTP / không kết nối được) hiển thị ngay trên trang.

```bash
pip install -r streamlit_controller/requirements.txt
# sửa ESP32_IP, LOCAL_URL, NGROK_URL ở đầu file
streamlit run streamlit_controller/esp32_led_controller.py --server.address 0.0.0.0
ngrok http 8501            # lấy URL công khai, dán vào NGROK_URL
```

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
5. **OTA bật mà không đặt mật khẩu riêng** (`enableOTA()` dùng mật khẩu mặc định), nên người khác trong mạng có thể nạp firmware lạ. Ngoài ra, bảng phân vùng *Huge APP (3MB **No OTA**)* dùng trong báo cáo **không có phân vùng OTA**, nên `enableOTA()` thực tế không dùng được. Muốn OTA cần chọn *Minimal SPIFFS (1.9MB APP with OTA)*.
6. Chỉ bật/tắt, chưa có **chỉnh độ sáng** (PWM + `Characteristic::Brightness`). Không lưu trạng thái khi mất điện.
7. Mỗi lần tải trang lại ghép chuỗi `String` dài, gây phân mảnh heap nếu chạy lâu. Trang không tự cập nhật trạng thái (phải tải lại).
8. **(Bài 2)** Trang Streamlit **không hiển thị trạng thái LED** (chỉ báo đã gửi lệnh). Địa chỉ IP và URL ngrok **ghi cứng**; URL ngrok miễn phí đổi sau mỗi lần chạy nên phải sửa code và tạo lại QR. Quan trọng hơn: **ai có link ngrok đều điều khiển được LED** vì không có đăng nhập.
9. GPIO16/17 không dùng được trên module có PSRAM (WROVER). GPIO2 và GPIO5 là chân strapping, cần cẩn thận khi gắn tải lúc khởi động.

## 5. Hướng khắc phục & tối ưu
- Chuyển đèn trạng thái sang chân khác hoặc bỏ `setStatusPin`, hoặc dời LED 1 sang GPIO khác (ví dụ 18, 19, 21, 22, 23).
- Khi điều khiển từ web, gọi `led[i]->power->setVal(state)` để HomeKit nhận thông báo và đồng bộ. Ngược lại, trang web đọc trạng thái từ đặc tính HomeKit.
- Dùng cấu hình Wi-Fi của HomeSpan (`homeSpan.setApSSID`, lệnh `W`) hoặc WiFiManager. Thêm timeout và tự khởi động lại.
- Thêm **Basic Auth** cho web, đổi sang POST, đặt mật khẩu OTA (`enableOTA("mật-khẩu")`).
- Hỗ trợ **dimmer**: `ledcWrite` + `Characteristic::Brightness`. Lưu trạng thái vào NVS (`homeSpan` hỗ trợ lưu sẵn bằng tham số `true` trong `Characteristic::On(0, true)`).
- **(Bài 2)** Thêm endpoint `/status` (JSON) trên ESP32 để Streamlit hiển thị trạng thái thật. Đọc IP/URL từ `st.secrets` hoặc ô nhập. Bật xác thực (`ngrok http 8501 --basic-auth user:pass` hoặc đăng nhập Streamlit). Về lâu dài nên dùng **MQTT broker** (HiveMQ, Mosquitto + TLS) thay cho đường hầm HTTP.
- Trang web dùng **AJAX/WebSocket** để cập nhật trạng thái thời gian thực, gửi HTML bằng `PROGMEM` hoặc từ LittleFS.

## 🔐 Lỗ hổng còn tồn tại & hướng khắc phục (dành cho người tải về sử dụng)

> Đánh giá tĩnh mã nguồn ngày 13/12/2026. Dự án phục vụ **học tập**, chưa được kiểm thử bảo mật để dùng trong môi trường thật. Nếu tải về sử dụng, hãy đọc bảng dưới và khắc phục các mục 🔴 trước khi triển khai.

| # | Lỗ hổng | Vị trí | Mức | Rủi ro | Cách khắc phục |
|:-:|---|---|:-:|---|---|
| 1 | Trang web điều khiển không có đăng nhập | `ESP32_HomeKit_5LED.ino` (`/on1…/on5`, `/off1…/off5` trên cổng 80) | 🔴 Cao | Ai cùng mạng Wi-Fi gọi được URL là bật/tắt đèn; trình duyệt có thể bị lợi dụng để gửi request tới IP của ESP32 | Thêm HTTP Basic Auth (`server.authenticate()`) hoặc token, đổi sang POST; chỉ dùng trong mạng tin cậy |
| 2 | Mã ghép đôi HomeKit `466-37-726` công khai trong repo | `ESP32_HomeKit_5LED.ino` (`setPairingCode`) | 🔴 Cao | Khi ESP32 chưa ghép đôi, người trong mạng LAN biết mã có thể thêm thiết bị vào nhà Apple Home của họ | Đặt mã 8 số riêng trước khi nạp (không dùng mã trong repo), ghép đôi ngay sau khi nạp |
| 3 | OTA bật với mật khẩu mặc định của HomeSpan | `homeSpan.enableOTA()` | 🔴 Cao | Người trong mạng LAN có thể nạp firmware khác lên ESP32 qua OTA nếu mật khẩu chưa đổi | Dùng `homeSpan.enableOTA("mat-khau-rieng")` hoặc tắt OTA; lưu ý README: partition *Huge APP* không hỗ trợ OTA |
| 4 | Streamlit gọi ESP32 qua HTTP thường, IP viết cứng; có thể mở ra Internet bằng ngrok | `streamlit_controller/esp32_led_controller.py` | 🟠 Trung bình | Mở link ngrok công khai = ai có link cũng điều khiển được đèn | Bật xác thực của ngrok (`--basic-auth`) hoặc Streamlit sau proxy có đăng nhập; không chia sẻ link công khai |
| 5 | Streamlit lắng nghe trên mọi địa chỉ mạng | `streamlit run …` (mặc định) | 🟠 Trung bình | Ai cùng mạng LAN mở được địa chỉ *Network URL* là dùng được giao diện, không cần đăng nhập | Chạy `streamlit run app.py --server.address 127.0.0.1`; nếu cần chia sẻ, đặt sau reverse proxy có đăng nhập |

### ✅ Checklist trước khi chạy

- [ ] Điền Wi-Fi qua chỗ giữ chỗ `YOUR_WIFI_SSID` / `YOUR_WIFI_PASSWORD`, **không commit lại** lên GitHub.
- [ ] Đổi mã ghép đôi HomeKit và mật khẩu OTA trước khi nạp.
- [ ] Không công khai link ngrok khi chưa bật xác thực.

---
> Báo cáo thực hành (Word) gồm 2 bài: Bài 1 (HomeKit: cài HomeSpan, chọn Partition Scheme *Huge APP 3MB No OTA*, ghép nối trên app Home) và Bài 2 (điều khiển cùng mạng / khác mạng). Báo cáo không đưa lên repo vì chứa thông tin của các thành viên nhóm.

*Bài thực hành IoT · ESP32, HomeSpan (Apple HomeKit), WebServer, Streamlit, ngrok.*
