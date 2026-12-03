# ESP32-CAM Lab 04: Camera Capture Web Service + WiFiManager (`lab04-webservice-capture`)

โปรเจกต์สร้าง **Web Service + Web UI** ร่วมกับ **WiFiManager (Captive Portal)** บนบอร์ด **AI-Thinker ESP32-CAM** เพื่อตั้งค่า Wi-Fi จากมือถือโดยไม่ต้องแก้โค้ด สั่งถ่ายภาพนิ่งในโหมดต่างๆ และแสดงผลภาพถ่ายจากกล้อง OV2640 ผ่านเบราว์เซอร์หรือ REST API

---

## หน้าที่ของโปรแกรม (`src/main.cpp`)
1. **WiFiManager (`tzapu/WiFiManager`):**
   - เมื่อเปิดเครื่องครั้งแรก (หรือต่อ Wi-Fi เดิมไม่ได้) บอร์ดจะเปิด **Status LED ค้างไว้** และปล่อย Wi-Fi ชื่อ **`ESP32CAM-Setup`** (รหัสผ่าน **`12345678`**)
   - เชื่อมต่อ Wi-Fi ดังกล่าวจากมือถือ/คอม แล้วเข้า **`http://192.168.4.1`** เพื่อเลือกชื่อ Wi-Fi (`2.4GHz`) และใส่รหัสผ่าน
   - เมื่อเชื่อมต่อสำเร็จ บอร์ดจะบันทึกค่า Wi-Fi ลงหน่วยความจำถาวร และแสดง IP Address บน Serial Monitor
   - *(หากไม่ตั้งค่าภายใน 3 นาที จะสลับเป็น AP สำรอง `ESP32CAM-Lab04` อัตโนมัติ)*
2. **Web UI ควบคุมครบทุกโหมด (`GET /`):**
   - สั่ง **ถ่ายภาพ (No Flash)** หรือ **ถ่ายภาพ + Flash (PWM)** และแสดงภาพ JPEG ล่าสุดทันทีบนหน้าเว็บ พร้อมปุ่ม **ดาวน์โหลด JPG**
   - เลือกความละเอียด (`QVGA`, `VGA`, `SVGA`, `XGA`), สไลเดอร์ปรับความสว่าง **Flash PWM (`0–100%`)**, ปุ่มเปิด-ปิด **Status LED (`GPIO 33`)** และปุ่ม **รีเซ็ต Wi-Fi**

---

## Web Service Endpoints (REST API)
| Endpoint | Method | คำอธิบาย |
| :--- | :---: | :--- |
| `/` | `GET` | หน้าเว็บควบคุมและแสดงผลภาพถ่าย (HTML/CSS/JS) |
| `/capture` | `GET` | ถ่ายภาพนิ่งและส่งไฟล์ `image/jpeg` กลับโดยตรง รองรับ `?flash=1&pwm=30&res=vga` |
| `/api/status` | `GET` | คืนค่าสถานะบอร์ด กล้อง Wi-Fi และ PSRAM ในรูปแบบ JSON |
| `/api/config` | `GET` | ปรับตั้งค่าผ่าน Query String: `?res=svga`, `?quality=12`, `?flash_pwm=30`, `?status_led=1` |
| `/api/wifi-reset` | `GET` | ล้างค่า Wi-Fi ที่บันทึกไว้ แล้วรีบูตเข้าสู่โหมด WiFiManager ใหม่ |

## คำสั่งผ่าน Serial Monitor (`115200 baud`)
- พิมพ์ `i` $\rightarrow$ แสดง IP Address และสถานะปัจจุบัน
- พิมพ์ `r` $\rightarrow$ ล้างค่า Wi-Fi และรีบูตเข้าโหมด **WiFiManager (`ESP32CAM-Setup`)** ทันที
