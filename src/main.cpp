/*
 * ============================================================================
 * ชื่อโปรแกรม : ESP32-CAM Lab 04 - Camera Capture Web Service + WiFiManager
 * บอร์ดเป้าหมาย : AI-Thinker ESP32-CAM (Arduino-ESP32 Core 3.x / VS Code + PlatformIO)
 * หน้าที่ของโปรแกรม :
 *   1. เชื่อมต่อ Wi-Fi ด้วยไลบรารี WiFiManager (Captive Portal):
 *      - หากยังไม่เคยตั้งค่า Wi-Fi หรือต่อไม่ติด บอร์ดจะเปิด Wi-Fi ชื่อ "ESP32CAM-Setup"
 *        (รหัสผ่าน "12345678") ให้เชื่อมต่อจากมือถือ/คอม แล้วเลือก Wi-Fi 2.4GHz ที่ต้องการ
 *      - หากไม่ตั้งค่าภายใน 3 นาที จะสลับเข้าโหมด AP สำรอง ("ESP32CAM-Lab04") เพื่อให้ใช้งานได้ทันที
 *   2. เปิด Web Server / Web Service (Port 80) รวมความสามารถจาก Lab 01 - 03:
 *      - GET /              : หน้าเว็บควบคุม (Web UI) สั่งถ่ายภาพ ปรับความละเอียด ปรับ Flash PWM
 *                             เปิด-ปิด Status LED แสดงภาพถ่าย JPEG และปุ่มรีเซ็ต Wi-Fi
 *      - GET /capture       : Web Service คืนค่าภาพถ่าย JPEG (?flash=1&pwm=30&res=vga)
 *      - GET /api/status    : คืนค่าข้อมูลบอร์ด กล้อง Wi-Fi และหน่วยความจำ (Heap/PSRAM) เป็น JSON
 *      - GET /api/config    : ปรับความละเอียด (?res=...), คุณภาพ (?quality=...), Flash PWM, Status LED
 *      - GET /api/wifi-reset: ล้างค่า Wi-Fi ที่บันทึกไว้แล้วรีบูตเข้า WiFiManager ใหม่
 *   3. คำสั่งผ่าน Serial Monitor (115200 baud):
 *      - พิมพ์ 'i' : แสดง IP Address และสถานะ Wi-Fi ปัจจุบัน
 *      - พิมพ์ 'r' : ล้างค่า Wi-Fi และรีบูตเข้าโหมด WiFiManager
 * ============================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiManager.h>
#include "esp_camera.h"

// ชื่อ AP สำหรับ WiFiManager Captive Portal และ AP สำรอง
const char* WM_AP_SSID     = "ESP32CAM-Setup";
const char* WM_AP_PASSWORD = "12345678";
const char* FALLBACK_SSID  = "ESP32CAM-Lab04";
const char* FALLBACK_PASS  = "12345678";

// กำหนดขา LED บนบอร์ด AI-Thinker ESP32-CAM
constexpr uint8_t  STATUS_LED_PIN = 33;  // Red Status LED (Active Low: LOW = ติด, HIGH = ดับ)
constexpr uint8_t  FLASH_LED_PIN  = 4;   // White Flash LED (PWM)
constexpr uint32_t FLASH_PWM_FREQ = 5000;
constexpr uint8_t  FLASH_PWM_RES  = 8;   // 0 - 255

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

WebServer server(80);

// สถานะระบบปัจจุบัน
bool        cameraReady     = false;
bool        isApMode        = false;
bool        statusLedOn     = false;
int         flashPwmPercent = 0;
int         captureFlashPct = 30;
int         jpegQuality     = 12;
String      currentResName  = "vga";
uint32_t    captureCount    = 0;

// ============================================================================
// หน้าเว็บควบคุม (Web UI) เก็บใน Flash Memory (PROGMEM)
// ============================================================================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="th">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>ESP32-CAM Web Service (Lab 04)</title>
  <style>
    :root { --bg:#0f172a; --card:#1e293b; --accent:#38bdf8; --accent2:#f59e0b; --danger:#ef4444; --text:#f1f5f9; --muted:#94a3b8; }
    * { box-sizing:border-box; font-family:system-ui,-apple-system,sans-serif; }
    body { margin:0; padding:16px; background:var(--bg); color:var(--text); }
    .wrap { max-width:860px; margin:0 auto; display:grid; gap:16px; }
    .card { background:var(--card); border-radius:14px; padding:16px; box-shadow:0 6px 20px rgba(0,0,0,.3); }
    h1 { margin:0 0 6px; font-size:1.35rem; color:var(--accent); }
    .sub { margin:0; color:var(--muted); font-size:.9rem; }
    .viewer { width:100%; min-height:280px; background:#020617; border-radius:10px; display:flex; align-items:center; justify-content:center; overflow:hidden; position:relative; }
    .viewer img { width:100%; height:auto; display:block; }
    .placeholder { color:var(--muted); padding:32px; text-align:center; }
    .row { display:flex; flex-wrap:wrap; gap:10px; align-items:center; margin-top:12px; }
    button, select { border:none; border-radius:8px; padding:10px 14px; font-size:.95rem; cursor:pointer; font-weight:600; }
    .btn-primary { background:var(--accent); color:#0f172a; }
    .btn-flash { background:var(--accent2); color:#0f172a; }
    .btn-sec { background:#334155; color:var(--text); }
    .btn-danger { background:var(--danger); color:#fff; }
    button:disabled { opacity:.55; cursor:wait; }
    select { background:#0f172a; color:var(--text); border:1px solid #334155; }
    .slider-box { display:flex; align-items:center; gap:10px; flex:1; min-width:220px; }
    input[type=range] { flex:1; accent-color:var(--accent2); }
    .meta { display:grid; grid-template-columns:repeat(auto-fit,minmax(145px,1fr)); gap:8px; margin-top:12px; }
    .pill { background:#0f172a; border-radius:8px; padding:8px 10px; font-size:.85rem; }
    .pill span { display:block; color:var(--muted); font-size:.75rem; }
    .api-list { font-family:monospace; font-size:.82rem; color:#cbd5e1; line-height:1.7; }
  </style>
</head>
<body>
  <div class="wrap">
    <div class="card">
      <h1>ESP32-CAM Web Service + WiFiManager (Lab 04)</h1>
      <p class="sub">ควบคุมโหมดถ่ายภาพนิ่ง, ปรับความละเอียด, หรี่ไฟ Flash PWM และดูสถานะบอร์ดผ่าน HTTP</p>
    </div>

    <div class="card">
      <div class="viewer" id="viewer">
        <div class="placeholder" id="placeholder">กดปุ่ม "ถ่ายภาพ" เพื่อแสดงภาพจากกล้อง OV2640</div>
        <img id="photo" alt="Captured Photo" style="display:none" />
      </div>

      <div class="row">
        <button class="btn-primary" id="btnCap" onclick="capture(false)">📷 ถ่ายภาพ (No Flash)</button>
        <button class="btn-flash" id="btnCapFlash" onclick="capture(true)">⚡ ถ่ายภาพ + Flash</button>
        <select id="res" onchange="updateRes()">
          <option value="qvga">QVGA (320×240)</option>
          <option value="vga" selected>VGA (640×480)</option>
          <option value="svga">SVGA (800×600)</option>
          <option value="xga">XGA (1024×768)</option>
        </select>
        <button class="btn-sec" id="btnDl" onclick="downloadImg()" disabled>💾 ดาวน์โหลด JPG</button>
      </div>

      <div class="row">
        <div class="slider-box">
          <label for="pwm">Flash PWM: <b id="pwmVal">30%</b></label>
          <input type="range" id="pwm" min="0" max="100" value="30" oninput="pwmVal.textContent=this.value+'%'" />
        </div>
        <button class="btn-sec" onclick="testFlash()">🔦 ทดสอบไฟ Flash</button>
        <button class="btn-sec" onclick="offFlash()">ปิด Flash</button>
        <button class="btn-sec" id="btnStatusLed" onclick="toggleStatusLed()">🔴 Status LED: OFF</button>
        <button class="btn-danger" onclick="resetWifi()">🔄 รีเซ็ต Wi-Fi</button>
      </div>

      <div class="meta">
        <div class="pill"><span>ความละเอียด</span><b id="mRes">-</b></div>
        <div class="pill"><span>ขนาดไฟล์ภาพ</span><b id="mSize">-</b></div>
        <div class="pill"><span>เวลาถ่ายภาพ</span><b id="mTime">-</b></div>
        <div class="pill"><span>Free PSRAM</span><b id="mPsram">-</b></div>
        <div class="pill"><span>IP / โหมด Wi-Fi</span><b id="mWifi">-</b></div>
        <div class="pill"><span>จำนวนภาพที่ถ่าย</span><b id="mCount">0</b></div>
      </div>
    </div>

    <div class="card">
      <div class="sub" style="margin-bottom:6px;font-weight:600;color:#e2e8f0">Web Service Endpoints</div>
      <div class="api-list">
        GET /capture &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;-> ถ่ายภาพ JPEG (ปกติ)<br/>
        GET /capture?flash=1&amp;pwm=30&amp;res=vga -> ถ่ายภาพพร้อม Flash PWM และระบุความละเอียด<br/>
        GET /api/status &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;-> ข้อมูลสถานะบอร์ดและกล้อง (JSON)<br/>
        GET /api/config?flash_pwm=20 &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;-> ปรับไฟ Flash PWM / ความละเอียด / Status LED<br/>
        GET /api/wifi-reset &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;-> ล้างค่า Wi-Fi แล้วรีบูตเข้า WiFiManager
      </div>
    </div>
  </div>

  <script>
    let lastBlobUrl = null;
    let statusLed = 0;

    async function refreshStatus() {
      try {
        const r = await fetch('/api/status');
        const d = await r.json();
        document.getElementById('mPsram').textContent = (d.free_psram / 1024).toFixed(0) + ' KB';
        document.getElementById('mWifi').textContent = d.ip + ' (' + d.wifi_mode + ')';
        document.getElementById('mCount').textContent = d.capture_count;
        document.getElementById('res').value = d.resolution;
        statusLed = d.status_led ? 1 : 0;
        document.getElementById('btnStatusLed').textContent = '🔴 Status LED: ' + (statusLed ? 'ON' : 'OFF');
      } catch (e) {}
    }

    async function capture(useFlash) {
      const btn1 = document.getElementById('btnCap');
      const btn2 = document.getElementById('btnCapFlash');
      btn1.disabled = btn2.disabled = true;
      try {
        const res = document.getElementById('res').value;
        const pwm = document.getElementById('pwm').value;
        const url = `/capture?flash=${useFlash ? 1 : 0}&pwm=${pwm}&res=${res}&t=${Date.now()}`;
        const resp = await fetch(url);
        if (!resp.ok) throw new Error('Capture failed');

        const blob = await resp.blob();
        if (lastBlobUrl) URL.revokeObjectURL(lastBlobUrl);
        lastBlobUrl = URL.createObjectURL(blob);

        const img = document.getElementById('photo');
        img.src = lastBlobUrl;
        img.style.display = 'block';
        document.getElementById('placeholder').style.display = 'none';
        document.getElementById('btnDl').disabled = false;

        document.getElementById('mRes').textContent = resp.headers.get('X-Resolution') || res.toUpperCase();
        document.getElementById('mSize').textContent = (blob.size / 1024).toFixed(2) + ' KB';
        document.getElementById('mTime').textContent = (resp.headers.get('X-Capture-Time-Ms') || '-') + ' ms';
        refreshStatus();
      } catch (e) {
        alert('ถ่ายภาพไม่สำเร็จ: ' + e.message);
      } finally {
        btn1.disabled = btn2.disabled = false;
      }
    }

    async function updateRes() {
      const res = document.getElementById('res').value;
      await fetch(`/api/config?res=${res}`);
      refreshStatus();
    }

    async function testFlash() {
      const pwm = document.getElementById('pwm').value;
      await fetch(`/api/config?flash_pwm=${pwm}`);
    }

    async function offFlash() {
      await fetch('/api/config?flash_pwm=0');
    }

    async function toggleStatusLed() {
      statusLed = statusLed ? 0 : 1;
      await fetch(`/api/config?status_led=${statusLed}`);
      refreshStatus();
    }

    async function resetWifi() {
      if (!confirm('ล้างค่า Wi-Fi และรีบูตเข้าโหมด WiFiManager (ESP32CAM-Setup)?')) return;
      await fetch('/api/wifi-reset');
      alert('กำลังรีบูต... ให้เชื่อม Wi-Fi ชื่อ ESP32CAM-Setup (รหัส 12345678) เพื่อตั้งค่าใหม่');
    }

    function downloadImg() {
      if (!lastBlobUrl) return;
      const a = document.createElement('a');
      a.href = lastBlobUrl;
      a.download = `esp32cam_${Date.now()}.jpg`;
      a.click();
    }

    refreshStatus();
  </script>
</body>
</html>
)rawliteral";

// ============================================================================
// ฟังก์ชันช่วยเหลือสำหรับ Hardware (LED, PWM, Camera)
// ============================================================================
void setFlashPwm(int percent) {
  percent = constrain(percent, 0, 100);
  flashPwmPercent = percent;
  uint8_t duty = static_cast<uint8_t>((percent * 255) / 100);
  ledcWrite(FLASH_LED_PIN, duty);
}

void setStatusLed(bool on) {
  statusLedOn = on;
  digitalWrite(STATUS_LED_PIN, on ? LOW : HIGH);  // Active Low
}

bool applyResolutionByName(const String& name) {
  sensor_t* s = esp_camera_sensor_get();
  if (!s) return false;

  String n = name;
  n.toLowerCase();
  framesize_t target;

  if (n == "qvga") {
    target = FRAMESIZE_QVGA;
  } else if (n == "vga") {
    target = FRAMESIZE_VGA;
  } else if (n == "svga") {
    target = FRAMESIZE_SVGA;
  } else if (n == "xga") {
    target = FRAMESIZE_XGA;
  } else {
    return false;
  }

  if (s->set_framesize(s, target) == 0) {
    currentResName = n;
    return true;
  }
  return false;
}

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

  if (psramFound()) {
    config.frame_size   = FRAMESIZE_VGA;
    config.jpeg_quality = jpegQuality;
    config.fb_count     = 2;
    config.fb_location  = CAMERA_FB_IN_PSRAM;
    config.grab_mode    = CAMERA_GRAB_LATEST;
  } else {
    config.frame_size   = FRAMESIZE_QVGA;
    config.jpeg_quality = 15;
    config.fb_count     = 1;
    config.fb_location  = CAMERA_FB_IN_DRAM;
    config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;
    currentResName      = "qvga";
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("[ERROR] Camera init failed: 0x%x\n", err);
    return false;
  }

  camera_fb_t* warmup = esp_camera_fb_get();
  if (warmup) esp_camera_fb_return(warmup);

  return true;
}

void initWiFiWithManager() {
  WiFi.mode(WIFI_STA);

  // สร้าง WiFiManager เป็น Local Object เพื่อให้ปิด Port 80 เรียบร้อยก่อนเปิด WebServer หลัก
  WiFiManager wm;
  wm.setConnectTimeout(15);       // รอต่อ Wi-Fi เดิมสูงสุด 15 วินาที
  wm.setConfigPortalTimeout(180); // เปิดหน้า Captive Portal รอตั้งค่าสูงสุด 3 นาที

  // แจ้งเตือนผ่าน Status LED เมื่อเข้าสู่โหมด Captive Portal
  wm.setAPCallback([](WiFiManager* myWM) {
    setStatusLed(true);
    Serial.println("\n[WiFiManager] Captive Portal Started!");
    Serial.printf("              Wi-Fi SSID : %s\n", myWM->getConfigPortalSSID().c_str());
    Serial.printf("              Password   : %s\n", WM_AP_PASSWORD);
    Serial.printf("              Config URL : http://%s\n", WiFi.softAPIP().toString().c_str());
  });

  Serial.println("[WiFiManager] Connecting to saved Wi-Fi or starting Config Portal...");
  bool connected = wm.autoConnect(WM_AP_SSID, WM_AP_PASSWORD);
  setStatusLed(false);

  if (connected) {
    isApMode = false;
    Serial.println("[WiFi] Connected via WiFiManager!");
    Serial.printf("       SSID     : %s\n", WiFi.SSID().c_str());
    Serial.printf("       Open URL : http://%s\n", WiFi.localIP().toString().c_str());
    return;
  }

  // กรณีหมดเวลา 3 นาทีโดยยังไม่ได้ตั้งค่า -> เปิด AP สำรองให้ใช้งานกล้องได้ทันที
  isApMode = true;
  WiFi.mode(WIFI_AP);
  WiFi.softAP(FALLBACK_SSID, FALLBACK_PASS);
  Serial.println("[WiFi] Config Portal timeout -> Fallback AP Mode Started!");
  Serial.printf("       SSID     : %s | Password: %s\n", FALLBACK_SSID, FALLBACK_PASS);
  Serial.printf("       Open URL : http://%s\n", WiFi.softAPIP().toString().c_str());
}

void resetWifiAndRestart() {
  Serial.println("[WiFiManager] Clearing saved Wi-Fi credentials and rebooting...");
  WiFiManager wm;
  wm.resetSettings();
  delay(500);
  ESP.restart();
}

// ============================================================================
// Web Service Handlers
// ============================================================================
String buildStatusJson() {
  String ip = isApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
  String json = "{";
  json += "\"camera_ready\":" + String(cameraReady ? "true" : "false") + ",";
  json += "\"resolution\":\"" + currentResName + "\",";
  json += "\"quality\":" + String(jpegQuality) + ",";
  json += "\"flash_pwm\":" + String(flashPwmPercent) + ",";
  json += "\"status_led\":" + String(statusLedOn ? "true" : "false") + ",";
  json += "\"capture_count\":" + String(captureCount) + ",";
  json += "\"free_heap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"free_psram\":" + String(psramFound() ? ESP.getFreePsram() : 0) + ",";
  json += "\"wifi_mode\":\"" + String(isApMode ? "AP" : "STA") + "\",";
  json += "\"ip\":\"" + ip + "\",";
  json += "\"uptime_sec\":" + String(millis() / 1000);
  json += "}";
  return json;
}

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleStatus() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", buildStatusJson());
}

void handleConfig() {
  if (server.hasArg("res")) {
    applyResolutionByName(server.arg("res"));
  }
  if (server.hasArg("quality")) {
    int q = constrain(server.arg("quality").toInt(), 10, 40);
    sensor_t* s = esp_camera_sensor_get();
    if (s) {
      s->set_quality(s, q);
      jpegQuality = q;
    }
  }
  if (server.hasArg("flash_pwm")) {
    setFlashPwm(server.arg("flash_pwm").toInt());
  }
  if (server.hasArg("status_led")) {
    setStatusLed(server.arg("status_led").toInt() != 0);
  }

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", buildStatusJson());
}

void handleWifiReset() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", "{\"status\":\"resetting_wifi\"}");
  delay(500);
  resetWifiAndRestart();
}

void handleCapture() {
  if (!cameraReady) {
    server.send(500, "text/plain", "Camera not initialized");
    return;
  }

  if (server.hasArg("res") && server.arg("res") != currentResName) {
    if (applyResolutionByName(server.arg("res"))) {
      camera_fb_t* discard = esp_camera_fb_get();
      if (discard) esp_camera_fb_return(discard);
    }
  }

  bool useFlash = server.hasArg("flash") && server.arg("flash") == "1";
  int  pwmPct   = server.hasArg("pwm") ? constrain(server.arg("pwm").toInt(), 0, 100) : captureFlashPct;

  int savedFlash = flashPwmPercent;
  if (useFlash && pwmPct > 0) {
    setFlashPwm(pwmPct);
    delay(150);
  }

  uint32_t startMs = millis();
  camera_fb_t* fb = esp_camera_fb_get();
  uint32_t elapsedMs = millis() - startMs;

  if (useFlash) {
    setFlashPwm(savedFlash);
  }

  if (!fb) {
    server.send(500, "text/plain", "Camera capture failed");
    return;
  }

  captureCount++;
  String resLabel = String(fb->width) + "x" + String(fb->height);

  Serial.printf("[WebCapture #%lu] %s | %s | %u bytes (%.2f KB) | %lu ms\n",
                (unsigned long)captureCount,
                useFlash ? "FLASH" : "NO-FLASH",
                resLabel.c_str(),
                (unsigned int)fb->len,
                fb->len / 1024.0f,
                (unsigned long)elapsedMs);

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server.sendHeader("X-Capture-Time-Ms", String(elapsedMs));
  server.sendHeader("X-Image-Size", String(fb->len));
  server.sendHeader("X-Resolution", resLabel);
  server.setContentLength(fb->len);
  server.send(200, "image/jpeg", "");
  server.client().write(fb->buf, fb->len);

  esp_camera_fb_return(fb);
}

void handleSerialCommand() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();

  if (cmd.equalsIgnoreCase("i")) {
    String ip = isApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    Serial.printf("[Info] Mode: %s | URL: http://%s | Free PSRAM: %u bytes\n",
                  isApMode ? "AP" : "STA", ip.c_str(),
                  psramFound() ? ESP.getFreePsram() : 0);
  } else if (cmd.equalsIgnoreCase("r")) {
    resetWifiAndRestart();
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("\n==========================================");
  Serial.println("  ESP32-CAM Lab 04 : WebService + WiFiMgr ");
  Serial.println("==========================================");

  pinMode(STATUS_LED_PIN, OUTPUT);
  setStatusLed(false);

  ledcAttach(FLASH_LED_PIN, FLASH_PWM_FREQ, FLASH_PWM_RES);
  setFlashPwm(0);

  // 1. เชื่อมต่อ Wi-Fi ผ่าน WiFiManager ก่อน (ลดไฟกระชากพร้อมกล้อง และปิด Port 80 ของ WiFiManager ก่อนเปิด WebServer หลัก)
  initWiFiWithManager();

  // 2. เริ่มต้นใช้งานกล้อง OV2640
  cameraReady = initCamera();
  if (cameraReady) {
    Serial.println("[Init] OV2640 Camera READY!");
  }

  // 3. เปิด Web Service หลักบน Port 80
  server.on("/", HTTP_GET, handleRoot);
  server.on("/capture", HTTP_GET, handleCapture);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/config", HTTP_GET, handleConfig);
  server.on("/api/wifi-reset", HTTP_GET, handleWifiReset);
  server.begin();
  Serial.println("[HTTP] Web Service started on port 80");
  Serial.println("[Tip] พิมพ์ 'i' ดู IP | พิมพ์ 'r' เพื่อล้างค่า Wi-Fi และเปิด WiFiManager ใหม่");
}

void loop() {
  server.handleClient();
  handleSerialCommand();
}
