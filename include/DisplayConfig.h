#ifndef DISPLAY_CONFIG_h
#define DISPLAY_CONFIG_h

// Hardware: DFRobot FireBeetle 2 ESP32-C5 + 2.25" 76x284 ST7789 SPI TFT

// TFT pins (display label in comment)
#define TFT_SCK   23  // SCL
#define TFT_MOSI  24  // SDA
#define TFT_CS     8  // CS
#define TFT_DC     6  // DC
#define TFT_RST    5  // RES
#define TFT_BLK    4  // BLK (backlight)

// Native panel size (portrait) and its offset inside the ST7789's 240x320 RAM.
// If the image is shifted or has a garbage strip along one edge, adjust the offsets.
#define TFT_NATIVE_WIDTH   76
#define TFT_NATIVE_HEIGHT 284
#define TFT_COL_OFFSET     82
#define TFT_ROW_OFFSET     18

// 0 = portrait, 1 = landscape, 2 = portrait flipped, 3 = landscape flipped
#define TFT_ROTATION 1
// Most of these panels are IPS and need colour inversion; set to false if colours look inverted
#define TFT_IPS true
#define TFT_SPI_SPEED 40000000

// Size after rotation (what the face is drawn on)
#if (TFT_ROTATION % 2)
  #define SCREEN_WIDTH  TFT_NATIVE_HEIGHT
  #define SCREEN_HEIGHT TFT_NATIVE_WIDTH
#else
  #define SCREEN_WIDTH  TFT_NATIVE_WIDTH
  #define SCREEN_HEIGHT TFT_NATIVE_HEIGHT
#endif

// RGB565 colours
#define EYE_COLOR 0xFFFF  // white
#define BG_COLOR  0x0000  // black

#endif
