#include "camera_server.h"
#include "esp_camera.h"
#include <Arduino.h>

httpd_handle_t stream_httpd = NULL;

// === Stream handler ===
static esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t *fb = NULL;
  esp_err_t res = ESP_OK;
  char part_buf[64];

  // FPS counters แยกส่วน
  static unsigned long _last_fps_ms = 0;
  static int _capture_count = 0;     // นับ capture frames
  static int _network_count = 0;     // นับ network frames ที่ส่งสำเร็จ
  
  // Timing variables
  unsigned long capture_time_sum = 0;
  unsigned long network_time_sum = 0;

  static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=frame";
  static const char* _STREAM_BOUNDARY = "\r\n--frame\r\n";
  static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

  res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
  if (res != ESP_OK) return res;

  while (true) {
    // === วัด Camera Capture FPS ===
    unsigned long capture_start = millis();
    fb = esp_camera_fb_get();
    unsigned long capture_end = millis();
    
    if (!fb) {
      Serial.println("❌ Camera capture failed");
      res = ESP_FAIL;
    } else {
      _capture_count++;
      capture_time_sum += (capture_end - capture_start);
      
      // === วัด Network Transmission FPS ===
      unsigned long network_start = millis();
      size_t hlen = snprintf(part_buf, 64, _STREAM_PART, fb->len);
      httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
      httpd_resp_send_chunk(req, part_buf, hlen);
      httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
      unsigned long network_end = millis();
      
      esp_camera_fb_return(fb);
      
      _network_count++;
      network_time_sum += (network_end - network_start);
      
      // Print FPS ทุก 1 วินาที
      if (millis() - _last_fps_ms >= 1000) {
        Serial.println("========== FPS Report ==========");
        Serial.printf("📷 Camera Capture FPS: %d (avg: %lu ms/frame)\n", 
                      _capture_count, 
                      _capture_count > 0 ? capture_time_sum / _capture_count : 0);
        Serial.printf("📡 Network Stream FPS: %d (avg: %lu ms/frame)\n", 
                      _network_count,
                      _network_count > 0 ? network_time_sum / _network_count : 0);
        Serial.printf("🎯 Total FPS (end-to-end): %d\n", _network_count);
        Serial.println("================================");
        
        // Reset counters
        _capture_count = 0;
        _network_count = 0;
        capture_time_sum = 0;
        network_time_sum = 0;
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
