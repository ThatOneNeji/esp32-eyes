/***************************************************
 * Wi-Fi, over-the-air (OTA) updates and a web page that mirrors the TFT.
 *
 * Settings: include/secrets.h (copy include/secrets.example.h). Without it,
 * NetworkBegin()/NetworkLoop() do nothing and the eyes run offline.
 ****************************************************/

#include <Arduino.h>
#include "EyesNetwork.h"
#include "Common.h"

#if __has_include("secrets.h")
  #include "secrets.h"
  #define NETWORK_ENABLED 1
#else
  #warning "include/secrets.h not found: Wi-Fi, OTA and the web view are disabled. Copy include/secrets.example.h to include/secrets.h."
  #define NETWORK_ENABLED 0
#endif

#if NETWORK_ENABLED

#include <WiFi.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <ESPAsyncWebServer.h>
#include "WebPage.h"

#ifndef DEVICE_HOSTNAME
  #define DEVICE_HOSTNAME "esp32-eyes"
#endif
// Frames per second sent to open web pages
#ifndef WEB_FPS
  #define WEB_FPS 10
#endif

static AsyncWebServer server(80);
static AsyncWebSocket ws("/ws");
static bool servicesStarted = false;
// Screen packed to 1 bit per pixel (eye / background): ~2.7 KB per frame
static uint8_t frameBits[(SCREEN_WIDTH * SCREEN_HEIGHT + 7) / 8];

static String rgb565ToHex(uint16_t c) {
  char buf[8];
  snprintf(buf, sizeof buf, "#%02x%02x%02x",
           ((c >> 11) & 0x1F) * 255 / 31, ((c >> 5) & 0x3F) * 255 / 63, (c & 0x1F) * 255 / 31);
  return String(buf);
}

// Sent to each page when it connects so it knows the size and colours
static String screenInfoJson() {
  return String("{\"w\":") + SCREEN_WIDTH + ",\"h\":" + SCREEN_HEIGHT +
         ",\"fg\":\"" + rgb565ToHex(EYE_COLOR) + "\",\"bg\":\"" + rgb565ToHex(BG_COLOR) + "\"}";
}

static void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type,
                      void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    client->text(screenInfoJson());
  }
}

// Full-screen message with an optional progress bar (used during OTA)
static void drawStatus(const char *text, int percent) {
  gfx->fillScreen(BG_COLOR);
  gfx->setTextColor(EYE_COLOR);
  gfx->setTextSize(2);
  gfx->setCursor(10, 14);
  gfx->print(text);
  if (percent >= 0) {
    const int x = 10, y = 46, w = SCREEN_WIDTH - 20, h = 16;
    gfx->drawRect(x, y, w, h, EYE_COLOR);
    gfx->fillRect(x + 2, y + 2, (w - 4) * percent / 100, h - 4, EYE_COLOR);
  }
  gfx->flush();
}

static void startOta() {
  ArduinoOTA.setHostname(DEVICE_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    Serial.println("OTA: update started");
    ws.closeAll();
    drawStatus("Updating...", 0);
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    static int lastPercent = -1;
    int percent = total ? (int)((uint64_t)done * 100 / total) : 0;
    if (percent != lastPercent) {
      lastPercent = percent;
      drawStatus("Updating...", percent);
    }
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("OTA: done, restarting");
    drawStatus("Restarting...", 100);
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("OTA: error %u\n", error);
    drawStatus("Update failed", -1);
    delay(2000);  // leave the message up briefly; the face redraws afterwards
  });
  ArduinoOTA.begin();  // also starts mDNS as <hostname>.local
}

static void startWebServer() {
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", WEB_PAGE);
  });
  server.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/plain", "Not found");
  });
  server.begin();
  MDNS.addService("http", "tcp", 80);
}

// Send the current frame to every open page, at most WEB_FPS times a second
static void streamFrame() {
  static uint32_t lastFrame = 0;
  // A few ms of slack so a frame due "just after" a face redraw isn't pushed to the
  // next redraw (at 30 fps redraws, 10 fps would otherwise come out as ~7.5)
  if (ws.count() == 0 || millis() - lastFrame < 1000 / WEB_FPS - 5) return;
  // Skip a frame rather than queue up data for a slow client
  if (!ws.availableForWriteAll()) return;
  lastFrame = millis();

  const uint16_t *fb = gfx->getFramebuffer();
  memset(frameBits, 0, sizeof frameBits);
  for (uint32_t i = 0; i < (uint32_t)SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
    if (fb[i] != BG_COLOR) frameBits[i >> 3] |= 0x80 >> (i & 7);
  }
  ws.binaryAll(frameBits, sizeof frameBits);
}

void NetworkBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(DEVICE_HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("Wi-Fi: connecting to \"%s\"\n", WIFI_SSID);
}

void NetworkLoop() {
  static bool wasConnected = false;
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected != wasConnected) {
    wasConnected = connected;
    if (connected) {
      Serial.printf("Wi-Fi: connected, IP %s, http://%s.local/\n",
                    WiFi.localIP().toString().c_str(), DEVICE_HOSTNAME);
    } else {
      Serial.println("Wi-Fi: disconnected, retrying");
    }
  }
  if (!connected) return;

  // OTA and the web server are started once, on the first connection
  if (!servicesStarted) {
    startOta();
    startWebServer();
    servicesStarted = true;
  }

  ArduinoOTA.handle();

  static uint32_t lastCleanup = 0;
  if (millis() - lastCleanup > 1000) {
    lastCleanup = millis();
    ws.cleanupClients();
  }
  streamFrame();
}

#else  // !NETWORK_ENABLED

void NetworkBegin() {
  Serial.println("Network disabled: include/secrets.h not found");
}
void NetworkLoop() {}

#endif
