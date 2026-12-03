# CLAUDE.md

Guide for anyone changing this project, human or AI. `README.md` is the user-facing documentation. This file covers how the code fits together, and the things that have already gone wrong once.

## What this is

Animated "Cozmo-style" eyes on a small colour TFT. Each frame is drawn from parameters, not from bitmaps. This is a fork of [playfultechnology/esp32-eyes](https://github.com/playfultechnology/esp32-eyes), converted to PlatformIO and ported to different hardware:

- **Board:** DFRobot FireBeetle 2 ESP32-C5 (ESP32-C5HF4, 4 MB flash, no PSRAM, native USB-Serial/JTAG on the USB-C port)
- **Display:** 2.25" 76x284 ST7789 SPI TFT, used in landscape (284x76)
- **Network (optional):** Wi-Fi, ArduinoOTA, and a web page that mirrors the screen

**Never push to or open PRs against the upstream repo.** `origin` is the fork (`ThatOneNeji/esp32-eyes`), and there is deliberately no `upstream` remote.

## Build and flash

```bash
pio run                                    # build (default env: firebeetle2_esp32c5, USB)
pio run -t upload                          # flash over USB
pio device monitor                         # serial, 115200 baud
ESP32_EYES_OTA_PASSWORD='...' pio run -e firebeetle2_esp32c5_ota -t upload   # flash over Wi-Fi
```

- The platform is the community **pioarduino** fork, set in `platformio.ini`. The official `espressif32` platform has no ESP32-C5 support. Board: `esp32-c5-devkitc-1` (Arduino-ESP32 core 4.x).
- `default_envs` is the USB env. Without it, `pio run -t upload` would try both envs.
- The partition layout is `min_spiffs.csv`: 2 x 1.875 MB app slots. The firmware with Wi-Fi is about 1.33 MB, which doesn't fit the default 1.25 MB slots. Changing the partition table requires a **USB** flash, because OTA can't change it.
- There are no unit tests. Check changes by building. If you touch `EyesNetwork.cpp`, build both **with** and **without** `include/secrets.h` (move it aside temporarily), because the two paths compile different code.

## Code layout

```text
src/main.cpp               setup()/loop(): face config, frame-rate cap, CPU clock, network hooks
include/DisplayConfig.h    ALL hardware/tuning settings: pins, panel size/offsets, rotation,
                           colours, SPI speed, TARGET_FPS, CPU_FREQ_MHZ, TFT_BRIGHTNESS, REPORT_FPS
include/Common.h           extern Arduino_Canvas *gfx  (the only drawing surface)
src/Face.cpp               creates the SPI bus, ST7789 and canvas; Face::Draw() clears, draws both eyes, flush()
include/EyeDrawer.h        eye-shape drawing (rects, triangles, ellipse corners) on gfx
src/EyesNetwork.cpp        Wi-Fi, ArduinoOTA, AsyncWebServer + WebSocket frame streaming
include/WebPage.h          the HTML/JS page served at /, as a raw string literal
include/secrets.example.h  template for include/secrets.h (git-ignored; Wi-Fi + OTA credentials)
tools/um34c_logger.py      UM34C USB power meter logger over Bluetooth (stdlib only)
```

The animation pipeline is the upstream code, which is largely unchanged:

- `Face` owns two `Eye`s plus `FaceBehavior` (weighted random emotion), `FaceExpression` (presets from `EyePresets.h`), `LookAssistant` and `BlinkAssistant`.
- Each `Eye` chains transition → transformation → variations → blink, and then calls `EyeDrawer::Draw`.
- All timing uses `millis()` (`AsyncTimer`), so animation speed doesn't depend on frame rate.

## Conventions and invariants

- **Draw only into `gfx` (the canvas), never straight to the TFT.** `Face::Draw()` sends the whole frame at once with `gfx->flush()`, which is what prevents flicker. The web view also reads `gfx->getFramebuffer()`, so anything drawn elsewhere won't appear there.
- **Colours:**
  - `EyeDrawer` still works in upstream's monochrome terms: `1` means eye and `0` means background. `ToColor()` maps these to `EYE_COLOR` / `BG_COLOR` (RGB565).
  - The web stream depends on this: any pixel `!= BG_COLOR` is sent as "on".
  - If you add more colours, the 1-bit web protocol (below) has to change too.
- **Zero-size primitives:** U8g2 drew nothing for zero width or height. Arduino_GFX may not, so `DrawHLine` and `FillRectangle` guard against them. Keep those guards.
- **Settings:** new tunables go in `DisplayConfig.h` as `#define`s with a comment. Network settings go in `secrets.h` / `secrets.example.h`. Defaults that aren't secret go behind `#ifndef` in `EyesNetwork.cpp` (for example `DEVICE_HOSTNAME`, `WEB_FPS`).
- **Don't name a header `Network.h`.** Arduino-ESP32 3.x+ ships one, and the two collide. That's why the files are called `EyesNetwork.*`.
- **Keep `NetworkLoop()` fast:** it runs once per frame from `loop()`. Never block in it.
- **Web stream protocol:**
  - On WebSocket connect, the board sends one text message: `{"w":284,"h":76,"fg":"#rrggbb","bg":"#rrggbb"}`.
  - After that it sends binary frames of `w*h` bits, row-major, most significant bit first. That's 2,698 bytes per frame.
  - Frames go out at up to `WEB_FPS` (10), only while a client is connected, and are skipped when the socket's send buffer is full.
  - The sender and `WebPage.h` must stay in sync.

## Hardware notes

The display was verified on the real panel, and the defaults are correct for it:

- **Wiring:** SCK 23, MOSI 24, CS 8, DC 6, RST 5, BLK 4. GPIO 25 is MISO and isn't used. These aren't ESP32-C5 strapping pins, so they don't interfere with booting or flashing.
- **`TFT_IPS false`:** with `true`, colours come out inverted (white background, yellow instead of blue).
- **Offsets 82/18:** the 76x284 panel sits at these offsets inside the ST7789's 240x320 RAM.
- **Backlight:** BLK is driven by PWM (`analogWrite`).
- **Battery sense:** DFRobot's wiki lists GPIO 1 as the battery-voltage pin, with an unknown divider. It's not used, and voltage detection was explicitly declined for now.
- **GPIO 0:** switches the 3V3_C power output, off by default.

## Flashing pitfalls (all hit in practice)

- **Keep `CPU_FREQ_MHZ` at 160 or 240, never 80.** While an 80 MHz app is running, esptool can't reset the C5 into download mode over USB-Serial/JTAG. The errors are `No serial data received` or `Failed to start stub flasher`, and every upload then needs the manual sequence below. At 160 and 240 MHz, automatic uploads work.
- **Manual download mode:** hold **BOOT** (GPIO 28), tap **RST**, release BOOT, then flash. After flashing this way, the board stays in the bootloader until you press **RST** again. While it's in the bootloader there's no serial output, and the current draw is about 52–55 mA.
- **An occasional `Write timeout` error** happens at both 160 and 240 MHz. Re-running the upload fixes it.
- **The serial port can come up as `/dev/ttyACM0` or `/dev/ttyACM1`.** The base env pins `upload_port = /dev/ttyACM0`, which the owner chose to keep. If uploads fail with "port not found", pass `--upload-port` or check `ls /dev/ttyACM*`.
- **Boot messages are usually missed** because the USB CDC port re-enumerates after reset. To check the board is up, use the network (`curl http://esp32-eyes.local/`) or set `REPORT_FPS 1`.

## Secrets and git

- `include/secrets.h` holds the real Wi-Fi and OTA credentials. **It must never be committed or printed.** If a script needs the OTA password, read it from `secrets.h` straight into `ESP32_EYES_OTA_PASSWORD`, without echoing it.
- The **PlatformIO VS Code extension rewrites the root `.gitignore`** and has twice dropped custom lines (`tmp/`, `include/secrets.h`). For that reason:
  - `include/.gitignore` (ignores `secrets.h`) and `tmp/.gitignore` (ignores everything in `tmp/`) also exist. Keep them.
  - Before committing, check that `git check-ignore -v include/secrets.h` still reports a match, and stage files by name rather than with `git add -A`.
- `tmp/` holds the owner's scratch notes. It's ignored; don't commit it.
- `.vscode/extensions.json` and `.vscode/settings.json` are committed by the owner. The other `.vscode` files are ignored.

## Power

The board will eventually run on a 1200 mAh LiPo, so check power after changes that affect the frame rate, CPU, backlight or Wi-Fi.

- **Measuring:** `python3 tools/um34c_logger.py -d 60` reads a UM34C meter (Bluetooth `00:16:A6:00:08:B3`, paired). It prints average and peak mA and a runtime estimate.
- **Readings so far, without Wi-Fi:**

| Configuration | Current |
|---|---|
| Baseline: unlimited (~55) fps, 240 MHz, full backlight | 70.5 mA |
| 30 fps cap | 66.8 mA |
| + 80 MHz CPU | 61.1 mA |
| + backlight 128/255 | 42.9 mA |

- **Current defaults (160 MHz) and Wi-Fi:** not measured yet. The meter stopped responding during the last session.
- **Biggest levers:** the backlight first, then the CPU clock (within the 160 MHz minimum above), then the frame cap.

## Working on the real hardware

- Changes that affect what's on screen can only be confirmed by someone looking at the panel. Build, flash, then ask the owner what they see.
- The owner reviews changes on the hardware before they're committed. Commit and push only when asked.
- When flashing repeatedly from a script, retry the upload 2–3 times with a few seconds' pause to ride out port re-enumeration and `Write timeout`.
