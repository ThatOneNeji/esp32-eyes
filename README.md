# esp32-eyes

Emotive animated eyes on an OLED display, as inspired by Anki Cozmo etc.

Inspired by the expressive eye animations of the Anki "Cozmo" robot, this Arduino/ESP8266/ESP32 library displays a set of animated eyes on a small 128x64 OLED screen.

![anki-cozmo-faces-3](https://github.com/playfultechnology/esp32-eyes/blob/main/doc/anki-cozmo-faces-3-1024x576.jpg)

Unlike some libraries which display a set of pre-rendered bitmap images for each frame of animation, this library draws each frame dynamically from a programmatic set of parameters.

Heavily based on the [ESP32 Faces](https://github.com/luisllamasbinaburo/ESP32_Faces/) this library, although with significant adjustments:

- OLED [u8g2](https://github.com/olikraus/u8g2) rather than [eSPI TFT](https://github.com/Bodmer/TFT_eSPI)
- Horizontal rather than vertical alignment
- Mirrored left/right eye animations
- Automatic or manual blink and look direction

## Hardware Used (this fork)

This fork has been ported from the original monochrome OLED setup to a colour TFT:

- [DFRobot FireBeetle 2 ESP32-C5 IoT Development Board](https://www.dfrobot.com/)
- 2.25" 76x284 ST7789 SPI TFT LCD module

No input controls are needed: the eyes look around, blink and change emotion on their own.

### Wiring

| TFT pin | FireBeetle 2 ESP32-C5 |
|---------|-----------------------|
| GND     | GND                   |
| VCC     | 3V3                   |
| SCL     | GPIO 23 (SCK)         |
| SDA     | GPIO 24 (MOSI)        |
| RES     | GPIO 5                |
| DC      | GPIO 6                |
| CS      | GPIO 8                |
| BLK     | GPIO 4                |

All display settings live in `include/DisplayConfig.h`: pins, panel size, rotation, colours and SPI speed. If the picture is wrong:

- **Image shifted, or a noisy strip along one edge:** adjust `TFT_COL_OFFSET` / `TFT_ROW_OFFSET` (default 82 / 18).
- **Colours inverted (e.g. white background, yellow instead of blue):** flip `TFT_IPS` (`false` is correct for the panel this fork was tested with).
- **Upside down:** set `TFT_ROTATION` to `3`.
- **Blank screen with the backlight on:** check the wiring, or lower `TFT_SPI_SPEED`.

### Original project hardware

The upstream project used an ESP32 with a built-in 128x64 SSD1306 OLED (via U8g2), 3 potentiometers and a joystick:

- ESP32 with built-in OLED - https://www.aliexpress.com/item/4000065217965.html
- 3x linear potentiometers - https://www.aliexpress.com/item/1005005859787527.html
- Joystick module - https://www.aliexpress.com/item/32901984938.html

![Schematic ESP32](https://github.com/playfultechnology/esp32-eyes/blob/main/doc/Schematic_ESP32-OLED-Eyes.png)

## Building with PlatformIO

This fork is set up as a [PlatformIO](https://platformio.org/) project rather than an Arduino IDE sketch.

```text
platformio.ini   # Board, framework and library dependencies
src/             # main.cpp (formerly esp32-eyes.ino) and the library .cpp files
include/         # Header files (.h / .hpp); display settings in DisplayConfig.h,
                 # Wi-Fi credentials in secrets.h (not in git, see below)
tools/           # Helper scripts (UM34C power logger)
doc/             # Images and schematic
```

The ESP32-C5 needs Arduino-ESP32 core 3.3 or newer, which the official PlatformIO `espressif32` platform doesn't provide. `platformio.ini` therefore uses the community [pioarduino](https://github.com/pioarduino/platform-espressif32) platform with the `esp32-c5-devkitc-1` board definition. The display is driven by [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX). The platform and libraries are downloaded automatically on the first build.

The project uses the `min_spiffs.csv` partition layout: two 1.875 MB firmware slots, one for the running firmware and one for over-the-air updates, in place of the default 1.25 MB slots, which the Wi-Fi stack no longer fits in.

Each frame is drawn into a full-screen off-screen buffer (about 43 KB) and sent to the display in one transfer, which avoids flicker.

Build, flash and monitor from the command line:

```bash
pio run                  # Build
pio run -t upload        # Build and flash
pio device monitor       # Serial monitor (115200 baud, over the USB-C port)
```

Or open the folder in VS Code with the PlatformIO extension and use its toolbar buttons.

## Wi-Fi, OTA Updates and Web View

When given Wi-Fi credentials, the board joins your network in the background (the eyes start straight away and it reconnects by itself if the network drops) and then offers:

- **Over-the-air (OTA) updates:** flash new firmware over Wi-Fi, protected by a password. The screen shows a progress bar during the update.
- **Web view:** `http://esp32-eyes.local/` shows a live copy of the screen in your browser. The board sends the screen over a WebSocket at 10 fps, 1 bit per pixel (about 2.7 KB per frame), and only while a page is open.

### Setup

1. Copy `include/secrets.example.h` to `include/secrets.h` and fill in your Wi-Fi network name, Wi-Fi password and an OTA password of your choice. `secrets.h` is ignored by git, so your credentials stay on your machine. Without it, the project still builds (with a warning) and the eyes run offline.
2. Flash once over USB: `pio run -t upload`. This first flash must be over USB because the flash layout changed, and OTA can't change it.
3. Watch the serial monitor (`pio device monitor`) for `Wi-Fi: connected, IP ...`.

### Updating over Wi-Fi

The `firebeetle2_esp32c5_ota` environment uploads to `esp32-eyes.local`. Pass the OTA password from `secrets.h` in an environment variable:

```bash
ESP32_EYES_OTA_PASSWORD='your-ota-password' pio run -e firebeetle2_esp32c5_ota -t upload
```

A plain `pio run -t upload` still uses USB. If `.local` names don't resolve on your network, use the board's IP address: set `upload_port` in the OTA environment, and open `http://<ip>/` for the web view. To change the name, set `DEVICE_HOSTNAME` in `secrets.h` and `upload_port` in `platformio.ini`.

## Power Consumption

Measured with a UM34C USB power meter at the board's USB-C input (~5.2 V), with the eyes animating normally. Runtime estimates assume a 1200 mAh LiPo with 80% of its rated capacity usable, and roughly the same current drawn from the battery as from USB.

| Setting | Frame rate | Current | Est. runtime |
| --------------------------------------------------- | ------------ | ------------- | -------------- |
| Unlimited fps, 240 MHz CPU, full backlight | ~55 fps | 70.5 mA | ~13.6 h |
| 30 fps cap | 30 fps | 66.8 mA | ~14.4 h |
| 30 fps cap + 80 MHz CPU | 30 fps | 61.1 mA | ~15.7 h |
| 30 fps cap + 80 MHz CPU + backlight 128/255 | 30 fps | **42.9 mA** | **~22 h** |

These measurements were taken without Wi-Fi. Wi-Fi (enabled when `include/secrets.h` exists) will add to the draw, and more while the web view is open; this hasn't been measured yet.

The defaults in `include/DisplayConfig.h` are a 30 fps cap, backlight 128/255 and a **160 MHz** CPU rather than 80 MHz (see below), which should land a few mA above the last row (not yet measured). To tune them, change:

- **`TARGET_FPS`:** maximum frame rate (0 = unlimited). Animations are timed by the clock, so a lower rate only makes motion less smooth, not slower.
- **`CPU_FREQ_MHZ`:** CPU clock (240, 160 or 80; 0 = default 240). The face holds 30 fps even at 80 MHz, but **avoid 80 MHz**: while an 80 MHz app is running, `pio run -t upload` can't reset the board into download mode, and every upload needs the manual BOOT + RST sequence. At 160 and 240 MHz uploads work normally (an occasional "Write timeout" error goes away if you run the upload again).
- **`TFT_BRIGHTNESS`:** backlight level 0–255 (PWM on the BLK pin). This is the biggest power saving.
- **`REPORT_FPS`:** set to 1 to print the actual frame rate to the serial monitor every 5 seconds.

### Measuring it yourself

`tools/um34c_logger.py` reads a UM34C meter over Bluetooth and prints voltage, current, power and a battery runtime estimate. It needs only Python 3 on Linux (no extra packages). Pair the meter first (`bluetoothctl pair <address>`, PIN 1234), then:

```bash
python3 tools/um34c_logger.py -a <meter address>                # run until Ctrl+C, then print a summary
python3 tools/um34c_logger.py -a <meter address> -d 300 -o run.csv  # 5 minutes, also save a CSV
python3 tools/um34c_logger.py --help                            # battery size, interval and other options
```

The meter reports about once per second in 1 mA steps, so it shows the average draw but misses short spikes (for example from Wi-Fi, if you add it).

## Software Component Structure

- *Face* is the core object, consisting of left and right eye components, behaviour, expression, a look assistant, and a blink assistant. The outputs of these components are chained together to create the display on each frame:

- The Face *Behaviour* contains an array of weighted *Emotions*. There are currently 18 emotions, as defined in the enum in FaceEmotions.hpp.
Each emotion can have an individual weight assigned to it, as follows:

```cpp
face->Behavior.SetEmotion(eEmotions::Glee, 1.0);
face->Behavior.SetEmotion(eEmotions::Anger, 0.5);
```

If `face->RandomBehavior = true;` (which is the default), then Face will use a roulette-wheel selection to randomly assign a new emotion based on their relative weights.
The frequency with which the current emotion is re-evaluated is determined by the value passed to `face->Behaviour.Timer.SetIntervalMillis();` , although note that this does not always result in a change, since the same emotion may be selected as is currently active.
If no weights have been assigned to any emotion, the face will default to "normal" emotion.

Note that emotions are *not* blended together - the face only ever expresses one emotion at a time. The "weight" assigned to each emotion does not specify how they are composited together, but rather it states the relative probability with which any given emotion will be selected.

- *Expression* handles transitions of the eyes to a selected emotion. Each emotion has a preset configuration that defines the eye height, slope, radius, and offset for each emotion (defined in `EyePresets.h`), and these are assigned by the corresponding `GoTo_Emotion()` function.

- The Blink assistant handles blinking. If `face->RandomBlink = true;` (the default), the eyes will automatically blink, with a frequency determined by the value passed to `face->Blink.Timer.SetIntervalMillis();`
The eyes may be blinked manually by calling `face->DoBlink();`

- The Look assistant handles the global position of the eyes around the screen. If `face->RandomLook = true;` (the default), the eyes will randomly move around the screen, with a frequency determined by the value passed to `face->Look.Timer.SetIntervalMillis();`
The eyes may be set to look at any position by calling `face->Look.LookAt(x, y);` (where x and y range from -1.0 - 1.0)

- Each eye is responsible for managing their own drawing operations to the display [EyeDrawer.cpp](src/EyeDrawer.cpp)
