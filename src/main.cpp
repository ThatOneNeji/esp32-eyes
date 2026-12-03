/***************************************************
 * ESP32-Eyes, Copyright (c) 2023 Alastair Aitchison, Playful Technology
 * Based on previous work by Luis Llamas (www.luisllamas.es)
 *
 * Fork setup: DFRobot FireBeetle 2 ESP32-C5 + 2.25" 76x284 ST7789 SPI TFT.
 * No input controls: the eyes look around, blink and change emotion on their own.
 * Display pins and colours are in include/DisplayConfig.h.
 ****************************************************/

#include <Arduino.h>
// Defines all face functionality
#include "Face.h"

// GLOBALS
Face *face;

void setup(void) {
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
}

void loop() {
  // Update the face!
  face->Update();
}
