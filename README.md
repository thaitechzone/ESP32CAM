# ESP32-CAM First Project (VS Code + PlatformIO)

โปรเจกต์เริ่มต้นสำหรับทดสอบความพร้อมของบอร์ด **AI-Thinker ESP32-CAM** ด้วย Arduino Framework บน **VS Code + PlatformIO**

---

## หน้าที่ของโปรแกรม (`src/main.cpp`)
1. **Serial & System Info** — ทดสอบการสื่อสารผ่าน Serial Monitor (`115200 baud`) และแสดงข้อมูลระบบของบอร์ด ได้แก่ Chip Model, จำนวน Core, ความถี่ CPU, ขนาด Flash, Free Heap, สถานะ/ขนาด **PSRAM (4 MB)** และ Chip ID (MAC)
2. **Flash LED Test (`GPIO 4`, Active High)** — ทดสอบเปิดไฟ Flash สั้นๆ `100 ms` ตอนเริ่มทำงาน และยิงสั้นๆ `80 ms` ทุกๆ 5 วินาที เพื่อตรวจสอบว่าไฟเลี้ยงเสถียร ไม่เกิดอาการไฟตก (Brownout)
3. **Status LED Blink (`GPIO 33`, Active Low)** — กระพริบไฟสีแดงบนบอร์ดทุก 1 วินาที (`LOW` = ติด, `HIGH` = ดับ) พร้อมแสดงค่า Uptime และ Free Heap ต่อเนื่องบน Serial Monitor

---

## การตั้งค่าสำคัญใน `platformio.ini`

| ค่าที่ตั้ง | หน้าที่และความสำคัญ |
| :--- | :--- |
| `monitor_rts = 0`<br>`monitor_dtr = 0` | **สำคัญมากสำหรับ ESP32-CAM-MB (CH340):** ปิดสัญญาณ RTS และ DTR ตอนเปิด Serial Monitor เพื่อไม่ให้วงจร Auto-Reset ค้างบอร์ดไว้ในโหมด Reset/Bootloader (หากไม่ใส่ หน้าจอ Serial Monitor มักจะเงียบไม่แสดงข้อความ) |
| `build_flags`<br>`-DBOARD_HAS_PSRAM`<br>`-mfix-esp32-psram-cache-issue` | เปิดใช้งานหน่วยความจำ **PSRAM 4 MB** บนบอร์ด AI-Thinker ESP32-CAM สำหรับรองรับงานถ่ายภาพนิ่งในบทเรียนถัดไป |
| `board_build.partitions = huge_app.csv` | ขยายพื้นที่หน่วยความจำโปรแกรมให้รองรับไลบรารีกล้อง, Wi-Fi และ Web Server |
| `monitor_speed = 115200`<br>`upload_speed = 115200` | กำหนดความเร็ว Serial Monitor และความเร็วอัปโหลดที่เสถียรสำหรับผู้เริ่มต้น |

---

## ขั้นตอนการทดสอบใน VS Code + PlatformIO
1. เปิดโฟลเดอร์โปรเจกต์นี้ใน **VS Code** (ที่ติดตั้งส่วนขยาย **PlatformIO IDE** แล้ว)
2. เสียบบอร์ด ESP32-CAM บนฐาน **ESP32-CAM-MB** แล้วต่อสาย Micro-USB (Data + Power) เข้าคอมพิวเตอร์
3. กด **Build (`✓`)** และ **Upload (`→`)** ที่แถบด้านล่างของ VS Code
4. กดเปิด **Serial Monitor (ไอคอนปลั๊กไฟ)** แล้วกดปุ่ม **RST** บนบอร์ด 1 ครั้งเพื่อดูข้อมูลเริ่มต้น

---

## ตัวอย่างผลลัพธ์ที่คาดหวังบน Serial Monitor
```text
========================================
  Hello ESP32-CAM : First Project Test
========================================
Chip Model     : ESP32-D0WDQ6 (Rev 100)
CPU Cores      : 2 Core(s)
CPU Frequency  : 240 MHz
Flash Size     : 4 MB
Free Heap      : 326312 bytes
PSRAM Status   : FOUND (Total: 4194304 bytes, Free: 4192124 bytes)
Chip ID (MAC)  : B8C7B5F23A08
========================================
[Test] Testing Flash LED (GPIO 4)...
[Flash LED] ON (100 ms)
[Flash LED] OFF
[Test] Starting Status LED (GPIO 33) blink loop...

[#1] Status LED: ON  | Uptime: 1 s | Free Heap: 326312 bytes
[#2] Status LED: ON  | Uptime: 2 s | Free Heap: 326312 bytes
```

---

## การแก้ปัญหาที่พบบ่อย (Troubleshooting)
- **Serial Monitor เงียบไม่แสดงข้อความ:** ตรวจสอบว่าใส่ `monitor_rts = 0` และ `monitor_dtr = 0` ใน `platformio.ini` แล้ว จากนั้นปิดและเปิด Serial Monitor ใหม่ แล้วกดปุ่ม `RST` 1 ครั้ง
- **อัปโหลดไม่เข้า (`Failed to connect`):** ตรวจสอบ COM Port, ไดรเวอร์ CH340 หรือกดปุ่ม `IO0` ค้างไว้แล้วกด `RST` 1 ครั้งก่อนอัปโหลด
- **ขึ้นข้อความ `Brownout detector was triggered`:** เปลี่ยนสาย Micro-USB ที่สั้น/คุณภาพดีขึ้น หรือย้ายพอร์ต USB ที่จ่ายกระแสได้เพียงพอ
