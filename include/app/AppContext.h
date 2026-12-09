#pragma once
#include <Arduino.h>

class M5Canvas;
class App;

// ---------------------------------------------------------------------------
// Services the framework provides to apps. Everything a well-behaved app needs
// goes through here, so apps never touch globals directly.
// ---------------------------------------------------------------------------
class AppContext {
public:
    AppContext() = default;

    // --- graphics ----------------------------------------------------------
    // Draw on this canvas during loop(); call ctx.display() to flush it.
    M5Canvas& canvas();
    void display();                       // push canvas -> screen

    // --- input -------------------------------------------------------------
    struct Touch { int16_t x = -1, y = -1; bool down = false; };
    const Touch& touch();                 // current frame touch state
    bool btnA();  bool btnB();  bool btnC();   // virtual screen buttons: edge-pressed?

    // --- persistence -------------------------------------------------------
    // Per-app namespaced NVS storage: keys are scoped to the running app.
    bool     settingsGet(const char* key, char* out, size_t len);
    String   settingsGet(const char* key, const String& fallback = "");
    bool     settingsPut(const char* key, const String& value);
    void     settingsErase(const char* key);

    // --- system ------------------------------------------------------------
    uint32_t frameMs()  const { return _frameMs; }        // ms since last tick
    uint32_t uptimeMs() const;
    float    batteryLevel();                            // 0.0 .. 1.0 (-1 unknown)
    bool     wifiConnected();
    void     requestExit();                       // app asks to be closed
    bool     exitRequested() const { return _exit; }
    void     requestExitReset();                  // framework clears between apps

    // --- logging -----------------------------------------------------------
    void logf(const char* fmt, ...) __attribute__((format(printf, 2, 3)));

private:
    friend class Framework;
    void begin();
    void startFrame(App* app);

    Touch    _touch;
    bool     _btnEdge[3] = {false,false,false};
    uint32_t _frameMs = 0;
    uint32_t _lastTick = 0;
    bool     _exit = false;
    App*     _app = nullptr;
};