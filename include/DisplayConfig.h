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
#define TFT_IPS false
#define TFT_SPI_SPEED 40000000

// Size after rotation (what the face is drawn on)
#if (TFT_ROTATION % 2)
  #define SCREEN_WIDTH  TFT_NATIVE_HEIGHT
  #define SCREEN_HEIGHT TFT_NATIVE_WIDTH
#else
  #define SCREEN_WIDTH  TFT_NATIVE_WIDTH
  #define SCREEN_HEIGHT TFT_NATIVE_HEIGHT
#endif

// Power tuning
// Max frames per second (0 = redraw as fast as possible). Animations are time-based,
// so a lower rate only makes motion less smooth, not slower.
#define TARGET_FPS 30
// CPU clock in MHz (ESP32-C5: 240, 160, 80). 0 = leave at default (240).
// Avoid 80: while an 80 MHz app is running, `pio run -t upload` can't reset the board
// into download mode, so every upload needs BOOT + RST by hand. 160 still uploads normally.
#define CPU_FREQ_MHZ 160
// Backlight brightness 0-255 via PWM on TFT_BLK (255 = fully on)
#define TFT_BRIGHTNESS 128
// Print the actual frame rate to Serial every 5 seconds
#define REPORT_FPS 0

// RGB565 colours
#define EYE_COLOR 0x001F  // blue
#define BG_COLOR  0x0000  // black

#endif
