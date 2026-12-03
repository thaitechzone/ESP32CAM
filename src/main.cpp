/*
 * ============================================================================
 * ชื่อโปรแกรม : ESP32-CAM Lab 03 - OV2640 Camera Capture (Image Capture)
 * บอร์ดเป้าหมาย : AI-Thinker ESP32-CAM (Arduino-ESP32 Core 3.x / VS Code + PlatformIO)
 * หน้าที่ของโปรแกรม :
 *   1. ตั้งค่าและเริ่มต้นใช้งานโมดูลกล้อง OV2640 ด้วยไลบรารี esp_camera.h
 *      โดยใช้หน่วยความจำ PSRAM (CAMERA_FB_IN_PSRAM) สำหรับเก็บ Frame Buffer ภาพ JPEG
 *   2. ทดสอบถ่ายภาพนิ่งอัตโนมัติ 1 ภาพตอนเปิดเครื่อง พร้อมรายงานขนาดไฟล์ (bytes),
 *      ความละเอียดภาพ, เวลาที่ใช้ถ่าย และคืนหน่วยความจำด้วย esp_camera_fb_return()
 *   3. รองรับคำสั่งผ่าน Serial Monitor (115200 baud):
 *      - พิมพ์ 'c' : ถ่ายภาพนิ่ง 1 ภาพ (ไม่เปิด Flash)
 *      - พิมพ์ 'f' : ถ่ายภาพนิ่ง 1 ภาพ พร้อมเปิดไฟ Flash LED (PWM 30% ลดไฟกระชาก)
 *      - พิมพ์ '1' : เปลี่ยนความละเอียดเป็น QVGA (320 x 240)
 *      - พิมพ์ '2' : เปลี่ยนความละเอียดเป็น VGA  (640 x 480) [ค่าเริ่มต้น]
 *      - พิมพ์ '3' : เปลี่ยนความละเอียดเป็น SVGA (800 x 600)
 *      - พิมพ์ 'i' : แสดงข้อมูลเซนเซอร์กล้องและหน่วยความจำ (Heap / PSRAM)
 *      - พิมพ์ 'h' : แสดงเมนูคำสั่ง
 * ============================================================================
 */

#include <Arduino.h>
#include "esp_camera.h"

// กำหนดขา LED บนบอร์ด AI-Thinker ESP32-CAM
constexpr uint8_t  STATUS_LED_PIN  = 33;    // Red Status LED (Active Low)
constexpr uint8_t  FLASH_LED_PIN   = 4;     // White Flash LED (PWM)
constexpr uint32_t FLASH_PWM_FREQ  = 5000;
constexpr uint8_t  FLASH_PWM_RES   = 8;     // 0 - 255
constexpr uint8_t  FLASH_SAFE_DUTY = 76;    // ~30% ความสว่าง (ปลอดภัยจาก Brownout)

// แผนผังขากล้อง OV2640 สำหรับบอร์ด AI-Thinker ESP32-CAM
constexpr int PWDN_GPIO_NUM  = 32;
constexpr int RESET_GPIO_NUM = -1;
constexpr int XCLK_GPIO_NUM  = 0;
constexpr int SIOD_GPIO_NUM  = 26;
constexpr int SIOC_GPIO_NUM  = 27;

constexpr int Y9_GPIO_NUM    = 35;
constexpr int Y8_GPIO_NUM    = 34;
constexpr int Y7_GPIO_NUM    = 39;
constexpr int Y6_GPIO_NUM    = 36;
constexpr int Y5_GPIO_NUM    = 21;
constexpr int Y4_GPIO_NUM    = 19;
constexpr int Y3_GPIO_NUM    = 18;
constexpr int Y2_GPIO_NUM    = 5;
constexpr int VSYNC_GPIO_NUM = 25;
constexpr int HREF_GPIO_NUM  = 23;
constexpr int PCLK_GPIO_NUM  = 22;

bool     cameraReady  = false;
uint32_t captureCount = 0;

bool initCamera() {
  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  // หากมี PSRAM ให้ใช้ความละเอียดสูงขึ้นและเก็บ Frame Buffer ใน PSRAM
  if (psramFound()) {
    config.frame_size   = FRAMESIZE_VGA;         // 640 x 480
    config.jpeg_quality = 12;                    // 0-63 (ค่าน้อย = ภาพคมชัดกว่า, ไฟล์ใหญ่กว่า)
    config.fb_count     = 2;
    config.fb_location  = CAMERA_FB_IN_PSRAM;
    config.grab_mode    = CAMERA_GRAB_LATEST;
  } else {
    config.frame_size   = FRAMESIZE_QVGA;        // 320 x 240
    config.jpeg_quality = 15;
    config.fb_count     = 1;
    config.fb_location  = CAMERA_FB_IN_DRAM;
    config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("[ERROR] Camera init failed with error 0x%x\n", err);
    Serial.println("        ตรวจสอบการเสียบสายแพกล้อง OV2640 ให้แน่นแล้วกด RST ใหม่");
    return false;
  }

  // ทิ้งเฟรมแรก 1 เฟรมเพื่อให้ Auto Exposure / White Balance ปรับแสงก่อน
  camera_fb_t* warmup = esp_camera_fb_get();
  if (warmup) {
    esp_camera_fb_return(warmup);
  }

  return true;
}

void printCameraInfo() {
  sensor_t* s = esp_camera_sensor_get();
  Serial.println();
  Serial.println("----------------------------------------");
  Serial.println("  Camera & Memory Status");
  Serial.println("----------------------------------------");
  if (s) {
    Serial.printf("Sensor PID   : 0x%04X (%s)\n",
                  s->id.PID, (s->id.PID == OV2640_PID) ? "OV2640" : "Other");
    Serial.printf("Frame Size   : enum %d\n", s->status.framesize);
    Serial.printf("JPEG Quality : %d\n", s->status.quality);
  }
  Serial.printf("Free Heap    : %u bytes\n", ESP.getFreeHeap());
  if (psramFound()) {
    Serial.printf("Free PSRAM   : %u / %u bytes\n", ESP.getFreePsram(), ESP.getPsramSize());
  }
  Serial.println("----------------------------------------\n");
}

void printHelp() {
  Serial.println();
  Serial.println("========================================");
  Serial.println("  ESP32-CAM Lab 03 : OV2640 Capture     ");
  Serial.println("========================================");
  Serial.println("คำสั่งผ่าน Serial Monitor:");
  Serial.println("  c -> ถ่ายภาพนิ่ง 1 ภาพ (ไม่เปิด Flash)");
  Serial.println("  f -> ถ่ายภาพนิ่ง 1 ภาพ พร้อม Flash (PWM 30%)");
  Serial.println("  1 -> ตั้งความละเอียด QVGA (320 x 240)");
  Serial.println("  2 -> ตั้งความละเอียด VGA  (640 x 480)");
  Serial.println("  3 -> ตั้งความละเอียด SVGA (800 x 600)");
  Serial.println("  i -> แสดงข้อมูลเซนเซอร์และหน่วยความจำ");
  Serial.println("  h -> แสดงเมนูนี้อีกครั้ง");
  Serial.println("========================================\n");
}

void capturePhoto(bool useFlash) {
  if (!cameraReady) {
    Serial.println("[ERROR] กล้องยังไม่พร้อมใช้งาน");
    return;
  }

  // เปิดไฟ Flash แบบนุ่มนวล (PWM 30%) หากสั่งถ่ายพร้อม Flash
  if (useFlash) {
    ledcWrite(FLASH_LED_PIN, FLASH_SAFE_DUTY);
    delay(150);  // รอแสงนิ่งก่อนจับภาพ
  }

  digitalWrite(STATUS_LED_PIN, LOW);  // กระพริบ Status LED ขณะถ่าย
  uint32_t startMs = millis();

  camera_fb_t* fb = esp_camera_fb_get();

  uint32_t elapsedMs = millis() - startMs;
  digitalWrite(STATUS_LED_PIN, HIGH);

  if (useFlash) {
    ledcWrite(FLASH_LED_PIN, 0);
  }

  if (!fb) {
    Serial.println("[ERROR] Camera capture failed (fb == nullptr)");
    return;
  }

  captureCount++;
  bool validJpegHeader = (fb->len >= 2 && fb->buf[0] == 0xFF && fb->buf[1] == 0xD8);

  Serial.printf("[Capture #%lu] %s | %ux%u px | Size: %u bytes (%.2f KB) | Time: %lu ms | JPEG: %s\n",
                (unsigned long)captureCount,
                useFlash ? "FLASH" : "NO-FLASH",
                (unsigned int)fb->width,
                (unsigned int)fb->height,
                (unsigned int)fb->len,
                fb->len / 1024.0f,
                (unsigned long)elapsedMs,
                validJpegHeader ? "VALID (FF D8)" : "UNKNOWN");

  // คืนหน่วยความจำ Frame Buffer ทุกครั้งหลังใช้งานเสร็จ เพื่อป้องกัน Memory Leak
  esp_camera_fb_return(fb);
}

void setResolution(framesize_t size, const char* label) {
  sensor_t* s = esp_camera_sensor_get();
  if (!s) {
    Serial.println("[ERROR] ไม่พบเซนเซอร์กล้อง");
    return;
  }
  s->set_framesize(s, size);
  Serial.printf("[Config] เปลี่ยนความละเอียดเป็น %s เรียบร้อยแล้ว\n", label);
}

void handleSerialCommand() {
  if (!Serial.available()) {
    return;
  }

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) {
    return;
  }

  if (cmd.equalsIgnoreCase("c")) {
    capturePhoto(false);
  } else if (cmd.equalsIgnoreCase("f")) {
    capturePhoto(true);
  } else if (cmd == "1") {
    setResolution(FRAMESIZE_QVGA, "QVGA (320x240)");
  } else if (cmd == "2") {
    setResolution(FRAMESIZE_VGA, "VGA (640x480)");
  } else if (cmd == "3") {
    setResolution(FRAMESIZE_SVGA, "SVGA (800x600)");
  } else if (cmd.equalsIgnoreCase("i")) {
    printCameraInfo();
  } else if (cmd.equalsIgnoreCase("h")) {
    printHelp();
  } else {
    Serial.printf("[Error] ไม่รู้จักคำสั่ง '%s' (พิมพ์ 'h' เพื่อดูวิธีใช้)\n", cmd.c_str());
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, HIGH);  // Active Low -> ปิดเริ่มต้น

  // ผูกขา Flash LED (GPIO 4) ด้วย PWM เพื่อเปิดแสงอย่างปลอดภัย
  ledcAttach(FLASH_LED_PIN, FLASH_PWM_FREQ, FLASH_PWM_RES);
  ledcWrite(FLASH_LED_PIN, 0);

  printHelp();
  Serial.println("[Init] Initializing OV2640 camera...");

  cameraReady = initCamera();
  if (cameraReady) {
    Serial.println("[Init] Camera OV2640 READY!");
    printCameraInfo();

    // ทดสอบถ่ายภาพนิ่งอัตโนมัติ 1 ภาพตอนเริ่มต้น
    Serial.println("[Test] Taking initial test photo...");
    capturePhoto(false);
  }
}

void loop() {
  handleSerialCommand();
}
