#ifndef SECRETS_h
#define SECRETS_h

// Copy this file to include/secrets.h and fill in your values.
// secrets.h is ignored by git, so your credentials stay on your machine.

#define WIFI_SSID     "your-network-name"
#define WIFI_PASSWORD "your-wifi-password"

// Password for over-the-air updates. Set the same value in the
// ESP32_EYES_OTA_PASSWORD environment variable before running an OTA upload.
#define OTA_PASSWORD  "change-me"

// Network name: OTA and the web view are reachable at http://<hostname>.local/
#define DEVICE_HOSTNAME "esp32-eyes"

#endif
