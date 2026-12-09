#include "app/Framework.h"
#include "app/App.h"
#include "app/Ui.h"
#include <M5Unified.h>
#include <M5GFX.h>
#include <WiFi.h>

// Builtins.cpp
void settingsMenu();
void aboutScreen();

// ---------------------------------------------------------------------------
// WiFi status shared with AppContext::wifiConnected()
// ---------------------------------------------------------------------------
static bool s_wifiUp = false;
bool frameworkWifiConnected() { return s_wifiUp; }

static void wifiApply(const DeviceSettings& s) {
    if (!s.wifiEnabled || s.wifiSsid[0] == '\0') {
        WiFi.mode(WIFI_OFF); s_wifiUp = false; return;
    }
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(true);
    WiFi.begin(s.wifiSsid, s.wifiPass);
}

void frameworkPushCanvas() {
    Framework::instance().canvasRef().pushSprite(0, 0);
}

M5Canvas& frameworkCanvasRef() {
    return Framework::instance().canvasRef();
}

// Called from the launcher loop so we don't block drawing while connecting.
void frameworkWifiPoll() {
    static uint32_t lastPoll = 0;
    if (millis() - lastPoll < 2000) return;      // check twice a second x10
    lastPoll = millis();
    if (WiFi.status() == WL_CONNECTED) {
        if (!s_wifiUp) {
            s_wifiUp = true;
            Serial.printf("[M5FW] WiFi up: %s  ip=%s\n",
                          WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
            configTime(0, 0, "pool.ntp.org");     // RTC gets set once time syncs
        }
    } else if (s_wifiUp) {
        s_wifiUp = false;
        Serial.println("[M5FW] WiFi down");
    }
}

Framework& Framework::instance() {
    static Framework f;
    return f;
}

int Framework::appCount() const { return (int)AppRegistry::instance().all().size(); }

const AppEntry& Framework::appEntry(int i) const {
    return AppRegistry::instance().all()[i];
}

void Framework::hwInit() {
    auto cfg = M5.config();
    M5.begin(cfg);                       // Core2: LCD, touch, power, buttons
    M5.Display.setRotation(_settings.rotation);
    M5.Display.setTextScroll(false);

    _canvas = new M5Canvas(&M5.Display); // 320x240x2 = 150 KB sprite buffer
    _canvas->setColorDepth(16);
    _canvas->createSprite(ui::SCREEN_W, ui::SCREEN_H);

    _settings.load();
    _settings.apply();
    setBrightness(_settings.brightness);
    wifiApply(_settings);

    Serial.printf("\n[M5FW] heap=%u psram=%u apps=%d\n",
                  (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram(), appCount());
}

void Framework::setBrightness(uint8_t v) {
    M5.Display.setBrightness(v);
    _dimmed = false;
    feedActivity();
}

void Framework::feedActivity() { _lastActivityMs = millis(); }

void Framework::checkIdle() {
    if (!_settings.autoSleep) return;
    uint32_t idle = millis() - _lastActivityMs;
    if (!_dimmed && idle > _settings.idleTimeoutMs / 2) {
        M5.Display.setBrightness(_settings.brightness / 4);
        _dimmed = true;
    }
    if (_dimmed && idle > _settings.idleTimeoutMs) {
        // Light sleep until the FT6336U touch controller raises its INT line
        // (GPIO39, active-LOW). On wake, re-init touch + restore backlight.
        M5.Display.setBrightness(0);
        esp_sleep_enable_ext0_wakeup(GPIO_NUM_39, LOW);
        gpio_wakeup_enable(GPIO_NUM_39, GPIO_INTR_LOW_LEVEL);
        esp_sleep_enable_gpio_wakeup();
        esp_light_sleep_start();
        // --- woke up -------------------------------------------------------
        M5.Touch.update(micros());          // clear the pending interrupt
        M5.update();
        M5.Display.setBrightness(_settings.brightness);
        _dimmed = false;
        feedActivity();
    }
}

void Framework::drawSplash() {
    _canvas->fillSprite(ui::theme.bg);
    _canvas->setTextDatum(middle_center);
    _canvas->setTextColor(ui::theme.fg, ui::theme.bg);
    _canvas->setTextSize(3);
    _canvas->drawString("M5App FW", ui::SCREEN_W/2, 90);
    _canvas->setTextSize(1);
    _canvas->setTextColor(ui::theme.dim, ui::theme.bg);
    char buf[48];
    snprintf(buf, sizeof(buf), "%d app%s registered", appCount(), appCount()==1?"":"s");
    _canvas->drawString(buf, ui::SCREEN_W/2, 130);
    _canvas->pushSprite(0, 0);
}

M5Canvas& Framework::canvasRef() { return *_canvas; }

void Framework::begin() {
    hwInit();
    _ctx.begin();
    drawSplash();
}

// ---------------------------------------------------------------- launcher --
void Framework::runLauncher() {
    using namespace ui;
    static const char* extra[] = { "Settings", "About", "Reboot" };
    int nApps = appCount();

    std::vector<const char*> items;
    for (int i = 0; i < nApps; ++i)
        items.push_back(AppRegistry::instance().all()[i].name);
    for (const char* e : extra) items.push_back(e);

    static Menu menu;
    menu.begin("Launcher");
    menu.setItems(items.data(), (int)items.size());

    uint32_t lastDraw = 0;
    while (true) {
        M5.update();
        _ctx.startFrame(nullptr);
        if (_ctx.touch().down || _ctx.btnA() || _ctx.btnB() || _ctx.btnC()) feedActivity();

        frameworkWifiPoll();   // non-blocking connect / reconnect + NTP

        int sel = menu.handle(_ctx.btnA(), _ctx.btnC(), _ctx.btnB(),
                              _ctx.touch().down, _ctx.touch().x, _ctx.touch().y);

        if (sel >= 0) {
            if (sel < nApps) { startApp(sel); }               // returns when done
            else {
                int which = sel - nApps;
                if      (which == 0) settingsMenu();          // Builtins.cpp
                else if (which == 1) aboutScreen();           // Builtins.cpp
                else                 ESP.restart();
            }
            menu.keepSelection(sel);
        }

        if (millis() - lastDraw > 100) {                      // ~10 fps is plenty
            menu.draw(*_canvas);
            drawBattery(*_canvas, SCREEN_W-34, 6,
                        _ctx.batteryLevel() < 0 ? 1.0f : _ctx.batteryLevel());
            if (s_wifiUp) {                                   // little wifi dot
                _canvas->fillCircle(SCREEN_W-44, 11, 3, theme.ok);
            }
            _canvas->pushSprite(0, 0);
            lastDraw = millis();
        }
        checkIdle();
    }
}

// ------------------------------------------------------------- app switch --
bool Framework::startApp(int idx) {
    if (idx < 0 || idx >= appCount()) return false;
    const AppEntry& e = appEntry(idx);
    App* app = e.create();
    if (!app) return false;

    Serial.printf("[M5FW] starting app '%s' v%s\n", e.name, e.version);
    _app = app; _appIdx = idx;
    app->running = true;
    _ctx.requestExitReset();
    app->setup(_ctx);

    while (app->running && !_ctx.exitRequested()) {
        uint32_t t0 = millis();
        M5.update();
        _ctx.startFrame(app);
        if (_ctx.touch().down || _ctx.btnA() || _ctx.btnB() || _ctx.btnC()) feedActivity();
        app->loop(_ctx);
        // yield to the RTOS idle task / watchdog; target ~60 fps max
        uint32_t elapsed = millis() - t0;
        if (elapsed < 16) delay(16 - elapsed);
        else              delay(1);
        checkIdle();
    }

    app->stop();
    app->running = false;
    delete app;
    _app = nullptr; _appIdx = -1;
    Serial.printf("[M5FW] app '%s' exited\n", e.name);
    return true;
}

void Framework::stopApp() { if (_app) _ctx.requestExit(); }

void Framework::tickApp() { /* reserved */ }