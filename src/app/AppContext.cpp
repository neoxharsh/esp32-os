#include "app/AppContext.h"
#include "app/App.h"
#include <M5Unified.h>
#include <Preferences.h>
#include <stdarg.h>

static const char* NS_PREFS = "m5fw";        // NVS namespace for app settings

// Defined in Framework.cpp, which owns the shared canvas sprite.
extern M5Canvas& frameworkCanvasRef();

M5Canvas& AppContext::canvas() { return frameworkCanvasRef(); }

void AppContext::display() {
    extern void frameworkPushCanvas();       // defined in Framework.cpp
    frameworkPushCanvas();
}

const AppContext::Touch& AppContext::touch() { return _touch; }

bool AppContext::btnA() { return _btnEdge[0]; }
bool AppContext::btnB() { return _btnEdge[1]; }
bool AppContext::btnC() { return _btnEdge[2]; }

bool AppContext::settingsGet(const char* key, char* out, size_t len) {
    Preferences p;
    if (!p.begin(NS_PREFS, true)) return false;
    String v = p.getString((String(_app ? _app->name() : "sys") + "/" + key).c_str(), "");
    p.end();
    if (v.length() == 0) return false;
    strlcpy(out, v.c_str(), len);
    return true;
}

String AppContext::settingsGet(const char* key, const String& fallback) {
    char buf[128];
    if (!settingsGet(key, buf, sizeof(buf))) return fallback;
    return String(buf);
}

bool AppContext::settingsPut(const char* key, const String& value) {
    Preferences p;
    if (!p.begin(NS_PREFS, false)) return false;
    bool ok = p.putString((String(_app ? _app->name() : "sys") + "/" + key).c_str(), value);
    p.end();
    return ok;
}

void AppContext::settingsErase(const char* key) {
    Preferences p;
    if (!p.begin(NS_PREFS, false)) return;
    p.remove((String(_app ? _app->name() : "sys") + "/" + key).c_str());
    p.end();
}

uint32_t AppContext::uptimeMs() { return millis(); }

float AppContext::batteryLevel() {
    // AXP192 battery via M5Unified; -1 -> unknown, clamp to 0..1
    float pct = M5.Power.getBatteryLevel();      // 0..100 or -1
    if (pct < 0) return -1.0f;
    return constrain(pct / 100.0f, 0.0f, 1.0f);
}

bool AppContext::wifiConnected() {
    extern bool frameworkWifiConnected();
    return frameworkWifiConnected();
}

void AppContext::requestExit() { _exit = true; }
void AppContext::requestExitReset() { _exit = false; }

void AppContext::logf(const char* fmt, ...) {
    char buf[192];
    va_list ap; va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    Serial.printf("[%s] %s\n", _app ? _app->name() : "fw", buf);
}
void AppContext::begin() { /* reserved for future services */ }

void AppContext::startFrame(App* app) {
    uint32_t now = millis();
    _frameMs = now - _lastTick;
    _lastTick = now;
    _app  = app;
    _exit = false;

    // touch state
    auto t = M5.Touch.getDetail();
    _touch.down = t.isPressed();
    if (_touch.down) { _touch.x = t.x; _touch.y = t.y; }
    else             { _touch.x = _touch.y = -1; }

    // virtual buttons: edge detection on wasClicked
    _btnEdge[0] = M5.BtnA.wasClicked();
    _btnEdge[1] = M5.BtnB.wasClicked();
    _btnEdge[2] = M5.BtnC.wasClicked();
}