# HANDOVER — M5Stack Core2 App Framework (`esp32-os`)

Handover prepared 2026-12-09. Repo: https://github.com/neoxharsh/esp32-os.git (branch `main`).
Read this fully before changing anything.

---

## 1. What this project is

An app platform for the **M5Stack Core2** (specs from docs.m5stack.com/en/core/Core2:
ESP32-D0WDQ6-V3, 2× LX6 @ 240 MHz, 16 MB flash, 8 MB PSRAM, 2.0" 320×240 ILI9342C
capacitive touch, FT6336U touch controller, AXP192 PMU, MPU6886 IMU, BM8563 RTC,
NS4168 speaker amp), delivering the three original requirements:

1. **Easy apps** — drop a `.cpp` in `apps/`, derive from `App`, add one
   `REGISTER_APP(...)` line → appears in the launcher automatically.
2. **Libraries as separate units** — every folder under `libs/` is compiled by
   PlatformIO into its own static archive (`lib<name>.a`) with its own headers,
   version and `library.properties` dependency list. This is the ESP32 equivalent
   of a `.dll`/`.so`: bare-metal ESP32 firmware links statically (no OS loader),
   but unit boundaries, reuse and versioning work like a shared-library project.
3. **Launcher menu** — select apps, plus base **Settings** (brightness, volume,
   rotation, auto-sleep, sleep timeout, WiFi on/off, WiFi credentials via
   on-screen keyboard, factory reset) and **About** screens.

## 2. Current status — READ THIS FIRST

| Item | State |
| --- | --- |
| Source files | ✅ Complete, all written and cross-reviewed |
| Compilation | ❌ **NOT yet verified** — build was interrupted mid-session |
| On-device test | ❌ Not done |
| Git | ✅ Initialised and pushed to the URL above |

**First action in the next session:**

```bash
python -m platformio run -e m5stack-core2     # NOTE: `pio` alone is NOT on PATH here
```

PlatformIO Core 6.2.0 is installed under the Windows Store Python 3.13 user
site-packages. Always invoke it as `python -m platformio ...` in Git Bash.
First run downloads the espressif32 platform + M5Unified/M5GFX (needs network).

## 3. File inventory

```
platformio.ini              env m5stack-core2; build_src_filter pulls in apps/*.cpp;
                            lib_extra_dirs=libs; lib_ldf_mode=chain+; 16MB flash flag
partitions.csv              nvs, otadata, app0/app1 (2×6 MB OTA slots), storage SPIFFS
include/app/App.h           App base class (name/version/author + setup/loop/pause/resume/stop)
include/app/AppContext.h    services handed to apps: canvas/display, touch, btnA/B/C,
                            per-app NVS settingsGet/Put/Erase, frameMs/uptimeMs,
                            batteryLevel, wifiConnected, requestExit, logf
include/app/AppRegistry.h   DeviceSettings struct + AppEntry + AppRegistry + REGISTER_APP macro
include/app/Framework.h     Framework singleton: begin/run, startApp/stopApp, idle/sleep
include/app/Ui.h            ui:: theme, Menu (scroll/touch/button list), header/battery/
                            scrollbar/toast widgets
src/main.cpp                entry point: Framework::instance().begin(); run()
src/app/Framework.cpp       HW init, splash, launcher loop, app run-loop, WiFi apply/poll,
                            idle dim + light sleep, frameworkCanvasRef()
src/app/AppContext.cpp      AppContext implementation (NVS ns "m5fw", key "<AppName>/<key>")
src/app/AppRegistry.cpp     registry singleton
src/app/DeviceSettings.cpp  DeviceSettings load/save (NVS) / apply (rotation, backlight, volume)
src/app/Builtins.cpp        Settings menu incl. slider screens + on-screen keyboard for
                            WiFi SSID/password; About screen
src/app/Ui.cpp              Menu + widget implementations
apps/ClockApp.cpp           demo: clock + MPU6886 accelerometer readout
apps/PaintApp.cpp           demo: touch paint, colour persisted per-app in NVS
apps/CounterApp.cpp         demo: reboot-persistent counter via m5settings library
libs/m5gfxui/               header-only re-export of app/Ui.h (+ library.properties)
libs/m5settings/            SettingsStore: typed NVS key/value store (string/int/float/bool/blob)
.gitignore                  .pio/, .platformio/, appdata/ (pip-cache junk), dist/, logs
```

Local dirs you will see but must never commit: `.pio/` (build), `.platformio/`
(tool state), `appdata/` (stray pip HTTP cache — safe to delete entirely).

## 4. Fix log from the writing session (already applied — do not redo)

The skeleton inherited from an earlier cut-off session was full of defects; all of
these were fixed in the current files:

1. `platformio.ini` had **no `build_src_filter`** → `apps/*.cpp` were never compiled. Added.
2. `AppContext::canvas()` declared but **never defined** → every app would fail to link.
   Now defined via `frameworkCanvasRef()` in Framework.cpp.
3. `DeviceSettings::load/save/apply()` declared but **unimplemented** → new `DeviceSettings.cpp`.
4. `Framework::run()` declared + called by main but **undefined** → implemented
   (runs the launcher forever; `startApp` returns into it).
5. `include/app/App.h` was truncated mid-macro; dead `AppApi`/`AppResult` scaffolding
   removed; clean `App` base class remains.
6. Light-sleep wake polarity was inverted: FT6336U INT on **GPIO39 is active-LOW** →
   `ext0` wake on `LOW`, `GPIO_INTR_LOW_LEVEL`; touch re-init + backlight restore after wake.
7. WiFi was toggled but never polled; added non-blocking `frameworkWifiPoll()`
   (connect detection, IP log, `configTime` NTP) + green dot in launcher.
8. No way to enter credentials → added on-screen keyboard (3 char pages, CANCEL/OK bar)
   reachable from Settings → "WiFi network".
9. Paint app drew over stale launcher pixels → canvas cleared in `setup()`.
10. Counter incremented 60×/s while finger held → edge-detected taps only.
11. `SettingsStore::clear()` returned false stub → now wipes its NVS namespace.
12. Launcher re-selected item 0 after closing an app → `Menu::keepSelection()`.
13. App loop now yields properly (frame-paced `delay`), preventing WDT starvation.
14. `.gitignore` extended (see above) before the initial commit.

## 5. Likely compile friction points (check these first if the build fails)

- **M5Unified API drift**: `M5.Speaker.setVolume(volume)` — Core2 volume range in
  M5Unified is 0–255; we feed 0–100 from settings. Either scale it
  (`volume * 255 / 100`) or accept quieter max. Same file: `DeviceSettings.cpp::apply()`.
- `M5.Power.getBatteryLevel()` returns int 0–100 (or −1); AppContext.cpp clamps — fine,
  but verify the symbol exists in the pinned M5Unified 0.2.x.
- `min<uint32_t>(...)` explicit-template form in Builtins.cpp case 4 — if the Arduino
  `min` macro fights it, replace with plain arithmetic.
- `libs/m5gfxui` is header-only; with LDF `chain+` nothing includes `<m5gfxui.h>` yet
  (apps include `<app/Ui.h>` directly), so that archive may simply not be built. Harmless.
- If LDF misses `m5settings` for CounterApp, bump `lib_ldf_mode` to `deep+`.
- Watch RAM: the 150 KB sprite + WiFi stack is fine on Core2 (PSRAM-backed heap), but
  don't add a second full-size sprite.

## 6. Smoke-test checklist (after first successful build + flash)

1. Boot → splash shows "N apps registered" (expect 3: Clock, Paint, Counter).
2. Launcher: BtnA/BtnC move selection, BtnB opens; tap works; scroll past 7 rows.
3. Each demo app runs and exits via BtnC back to the launcher, selection retained.
4. Settings: brightness/volume sliders live-update; rotation cycles; values survive reboot.
5. WiFi network: type SSID + password on keyboard → within ~10 s green dot + IP on serial.
6. Auto-sleep: leave idle → dims at timeout/2, sleeps at timeout; **touch wakes it**
   (this validates the GPIO39 active-low fix).
7. Factory reset restores defaults.

## 7. Architecture rules (keep these or break the design)

- Apps **never** touch `M5.Display`/globals — draw on `ctx.canvas()`, flush with
  `ctx.display()`. The framework owns the single 320×240 16-bit sprite.
- One app runs at a time; `Framework::startApp()` blocks until the app sets
  `ctx.requestExit()` or clears its own `running` flag.
- Persistence layers: device settings → NVS namespace `m5fw`; per-app settings →
  `m5fw/<AppName>/<key>` via AppContext; libraries → `m5settings` namespace via
  `SettingsStore`. Don't cross these.
- New library = new folder under `libs/` with `library.properties` + `include/` +
  `src/`; declare deps in `lib_deps`. Reuse by copying the folder or publishing it.
- OTA: partitions already reserve two 6 MB slots; wiring `ArduinoOTA` or
  `esp_https_ota` into `Framework::begin()` is the main unfinished feature.

## 8. Security note

WiFi password is stored **plaintext in NVS** (NVS is unencrypted). Fine for dev;
before any real deployment enable NVS encryption or gate behind user consent.

## 9. Roadmap ideas (not started)

- OTA updates (slots exist; no updater wired).
- Real clock: ClockApp still counts millis; switch to `getLocalTime()` once NTP syncs.
- Use the currently-unused `pause()/resume()` hooks for background alerts.
- App icons on tiles / grid launcher; assets from the SPIFFS `storage` partition.
- Host-side simulation (M5GFX SDL build) for UI testing without hardware.

## 10. Original request (verbatim, for context)

> I want to make an ESP32 based app for M5Stack Core 2, check the specs on the website.
> 1. It should allow me to create apps that I can run easily
> 2. It should allow us to create libraries as seperate dll/so
> 3. A menu that allows us to select app and base settings
