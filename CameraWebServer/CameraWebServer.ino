#include "esp_camera.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include "board_config.h"

// ===========================
// WiFi credentials
// ===========================
const char *ssid = "YOUR_WIFI_NAME";      // 🔹 Your WiFi SSID
const char *password = "YOUR_WIFI_PASSWORD"; // 🔹 Your WiFi password

// ===========================
// Laptop server info
// ===========================
const char* SERVER_IP = "192.168.0.104";  // 🔹 Replace with your laptop IP
const int SERVER_PORT = 5000;              // 🔹 Flask server port

// ===========================
// Button pin
// ===========================
#define BUTTON_PIN 13  // Using GPIO13 for push button
bool captureRequested = false;

// ===========================
void startCameraServer();
void setupLedFlash();

void IRAM_ATTR handleButtonPress() {
  captureRequested = true;  // Set flag when button is pressed
}

// ===========================
// Send HTTP GET to laptop
// =========================== 
void sendTriggerToLaptop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ WiFi not connected, cannot send trigger");
    return;
  }

  String url = String("http://") + SERVER_IP + ":" + SERVER_PORT + "/trigger";
  HTTPClient http;
  http.begin(url);
  int httpCode = http.GET();
  Serial.printf("HTTP GET sent, response code=%d\n", httpCode);
  http.end();
}

// ===========================
void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();

  // Camera Configuration
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.frame_size = FRAMESIZE_QVGA;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 12;
  config.fb_count = 1;

  // Init camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }

  // Setup button
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), handleButtonPress, FALLING);

  // WiFi connection
  WiFi.begin(ssid, password);
  WiFi.setSleep(false);
  Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected ✅");

  startCameraServer();
  Serial.print("Camera Ready! Use: http://");
  Serial.println(WiFi.localIP());
}

// ===========================================================
// Main loop: check for button press & capture image
// ===========================================================
void loop() {
  if (captureRequested) {
    captureRequested = false;  // reset flag
    Serial.println("📸 Button pressed! Capturing image...");

    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("❌ Camera capture failed");
      return;
    }

    // Confirm capture
    Serial.printf("✅ Image captured! Size: %d bytes\n", fb->len);

    // Send trigger to laptop
    sendTriggerToLaptop();

    // Free the frame buffer
    esp_camera_fb_return(fb);
  }

  delay(100);
}
