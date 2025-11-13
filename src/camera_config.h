#ifndef CAMERA_CONFIG_H
#define CAMERA_CONFIG_H

#include "esp_camera.h"

// ====== Camera Pin Configuration ======
void setupCameraConfig(camera_config_t &config) {
  // --- Pin assignments ---
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = 11;
  config.pin_d1       = 9;
  config.pin_d2       = 8;
  config.pin_d3       = 10;
  config.pin_d4       = 12;
  config.pin_d5       = 18;
  config.pin_d6       = 17;
  config.pin_d7       = 16;
  config.pin_xclk     = 15;
  config.pin_pclk     = 13;
  config.pin_vsync    = 6;
  config.pin_href     = 7;
  config.pin_sccb_sda = 4;
  config.pin_sccb_scl = 5;
  config.pin_pwdn     = -1;
  config.pin_reset    = -1;

  // --- Camera settings ---
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = FRAMESIZE_240X240;  // 240x240 resolution
  config.jpeg_quality = 12;
  config.fb_count     = 2;  // เพิ่มเป็น 2 buffers สำหรับ smooth streaming
  config.fb_location  = CAMERA_FB_IN_PSRAM;  // บังคับใช้ PSRAM สำหรับ frame buffer
  config.grab_mode    = CAMERA_GRAB_LATEST;  // ใช้ frame ล่าสุดเสมอ
}

#endif // CAMERA_CONFIG_H
