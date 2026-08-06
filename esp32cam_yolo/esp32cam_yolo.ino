#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include "esp_camera.h"

// ── WiFi credentials ────────────────────────────────────────────────────
const char* ssid       = "Hridi";
const char* password   = "hridi2004";

// ── Your PC's local IP address running the Flask server (see server.py) ──
// Find it with `ipconfig` (Windows) or `ifconfig`/`ip a` (Linux/Mac)
const char* serverIP    = "10.88.250.155";   // <-- change to your PC's IP
const int   serverPort  = 5000;
const char* serverPath  = "/detect";
const char* previewPath = "/preview";

#define TRIGGER_BTN 12
unsigned long lastTriggerTime = 0;
const unsigned long debounceDelay = 500;

// ── Live preview settings (fast, no YOLO — just for aiming the camera) ───
unsigned long lastPreviewTime = 0;
const unsigned long previewInterval = 700;  // send a preview frame every 0.7s

#define PWDN_GPIO_NUM   32
#define RESET_GPIO_NUM  -1
#define XCLK_GPIO_NUM    0
#define SIOD_GPIO_NUM   26
#define SIOC_GPIO_NUM   27
#define Y9_GPIO_NUM     35
#define Y8_GPIO_NUM     34
#define Y7_GPIO_NUM     39
#define Y6_GPIO_NUM     36
#define Y5_GPIO_NUM     21
#define Y4_GPIO_NUM     19
#define Y3_GPIO_NUM     18
#define Y2_GPIO_NUM      5
#define VSYNC_GPIO_NUM  25
#define HREF_GPIO_NUM   23
#define PCLK_GPIO_NUM   22

WiFiClient client;

void initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM; config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM; config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM; config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM; config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = FRAMESIZE_VGA;
  config.jpeg_quality = 12;   // slightly lower quality = faster preview uploads
  config.fb_count     = 1;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x\n", err);
    return;
  }

  sensor_t* s = esp_camera_sensor_get();
  s->set_brightness(s, 1);
  s->set_contrast(s, 1);
  s->set_saturation(s, 0);
  s->set_whitebal(s, 1);
  s->set_exposure_ctrl(s, 1);
  s->set_gain_ctrl(s, 1);
  Serial.println("Camera initialized.");
}

// ── Shared HTTP multipart POST helper ─────────────────────────────────────
bool postImage(const char* path, camera_fb_t* fb, bool waitForResponse, String* outResponse) {
  if (!client.connect(serverIP, serverPort)) {
    Serial.println("Connection to server failed");
    return false;
  }

  String boundary = "----ESP32Boundary";
  String head = "--" + boundary + "\r\n"
                "Content-Disposition: form-data; name=\"imageFile\"; filename=\"photo.jpg\"\r\n"
                "Content-Type: image/jpeg\r\n\r\n";
  String tail = "\r\n--" + boundary + "--\r\n";

  int contentLen = head.length() + fb->len + tail.length();

  client.println("POST " + String(path) + " HTTP/1.1");
  client.println("Host: " + String(serverIP));
  client.println("Content-Type: multipart/form-data; boundary=" + boundary);
  client.println("Content-Length: " + String(contentLen));
  client.println("Connection: close");
  client.println();
  client.print(head);
  client.write(fb->buf, fb->len);
  client.print(tail);

  if (waitForResponse) {
    unsigned long timeout = millis();
    while (client.available() == 0) {
      if (millis() - timeout > 15000) {
        Serial.println("Timeout waiting for server response");
        client.stop();
        return false;
      }
      delay(10);
    }

    String response = "";
    while (client.available()) {
      response += (char)client.read();
    }
    client.stop();

    int jsonStart = response.indexOf("\r\n\r\n");
    if (outResponse) {
      *outResponse = (jsonStart != -1) ? response.substring(jsonStart + 4) : response;
    }
  } else {
    // Preview: don't block waiting for a reply, just drain briefly and close.
    unsigned long t = millis();
    while (client.connected() && millis() - t < 1500) {
      while (client.available()) client.read();
    }
    client.stop();
  }

  return true;
}

// ── Full-quality capture + detection (triggered by button) ───────────────
void sendImageToServer(camera_fb_t* fb) {
  String result;
  if (postImage(serverPath, fb, true, &result)) {
    Serial.println("Server response: " + result);
  }
}

// ── Fast low-overhead preview frame (no YOLO run on this on the server) ───
void sendPreviewToServer(camera_fb_t* fb) {
  postImage(previewPath, fb, false, nullptr);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIGGER_BTN, INPUT_PULLUP);
  initCamera();

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected: " + WiFi.localIP().toString());
  Serial.println("Sending images to: http://" + String(serverIP) + ":" + String(serverPort) + serverPath);
  Serial.println("Live preview at:   http://" + String(serverIP) + ":" + String(serverPort) + previewPath);
}

void loop() {
  unsigned long currentTime = millis();

  // ── 1) Continuous live preview (fast, helps you aim the camera) ────────
  if (currentTime - lastPreviewTime > previewInterval) {
    lastPreviewTime = currentTime;

    camera_fb_t* pfb = esp_camera_fb_get();
    if (pfb) {
      sendPreviewToServer(pfb);
      esp_camera_fb_return(pfb);
    }
  }

  // ── 2) Button-triggered full detection (unchanged behaviour) ───────────
  if (digitalRead(TRIGGER_BTN) == LOW) {
    if (currentTime - lastTriggerTime > debounceDelay) {
      lastTriggerTime = currentTime;
      Serial.println("Button pressed! Capturing image...");

      camera_fb_t* fb = esp_camera_fb_get();
      esp_camera_fb_return(fb);
      delay(200);

      fb = esp_camera_fb_get();
      if (!fb) {
        Serial.println("Camera capture failed");
        return;
      }

      Serial.println("Sending to local YOLO server...");
      sendImageToServer(fb);
      esp_camera_fb_return(fb);
    }
  }
}
