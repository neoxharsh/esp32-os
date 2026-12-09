# M5Stack Core2 App Framework

A tiny app platform for the **M5Stack Core2** (ESP32-D0WDQ6-V3, 2× LX6 @ 240 MHz,
16 MB Flash, 8 MB PSRAM, 2.0" 320×240 ILI9342C capacitive touch, AXP192 PMU,
MPU6886 IMU, BM8563 RTC - specs per docs.m5stack.com/en/core/Core2).

It gives you:

1. **Easy apps** - drop a `.cpp` in `apps/`, derive from `App`, add one
   `REGISTER_APP(...)` line. It shows up in the launcher menu automatically.
2. **Libraries as separate units** - every folder under `libs/` is compiled by
   PlatformIO into its own static archive (`lib<name>.a`) with its own headers,
   version and dependency list. That's the ESP32 equivalent of a `.dll`/`.so`:
   ESP32 firmware links statically, but the unit boundaries, reuse and versioning
   work exactly like a shared library project. Copy a folder (or publish it) to
   reuse it in any other project.
3. **Launcher menu** - pick an app, or open base Settings (brightness, volume,
   rotation, auto-sleep, WiFi toggle, factory reset) and About.

## Layout

```
platformio.ini          build config (board m5stack-core2, libs/, M5Unified)
partitions.csv          16 MB flash: 2x 6 MB OTA slots + SPIFFS assets
include/app/            framework public headers (App, AppContext, Framework,
                        AppRegistry, Ui)
src/app/                framework implementation + built-in screens
apps/                   your applications (ClockApp, PaintApp, CounterApp demos)
libs/                   independent libraries (m5gfxui, m5settings)
```

> **Why static archives and not real .so/.dll?** ESP32 firmware is a single
> flat image - there is no OS loader, so dynamic linking at runtime isn't a
> thing on bare-metal ESP-IDF/Arduino. PlatformIO's per-folder libraries give
> you the same engineering benefits (separate compilation, own public header,
> version, dependency list, reuse across projects) with zero runtime cost.

## Build & flash

```bash
pip install platformio
pio run -t upload            # build + flash via USB-C
pio device monitor           # serial logs at 115200
```

In VS Code: install the **PlatformIO IDE** extension, open this folder, use the
upload button. First build downloads the espressif32 platform + M5Unified.

## Writing an app

```cpp
#include <app/App.h>
#include <app/AppContext.h>
#include <app/Ui.h>

class HelloApp : public App {
public:
    const char* name() const override { return "Hello"; }

    void loop(AppContext& ctx) override {
        auto& c = ctx.canvas();                 // 320x240 sprite (double-buffered)
        c.fillSprite(ui::theme.bg);
        ui::drawHeader(c, "Hello", ctx.batteryLevel());
        c.setTextDatum(middle_center);
        c.drawString("Hi!", 160, 120);

        if (ctx.btnC()) { ctx.requestExit(); }  // back to launcher
        ctx.display();                          // flush to panel
    }
};

REGISTER_APP(HelloApp)      // registers with the launcher
```

Lifecycle hooks available: `setup / loop / pause / resume / stop`.
Per-app persistent storage: `ctx.settingsGet/ Put(key, value)` (NVS,
namespaced per app). System info: `ctx.batteryLevel(), wifiConnected(),
uptimeMs(), frameMs(), logf(...)`.

Buttons on the Core2 screen bezel: **BtnA / BtnB / BtnC** (the three dots),
plus full multi-touch via `ctx.touch()`.

## Writing a library

```
libs/mylib/
  library.properties     name, version, description, lib_deps
  include/mylib.h        public API
  src/mylib.cpp          implementation
```

PlatformIO picks it up automatically (see `lib_extra_dirs = libs` in
platformio.ini) and builds it as its own archive. Depend on other libraries by
listing them in `library.properties` → `lib_deps`.

## Notes

- Display is double-buffered: draw on `ctx.canvas()`, then `ctx.display()`.
  Never draw directly on `M5.Display` from an app.
- Auto-dim/light-sleep uses the FT6336U touch interrupt (GPIO39) as wake source.
- OTA: two 6 MB app slots are laid out in `partitions.csv`; wire the updater of
  your choice (e.g. `ArduinoOTA` or `esp_https_ota`) into `Framework::begin()`.
- Settings live in NVS namespace `m5fw`; app settings in `m5fw/<AppName>/`.
- WiFi SSID/password are entered on-device from Settings → "WiFi network"
  (on-screen keyboard); when connected the launcher shows a green dot and the
  RTC syncs via NTP.