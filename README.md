# ESP32-CAM Lab 03: OV2640 Camera Capture (`lab03-camera-capture`)

โปรเจกต์ฝึกปฏิบัติการเริ่มต้นใช้งานโมดูลกล้อง **OV2640** และสั่ง **ถ่ายภาพนิ่ง (Image Capture)** บนบอร์ด **AI-Thinker ESP32-CAM** ด้วย `esp_camera.h`

---

## หน้าที่ของโปรแกรม (`src/main.cpp`)
1. **เริ่มต้นกล้อง OV2640 (`esp_camera_init`)** — ตั้งค่า Pinout มาตรฐานของบอร์ด AI-Thinker ESP32-CAM และเก็บ Frame Buffer ภาพ JPEG ไว้ใน **PSRAM 4 MB** (`CAMERA_FB_IN_PSRAM`)
2. **ทดสอบถ่ายภาพอัตโนมัติตอนบูต** — ทิ้งเฟรมแรก 1 เฟรมเพื่อปรับแสง จากนั้นถ่ายภาพทดสอบ 1 ภาพ รายงานความละเอียด ขนาดไฟล์ (bytes/KB) เวลาที่ใช้ถ่าย และตรวจสอบหัวไฟล์ JPEG (`0xFF 0xD8`)
3. **คืนหน่วยความจำอย่างถูกต้อง** — ใช้ `esp_camera_fb_return(fb)` ทุกครั้งหลังอ่านภาพเสร็จ เพื่อป้องกัน Memory Leak / บอร์ดค้าง
4. **ควบคุมผ่าน Serial Monitor (`115200 baud`)** — สั่งถ่ายภาพ (มี/ไม่มี Flash แบบ PWM 30%) และสลับความละเอียดภาพได้ทันที

---

## คำสั่งผ่าน Serial Monitor
| คำสั่ง | การทำงาน |
| :--- | :--- |
| `c` | ถ่ายภาพนิ่ง 1 ภาพ (ไม่เปิด Flash) |
| `f` | ถ่ายภาพนิ่ง 1 ภาพ พร้อมเปิดไฟ Flash LED แบบ PWM 30% |
| `1` | เปลี่ยนความละเอียดเป็น **QVGA** (`320 x 240`) |
| `2` | เปลี่ยนความละเอียดเป็น **VGA** (`640 x 480`) *(ค่าเริ่มต้น)* |
| `3` | เปลี่ยนความละเอียดเป็น **SVGA** (`800 x 600`) |
| `i` | แสดงข้อมูลเซนเซอร์กล้อง (`OV2640`) และหน่วยความจำ Free Heap / Free PSRAM |
| `h` | แสดงเมนูคำสั่ง |

---

## ตัวอย่างผลลัพธ์บน Serial Monitor
```text
[Init] Initializing OV2640 camera...
[Init] Camera OV2640 READY!
Sensor PID   : 0x0026 (OV2640)
Free Heap    : 268420 bytes
Free PSRAM   : 4065120 / 4194304 bytes
[Test] Taking initial test photo...
[Capture #1] NO-FLASH | 640x480 px | Size: 18432 bytes (18.00 KB) | Time: 42 ms | JPEG: VALID (FF D8)
```

---

## การแก้ปัญหาที่พบบ่อย
- **`Camera init failed (0x105 / 0x20004)`:** ปิดไฟบอร์ดแล้วถอด-เสียบสายแพกล้อง OV2640 ใหม่ให้ตรงและล็อกสนิท
- **Serial Monitor เงียบ:** ตรวจสอบว่ามี `monitor_rts = 0` และ `monitor_dtr = 0` ใน `platformio.ini` แล้วกดปุ่ม `RST` 1 ครั้ง
