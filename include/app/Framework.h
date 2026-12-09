#pragma once
#include <Arduino.h>
#include "AppContext.h"
#include "AppRegistry.h"

class M5Canvas;
class App;
// ---------------------------------------------------------------------------
// Framework: owns hardware init, the event loop, app switching and the
// launcher menu. main.cpp only constructs one of these and calls begin()/run().
// ---------------------------------------------------------------------------
class Framework {
public:
    static Framework& instance();

    void begin();          // HW init + settings load + show splash
    void run();            // never returns: launcher <-> app loop
    AppContext& ctx() { return _ctx; }
    DeviceSettings& settings() { return _settings; }
    // --- app lifecycle -----------------------------------------------------
    bool   startApp(int registryIndex);  // false if refused
    void   stopApp();                    // back to launcher
    App*   currentApp() const { return _app; }
    int    appCount() const;
    const AppEntry& appEntry(int i) const;

    // --- power / idle ------------------------------------------------------
    void feedActivity();
    void checkIdle();                    // dim / sleep per settings
    void setBrightness(uint8_t v);

private:
    Framework() = default;

    void hwInit();
    void drawSplash();
    void runLauncher();                  // blocking until an app is chosen
    void tickApp();

    AppContext      _ctx;
    DeviceSettings  _settings;
    M5Canvas*       _canvas = nullptr;
    App*            _app    = nullptr;
    int             _appIdx = -1;
    uint32_t        _lastActivityMs = 0;
    bool            _dimmed = false;

public:
    // shared double-buffer canvas (launcher + apps draw here)
    M5Canvas& canvasRef();
};