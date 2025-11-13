#include "esp_camera.h"
#include <WiFi.h>
#include "wifi_config.h"
#include "camera_config.h"
#include "camera_server.h"

// ====== สร้าง config กล้อง ======
camera_config_t camera_config;


void setup() {
  Serial.begin(115200);
  Serial.println("\n🚀 Booting ESP32-S3-CAM stream demo");

  // --- ตรวจสอบ PSRAM ---
  if (psramFound()) {
    Serial.println("✅ PSRAM detected");
    Serial.printf("📊 Total PSRAM: %u bytes\n", ESP.getPsramSize());
    Serial.printf("📊 Free PSRAM: %u bytes\n", ESP.getFreePsram());
  } else {
    Serial.println("⚠️ PSRAM not detected or not enabled");
  }

  // --- ตั้งค่ากล้อง ---
  setupCameraConfig(camera_config);

  // === เริ่มต้นกล้อง ===
  esp_err_t err = esp_camera_init(&camera_config);
  if (err != ESP_OK) {
    Serial.printf("❌ Camera init failed! Error 0x%x\n", err);
    return;
  }
  Serial.println("✅ Camera initialized");

  // === เชื่อมต่อ WiFi ===
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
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


void loop() {
  Serial.println("ping");
  delay(10000);
}
