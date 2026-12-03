#ifndef COMMON_h
#define COMMON_h

#include <Arduino_GFX_Library.h>
#include "DisplayConfig.h"

// Off-screen framebuffer the face is drawn into; flush() sends it to the TFT
extern Arduino_Canvas *gfx;

#endif
