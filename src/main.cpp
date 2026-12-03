/***************************************************
 * ESP32-Eyes, Copyright (c) 2023 Alastair Aitchison, Playful Technology
 * Based on previous work by Luis Llamas (www.luisllamas.es)
 *
 * Fork setup: DFRobot FireBeetle 2 ESP32-C5 + 2.25" 76x284 ST7789 SPI TFT.
 * No input controls: the eyes look around, blink and change emotion on their own.
 * Optional Wi-Fi, OTA updates and web view: see include/secrets.example.h.
 * Display pins and colours are in include/DisplayConfig.h.
 ****************************************************/

#include <Arduino.h>
// Defines all face functionality
#include "Face.h"
// Wi-Fi, OTA updates and web view (settings in include/secrets.h)
#include "EyesNetwork.h"

// GLOBALS
Face *face;

void setup(void) {
#if CPU_FREQ_MHZ > 0
  setCpuFrequencyMhz(CPU_FREQ_MHZ);
#endif
  Serial.begin(115200);
  Serial.println(__FILE__ " " __DATE__);

  // Create a new face sized to the (rotated) screen
  face = new Face(/* screenWidth = */ SCREEN_WIDTH, /* screenHeight = */ SCREEN_HEIGHT, /* eyeSize = */ 40);
  // Assign the current expression
  face->Expression.GoTo_Normal();

  // Relative chance of each emotion being picked when the behaviour timer fires
  face->Behavior.SetEmotion(eEmotions::Normal, 2.0);
  face->Behavior.SetEmotion(eEmotions::Happy, 1.0);
  face->Behavior.SetEmotion(eEmotions::Glee, 0.5);
  face->Behavior.SetEmotion(eEmotions::Surprised, 0.5);
  face->Behavior.SetEmotion(eEmotions::Skeptic, 0.5);
  face->Behavior.SetEmotion(eEmotions::Sleepy, 0.5);
  face->Behavior.SetEmotion(eEmotions::Sad, 0.3);
  face->Behavior.SetEmotion(eEmotions::Angry, 0.3);
  // Automatically switch between emotions (weighted random selection)
  face->RandomBehavior = true;

  // Automatically blink
  face->RandomBlink = true;
  face->Blink.Timer.SetIntervalMillis(4000);

  // Automatically choose a new random direction to look
  face->RandomLook = true;

  // Connect to Wi-Fi in the background; the eyes run while it connects
  NetworkBegin();
}

void loop() {
  static uint32_t lastFrame = 0;
#if TARGET_FPS > 0
  // Sleep until the next frame is due; the CPU idles during delay()
  const uint32_t framePeriod = 1000 / TARGET_FPS;
  uint32_t sinceLast = millis() - lastFrame;
  if (sinceLast < framePeriod) delay(framePeriod - sinceLast);
#endif
  lastFrame = millis();

  // Update the face!
  face->Update();
  // OTA requests and web view frames
  NetworkLoop();

#if REPORT_FPS
  static uint32_t frames = 0, windowStart = millis();
  frames++;
  if (millis() - windowStart >= 5000) {
    Serial.printf("fps: %.1f  cpu: %lu MHz\n", frames * 1000.0f / (millis() - windowStart), getCpuFrequencyMhz());
    frames = 0;
    windowStart = millis();
  }
#endif
}
