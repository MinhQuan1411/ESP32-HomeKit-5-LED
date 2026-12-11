import streamlit as st
import qrcode
import requests
from io import BytesIO
from PIL import Image

# ==============================
# ⚙️ CẤU HÌNH
# ==============================
# 👉 Nếu ESP32 cùng mạng: nhập IP LAN, ví dụ: "10.10.16.200"
# 👉 Nếu ESP32 dùng ngrok riêng: nhập URL ngrok của ESP32
ESP32_IP = "192.168.137.35"  # 🔹 Thay bằng IP thực tế của ESP32
LED_COUNT = 5

# 👉 Đường dẫn Streamlit (giao diện)
LOCAL_URL = "http://10.10.16.210:8501"  # IP máy tính chạy Streamlit
NGROK_URL = "https://YOUR-SUBDOMAIN.ngrok-free.app"  # Link ngrok để truy cập ngoài mạng

# ==============================
# 🧠 TẠO MÃ QR
# ==============================
def generate_qr(url: str) -> Image.Image:
    qr = qrcode.QRCode(version=1, box_size=8, border=2)
    qr.add_data(url)
    qr.make(fit=True)
    return qr.make_image(fill_color="black", back_color="white")

# ==============================
# ⚡ GỬI LỆNH ĐIỀU KHIỂN TỚI ESP32
# ==============================
def send_command(command: str):
    url = f"http://{ESP32_IP}/{command}"
    try:
        response = requests.get(url, timeout=2)
        if response.status_code == 200:
            st.success(f"✅ Gửi lệnh '{command}' thành công!")
        else:
            st.error(f"⚠️ Lỗi {response.status_code} khi gửi lệnh '{command}'")
    except Exception as e:
        st.error(f"❌ Không thể kết nối tới ESP32 ({e})")

# ==============================
# 🖥️ GIAO DIỆN STREAMLIT
# ==============================
st.set_page_config(page_title="ESP32 LED Controller", page_icon="💡", layout="centered")

st.title("💡 Điều khiển 5 LED — ESP32")
st.write(f"🌐 **Địa chỉ ESP32:** `{ESP32_IP}`")

# --- Hiển thị QR Code ---
st.markdown("---")
st.subheader("📱 Mã QR truy cập giao diện điều khiển")

col1, col2 = st.columns(2)

# QR LAN
with col1:
    st.write("**Cùng mạng Wi-Fi (LAN)**")
    qr_local = generate_qr(LOCAL_URL)
    buf1 = BytesIO()
    qr_local.save(buf1, format="PNG")
    st.image(buf1.getvalue(), caption=LOCAL_URL, width='stretch')

# QR Internet
with col2:
    st.write("**Khác mạng (Internet - Ngrok)**")
    qr_global = generate_qr(NGROK_URL)
    buf2 = BytesIO()
    qr_global.save(buf2, format="PNG")
    st.image(buf2.getvalue(), caption=NGROK_URL, width='stretch')

st.markdown("---")

# --- Điều khiển LED ---
st.subheader("🕹️ Bảng điều khiển LED")
cols = st.columns(LED_COUNT)

for i in range(LED_COUNT):
    with cols[i]:
        st.write(f"**LED {i + 1}**")
        if st.button(f"💡 BẬT {i + 1}"):
            send_command(f"on{i + 1}")
        if st.button(f"❌ TẮT {i + 1}"):
            send_command(f"off{i + 1}")

st.markdown("---")
st.caption("🚀 Truy cập qua LAN hoặc Internet để điều khiển LED ESP32 dễ dàng!")
