#ifndef EYES_NETWORK_h
#define EYES_NETWORK_h

// Wi-Fi, over-the-air updates and the web view of the eyes.
// Credentials live in include/secrets.h (see secrets.example.h); without that
// file these functions do nothing and the eyes run offline.

// Start connecting to Wi-Fi (non-blocking: the eyes keep running while it connects)
void NetworkBegin();
// Call every loop: starts OTA and the web server once connected, handles OTA
// requests and streams frames to any open web pages
void NetworkLoop();

#endif
