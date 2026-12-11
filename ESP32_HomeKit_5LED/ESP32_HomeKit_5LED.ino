// ===========================
// ✅ ESP32 HomeSpan + WebServer điều khiển 5 LED (Full & Fixed)
// ===========================
#include <HomeSpan.h>
#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "YOUR_WIFI_SSID";       // 🔹 Tên Wi-Fi
const char* password = "YOUR_WIFI_PASSWORD";   // 🔹 Mật khẩu Wi-Fi

WebServer server(80);

// 🔹 Định nghĩa 5 chân LED
const int gpioPins[5] = {2, 4, 16, 17, 5};

// ===========================
// 🌟 Lớp điều khiển LED cho HomeKit
// ===========================
struct LEDLight : Service::LightBulb {
  SpanCharacteristic *power;
  int pin;

  LEDLight(int p) : Service::LightBulb() {
    pin = p;
    power = new Characteristic::On();
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }

  boolean update() override {
    digitalWrite(pin, power->getNewVal() ? HIGH : LOW);
    return true;
  }
};

// ===========================
// 🌍 Web server điều khiển LED
// ===========================
void handleRoot() {
  String html = "<!doctype html><html><head><meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<style>body{font-family:Arial;text-align:center;padding:10px;} ";
  html += ".btn{width:120px;height:40px;margin:6px;font-size:16px;border-radius:8px;} ";
  html += "h2{color:#0078D7;}</style></head><body>";
  html += "<h2>ESP32 — Web Control (5 LEDs)</h2>";

  for (int i = 0; i < 5; i++) {
    int state = digitalRead(gpioPins[i]);
    html += "<div>LED " + String(i+1) + ": <b style='color:" + String(state ? "green" : "red") + ";'>" + (state ? "ON" : "OFF") + "</b></div>";
    html += "<a href='/on" + String(i+1) + "'><button class='btn' style='background:#4CAF50;color:white;'>BẬT " + String(i+1) + "</button></a>";
    html += "<a href='/off" + String(i+1) + "'><button class='btn' style='background:#f44336;color:white;'>TẮT " + String(i+1) + "</button></a><br>";
  }

  html += "<p><b>🌐 IP:</b> " + WiFi.localIP().toString() + "</p>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handleOn() {
  String path = server.uri(); // e.g. /on3
  if (path.startsWith("/on")) {
    int n = path.substring(3).toInt();
    if (n >= 1 && n <= 5)
      digitalWrite(gpioPins[n-1], HIGH);
  }
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "");
}

void handleOff() {
  String path = server.uri(); // e.g. /off3
  if (path.startsWith("/off")) {
    int n = path.substring(4).toInt();
    if (n >= 1 && n <= 5)
      digitalWrite(gpioPins[n-1], LOW);
  }
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "");
}

// ===========================
// ⚙️ SETUP
// ===========================
void setup() {
  Serial.begin(115200);
  delay(500);

  // --- Kết nối Wi-Fi ---
  WiFi.begin(ssid, password);
  Serial.print("Connecting Wi-Fi ");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Wi-Fi Connected!");
  Serial.print("🌐 ESP32 IP: "); Serial.println(WiFi.localIP());

  // --- Web server ---
  server.on("/", handleRoot);
  for (int i = 1; i <= 5; i++) {
    server.on(String("/on" + String(i)).c_str(), handleOn);
    server.on(String("/off" + String(i)).c_str(), handleOff);
  }
  server.begin();
  Serial.println("🌍 Web server started at http://" + WiFi.localIP().toString());

  // --- HomeKit cấu hình ---
  homeSpan.enableOTA();                 // Cho phép OTA (quan trọng để HomeKit hoạt động ổn)
  homeSpan.setStatusPin(2);             // Dùng LED built-in hiển thị trạng thái
  homeSpan.setPairingCode("46637726");  // Mã HomeKit 8 chữ số (đổi thành mã riêng của bạn, hiển thị 466-37-726)
  homeSpan.setQRID("E32L");             // Setup ID (hiển thị QR hợp lệ)
  homeSpan.setPortNum(5556);            // Cổng HomeKit (tránh xung đột với WebServer)

  homeSpan.begin(Category::Lighting, "ESP32 5LED");

  // --- Phụ kiện HomeKit ---
  new SpanAccessory();
    new Service::AccessoryInformation();
      new Characteristic::Name("ESP32 5LED");
      new Characteristic::Manufacturer("ESPHomeSpan");

  for (int i = 0; i < 5; i++) {
    new LEDLight(gpioPins[i]);
  }

  Serial.println("🏠 HomeSpan started - Ready for pairing!");
  Serial.println("🔑 Pairing Code: 466-37-726");
  Serial.println("📱 Open Apple Home app → Add Accessory → Scan QR hoặc nhập mã thủ công.");
}

// ===========================
// 🔁 LOOP
// ===========================
void loop() {
  homeSpan.poll();       // HomeKit background
  server.handleClient(); // Web server xử lý
}
