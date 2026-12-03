/*
 * ============================================================================
 * ชื่อโปรแกรม : ESP32-CAM Lab 02 - PWM Flash LED Control (LEDC)
 * บอร์ดเป้าหมาย : AI-Thinker ESP32-CAM (Arduino-ESP32 Core 3.x / VS Code + PlatformIO)
 * หน้าที่ของโปรแกรม :
 *   1. ควบคุมความสว่างของไฟ Flash LED (GPIO 4) ด้วยสัญญาณ PWM (LEDC)
 *      ความถี่ 5,000 Hz ความละเอียด 8-bit (ค่า Duty 0 - 255 หรือ 0% - 100%)
 *   2. รองรับ 2 โหมดการทำงานผ่าน Serial Monitor (115200 baud) แบบ Non-blocking:
 *      - โหมด Auto Fade (ค่าเริ่มต้น / พิมพ์ 'a') : หรี่ไฟขึ้น-ลงอัตโนมัติ (0% <-> 50%)
 *      - โหมด Manual (พิมพ์ตัวเลข 0 - 100)       : กำหนดความสว่างไฟ Flash เป็นเปอร์เซ็นต์ทันที
 *      - พิมพ์ 'h' เพื่อแสดงเมนูคำสั่ง
 *   3. แสดงสถานะด้วย Status LED (GPIO 33, Active Low) และรายงานค่า PWM บน Serial Monitor
 * หมายเหตุ :
 *   - ใช้ API LEDC แบบใหม่ของ Arduino-ESP32 Core 3.x: ledcAttach(pin, freq, res) และ ledcWrite(pin, duty)
 *   - การใช้ PWM ช่วยลดความร้อน ลดแสงแสบตา และลดโอกาสไฟตก (Brownout) เมื่อเทียบกับการเปิด 100% ค้าง
 * ============================================================================
 */

#include <Arduino.h>

// กำหนดขา LED บนบอร์ด AI-Thinker ESP32-CAM
constexpr uint8_t STATUS_LED_PIN = 33;  // Red Status LED (Active Low: LOW = ติด, HIGH = ดับ)
constexpr uint8_t FLASH_LED_PIN  = 4;   // White Flash LED (PWM Output)

// กำหนดพารามิเตอร์ PWM (LEDC)
constexpr uint32_t PWM_FREQ_HZ    = 5000;  // ความถี่ PWM 5 kHz (ตาคนมองไม่เห็นการกระพริบ)
constexpr uint8_t  PWM_RES_BITS   = 8;     // ความละเอียด 8-bit (0 - 255)
constexpr uint8_t  PWM_MAX_DUTY   = 255;
constexpr uint8_t  AUTO_MAX_PCT   = 50;    // จำกัดความสว่างสูงสุดในโหมด Auto Fade ที่ 50% เพื่อไม่ให้แสบตา/ร้อน

// ตัวแปรสถานะการทำงาน
bool     autoFadeMode    = true;
int      currentPercent  = 0;
int      fadeDirection   = 1;     // 1 = สว่างขึ้น, -1 = หรี่ลง
uint32_t lastFadeMs      = 0;
uint32_t lastLogMs       = 0;
constexpr uint32_t FADE_STEP_INTERVAL_MS = 40;   // ปรับความสว่างทุก 40 ms
constexpr uint32_t LOG_INTERVAL_MS       = 500;  // พิมพ์สถานะทุก 500 ms ในโหมด Auto

void setFlashPercent(int percent) {
  percent = constrain(percent, 0, 100);
  currentPercent = percent;

  // แปลงค่า 0-100% เป็น Duty Cycle 0-255
  uint8_t duty = static_cast<uint8_t>((percent * PWM_MAX_DUTY) / 100);
  ledcWrite(FLASH_LED_PIN, duty);
}

void printHelp() {
  Serial.println();
  Serial.println("========================================");
  Serial.println("  ESP32-CAM Lab 02 : PWM Flash Control  ");
  Serial.println("========================================");
  Serial.printf("PWM Pin : GPIO %u | Freq : %lu Hz | Res : %u-bit (0-%u)\n",
                FLASH_LED_PIN, (unsigned long)PWM_FREQ_HZ, PWM_RES_BITS, PWM_MAX_DUTY);
  Serial.println("คำสั่งผ่าน Serial Monitor:");
  Serial.println("  a       -> เปิดโหมด Auto Fade (หรี่ไฟ 0% <-> 50% อัตโนมัติ)");
  Serial.println("  0 - 100 -> ปรับความสว่าง Manual เป็น % (เช่น 0, 10, 25, 50, 100)");
  Serial.println("  h       -> แสดงเมนูนี้อีกครั้ง");
  Serial.println("========================================\n");
}

void handleSerialCommand() {
  if (!Serial.available()) {
    return;
  }

  String input = Serial.readStringUntil('\n');
  input.trim();
  if (input.length() == 0) {
    return;
  }

  if (input.equalsIgnoreCase("h")) {
    printHelp();
    return;
  }

  if (input.equalsIgnoreCase("a")) {
    autoFadeMode = true;
    fadeDirection = 1;
    Serial.println("[Mode] Switched to AUTO FADE (0% <-> 50%)");
    return;
  }

  // ตรวจสอบว่าเป็นตัวเลข 0 - 100 หรือไม่
  bool isNumber = true;
  for (size_t i = 0; i < input.length(); i++) {
    if (!isDigit(input[i])) {
      isNumber = false;
      break;
    }
  }

  if (isNumber) {
    int targetPct = input.toInt();
    if (targetPct >= 0 && targetPct <= 100) {
      autoFadeMode = false;
      setFlashPercent(targetPct);
      uint8_t duty = static_cast<uint8_t>((currentPercent * PWM_MAX_DUTY) / 100);
      Serial.printf("[Manual] Flash Brightness = %3d%% (Duty: %3u / %u)\n",
                    currentPercent, duty, PWM_MAX_DUTY);
      return;
    }
  }

  Serial.printf("[Error] ไม่รู้จักคำสั่ง '%s' (พิมพ์ 'h' เพื่อดูวิธีใช้)\n", input.c_str());
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  // ตั้งค่า Status LED (Active Low) ให้ติดค้างเพื่อบอกว่าระบบพร้อมทำงาน
  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LOW);

  // ผูกขา Flash LED (GPIO 4) เข้ากับระบบ PWM (LEDC API ของ Arduino-ESP32 Core 3.x)
  bool ok = ledcAttach(FLASH_LED_PIN, PWM_FREQ_HZ, PWM_RES_BITS);
  if (!ok) {
    Serial.println("[ERROR] ledcAttach failed!");
  }

  setFlashPercent(0);
  printHelp();
  Serial.println("[Mode] Starting in AUTO FADE (0% <-> 50%)...");
}

void loop() {
  // 1. รับคำสั่งจาก Serial Monitor ตลอดเวลา (Non-blocking)
  handleSerialCommand();

  // 2. อัปเดตการหรี่ไฟอัตโนมัติเมื่ออยู่ในโหมด Auto Fade
  if (autoFadeMode) {
    uint32_t now = millis();

    if (now - lastFadeMs >= FADE_STEP_INTERVAL_MS) {
      lastFadeMs = now;

      currentPercent += fadeDirection;
      if (currentPercent >= AUTO_MAX_PCT) {
        currentPercent = AUTO_MAX_PCT;
        fadeDirection = -1;
      } else if (currentPercent <= 0) {
        currentPercent = 0;
        fadeDirection = 1;
      }

      setFlashPercent(currentPercent);
    }

    if (now - lastLogMs >= LOG_INTERVAL_MS) {
      lastLogMs = now;
      uint8_t duty = static_cast<uint8_t>((currentPercent * PWM_MAX_DUTY) / 100);
      Serial.printf("[Auto Fade] Brightness: %3d%% | Duty: %3u / %u\n",
                    currentPercent, duty, PWM_MAX_DUTY);
    }
  }
}
