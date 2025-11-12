#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"

// ====== ตั้งค่า Wi-Fi ======
const char* ssid = "OMGTHAILAND";
const char* password = "FvgvH,0u";

// ====== สร้าง config กล้อง ======
camera_config_t camera_config;

// Forward declaration so setup() can call startCameraServer() before it's defined
void startCameraServer();


void setup() {
  Serial.begin(115200);
  Serial.println("\n🚀 Booting ESP32-S3-CAM stream demo");

  // --- ตั้งค่าขา ---
  camera_config.ledc_channel = LEDC_CHANNEL_0;
  camera_config.ledc_timer   = LEDC_TIMER_0;
  camera_config.pin_d0       = 11;
  camera_config.pin_d1       = 9;
  camera_config.pin_d2       = 8;
  camera_config.pin_d3       = 10;
  camera_config.pin_d4       = 12;
  camera_config.pin_d5       = 18;
  camera_config.pin_d6       = 17;
  camera_config.pin_d7       = 16;
  camera_config.pin_xclk     = 15;
  camera_config.pin_pclk     = 13;
  camera_config.pin_vsync    = 6;
  camera_config.pin_href     = 7;
  camera_config.pin_sccb_sda = 4;
  camera_config.pin_sccb_scl = 5;
  camera_config.pin_pwdn     = -1;
  camera_config.pin_reset    = -1;

  // --- ตั้งค่ากล้อง ---
  camera_config.xclk_freq_hz = 20000000;
  camera_config.pixel_format = PIXFORMAT_JPEG;
  camera_config.frame_size   = FRAMESIZE_VGA;
  camera_config.jpeg_quality = 12;
  camera_config.fb_count     = 1;

  // === เริ่มต้นกล้อง ===
  esp_err_t err = esp_camera_init(&camera_config);
  if (err != ESP_OK) {
    Serial.printf("❌ Camera init failed! Error 0x%x\n", err);
    return;
  }
  Serial.println("✅ Camera initialized");

  // === เชื่อมต่อ WiFi ===
  WiFi.begin(ssid, password);
  Serial.print("🔌 Connecting Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Wi-Fi connected!");
  Serial.print("🌐 IP Address: ");
  Serial.println(WiFi.localIP());

  // === เริ่ม HTTP stream server ===
  startCameraServer();

  Serial.println("📷 Stream ready at:");
  Serial.print("👉 http://");
  Serial.println(WiFi.localIP());
}

httpd_handle_t stream_httpd = NULL;

// === handler สำหรับสตรีม ===
static esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t *fb = NULL;
  esp_err_t res = ESP_OK;
  char part_buf[64];

  // Simple per-connection FPS counter (printed to Serial once per second)
  static unsigned long _last_fps_ms = 0;
  static int _fps_count = 0;

  static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=frame";
  static const char* _STREAM_BOUNDARY = "\r\n--frame\r\n";
  static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

  res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
  if (res != ESP_OK) return res;

  while (true) {
    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("❌ Camera capture failed");
      res = ESP_FAIL;
    } else {
      size_t hlen = snprintf(part_buf, 64, _STREAM_PART, fb->len);
      httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
      httpd_resp_send_chunk(req, part_buf, hlen);
      httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
      esp_camera_fb_return(fb);
      // Count this frame for FPS measurement
      _fps_count++;
      if (millis() - _last_fps_ms >= 1000) {
        Serial.printf("📈 Stream FPS: %d\n", _fps_count);
        _fps_count = 0;
        _last_fps_ms = millis();
      }
    }
    if (res != ESP_OK) break;
  }
  return res;
}

void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;

  httpd_uri_t stream_uri = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = stream_handler,
    .user_ctx  = NULL
  };

  if (httpd_start(&stream_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(stream_httpd, &stream_uri);
  }

  Serial.println("📡 Camera stream server started");
}

void loop() {
  Serial.println("ping");
  delay(10000);
}
