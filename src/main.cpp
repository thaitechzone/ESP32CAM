/*
 * ============================================================================
 * ชื่อโปรแกรม : ESP32-CAM First Project - Board Verification Test
 * บอร์ดเป้าหมาย : AI-Thinker ESP32-CAM (Arduino Framework / VS Code + PlatformIO)
 * หน้าที่ของโปรแกรม :
 *   1. ทดสอบการสื่อสารผ่าน Serial Monitor (115200 baud) และแสดงข้อมูลระบบของบอร์ด
 *      (Chip Model, CPU Cores/Freq, Flash Size, Free Heap, PSRAM 4MB และ MAC)
 *   2. ทดสอบไฟ Flash LED บนบอร์ด (GPIO 4, Active High) โดยเปิดสั้นๆ ตอนเริ่มต้น (100 ms)
 *      และทุกๆ 5 วินาที (80 ms) เพื่อยืนยันว่าไฟเลี้ยงเสถียร ไม่เกิด Brownout
 *   3. ทดสอบกระพริบ Status LED บนบอร์ด (GPIO 33, Active Low) ทุก 1 วินาที
 *      พร้อมแสดงค่า Uptime และ Free Heap ต่อเนื่องบน Serial Monitor
 * ============================================================================
 */

#include <Arduino.h>

// กำหนดขา LED บนบอร์ด AI-Thinker ESP32-CAM
constexpr uint8_t STATUS_LED_PIN = 33;  // Red Status LED (Active Low: LOW = ติด, HIGH = ดับ)
constexpr uint8_t FLASH_LED_PIN  = 4;   // White Flash LED (Active High: HIGH = ติด, LOW = ดับ)

uint32_t blinkCount = 0;

void printSystemInfo() {
  Serial.println();
  Serial.println("========================================");
  Serial.println("  Hello ESP32-CAM : First Project Test  ");
  Serial.println("========================================");

  Serial.printf("Chip Model     : %s (Rev %d)\n", ESP.getChipModel(), ESP.getChipRevision());
  Serial.printf("CPU Cores      : %d Core(s)\n", ESP.getChipCores());
  Serial.printf("CPU Frequency  : %u MHz\n", ESP.getCpuFreqMHz());
  Serial.printf("Flash Size     : %u MB\n", ESP.getFlashChipSize() / (1024 * 1024));
  Serial.printf("Free Heap      : %u bytes\n", ESP.getFreeHeap());

  if (psramFound()) {
    Serial.printf("PSRAM Status   : FOUND (Total: %u bytes, Free: %u bytes)\n",
                  ESP.getPsramSize(), ESP.getFreePsram());
  } else {
    Serial.println("PSRAM Status   : NOT FOUND (ตรวจสอบ build_flags ใน platformio.ini)");
  }

  uint64_t chipId = ESP.getEfuseMac();
  Serial.printf("Chip ID (MAC)  : %04X%08X\n",
                (uint16_t)(chipId >> 32), (uint32_t)chipId);
  Serial.println("========================================");
}

void pulseFlashLed(uint16_t durationMs) {
  Serial.printf("[Flash LED] ON (%u ms)\n", durationMs);
  digitalWrite(FLASH_LED_PIN, HIGH);
  delay(durationMs);
  digitalWrite(FLASH_LED_PIN, LOW);
  Serial.println("[Flash LED] OFF");
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // รอให้ Serial Monitor เชื่อมต่อก่อนพิมพ์ข้อความเริ่มต้น

  // ตั้งค่าขา LED และปิดไฟเริ่มต้น
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, HIGH);  // Active Low -> HIGH คือดับ
  digitalWrite(FLASH_LED_PIN, LOW);    // Active High -> LOW คือดับ

  // 1. แสดงข้อมูลระบบของบอร์ดบน Serial Monitor
  printSystemInfo();

  // 2. ทดสอบเปิดไฟ Flash LED สั้นๆ 1 ครั้งตอนเริ่มทำงาน
  Serial.println("[Test] Testing Flash LED (GPIO 4)...");
  pulseFlashLed(100);
  Serial.println("[Test] Starting Status LED (GPIO 33) blink loop...\n");
}

void loop() {
  blinkCount++;

  // กระพริบ Status LED (GPIO 33, Active Low)
  digitalWrite(STATUS_LED_PIN, LOW);   // ติด
  Serial.printf("[#%lu] Status LED: ON  | Uptime: %lu s | Free Heap: %u bytes\n",
                (unsigned long)blinkCount,
                (unsigned long)(millis() / 1000),
                ESP.getFreeHeap());
  delay(500);

  digitalWrite(STATUS_LED_PIN, HIGH);  // ดับ
  delay(500);

  // ทุกๆ 5 รอบ (ประมาณ 5 วินาที) ให้ยิงไฟ Flash LED สั้นๆ 80 ms
  if (blinkCount % 5 == 0) {
    pulseFlashLed(80);
  }
}
