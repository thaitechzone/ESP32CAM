# ESP32-CAM Lab 02: PWM Flash LED Control (`lab02-pwm-flash`)

โปรเจกต์ฝึกปฏิบัติการควบคุมความสว่างของไฟ **Flash LED (`GPIO 4`)** บนบอร์ด **AI-Thinker ESP32-CAM** ด้วยสัญญาณ **PWM (LEDC)** แบบ Non-blocking

---

## หน้าที่ของโปรแกรม (`src/main.cpp`)
1. **PWM LEDC (`GPIO 4`)** — สร้างสัญญาณ PWM ความถี่ `5,000 Hz` ความละเอียด `8-bit` (ค่า Duty `0 – 255` หรือ `0% – 100%`) ด้วยคำสั่งของ Arduino-ESP32 Core 3.x (`ledcAttach` และ `ledcWrite`)
2. **โหมด Auto Fade (ค่าเริ่มต้น)** — หรี่ไฟ Flash ขึ้น-ลงอัตโนมัติอย่างนุ่มนวลระหว่าง `0% ↔ 50%` โดยใช้ `millis()` (ไม่บล็อกการทำงาน)
3. **โหมด Manual ผ่าน Serial Monitor (`115200 baud`)** — พิมพ์ตัวเลข `0` ถึง `100` เพื่อปรับความสว่างไฟ Flash ได้ทันที

---

## คำสั่งผ่าน Serial Monitor
| คำสั่ง | การทำงาน |
| :--- | :--- |
| `a` | สลับกลับเข้าสู่โหมด **Auto Fade** (`0% ↔ 50%`) |
| `0` – `100` | ปรับความสว่างแบบ **Manual** เป็นเปอร์เซ็นต์ (เช่น `0`, `10`, `25`, `50`, `100`) |
| `h` | แสดงเมนูคำสั่งบน Serial Monitor |

---

## ข้อดีของการใช้ PWM กับ Flash LED ของ ESP32-CAM
- **ลดกระแสไฟกระชาก:** ช่วยลดโอกาสเกิด `Brownout detector was triggered` เมื่อใช้ไฟเลี้ยงจาก USB
- **ลดความร้อนและแสงแสบตา:** สามารถหรี่ไฟไว้ที่ `10% – 30%` สำหรับส่องสว่างในห้องแทนการเปิด `100%` ค้างไว้

---

## การตั้งค่าสำคัญใน `platformio.ini`
- `monitor_rts = 0` และ `monitor_dtr = 0` — ป้องกันวงจร Auto-Reset ของบอร์ด ESP32-CAM-MB (CH340) ค้างบอร์ดไว้ในโหมด Reset/Bootloader ตอนเปิด Serial Monitor
- `build_flags` เปิดใช้งาน **PSRAM 4 MB** และ `board_build.partitions = huge_app.csv` เตรียมพร้อมสำหรับบทเรียนกล้องและ Wi-Fi
