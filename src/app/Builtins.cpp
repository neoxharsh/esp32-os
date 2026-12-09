#include "app/Framework.h"
#include "app/Ui.h"
#include <M5Unified.h>
#include <WiFi.h>

void settingsMenu();
void aboutScreen();

// ---------------------------------------------------------------------------
// Settings menu - edits DeviceSettings and persists to NVS.
// ---------------------------------------------------------------------------

// Full-screen slider. BtnB (or tap OK area) confirms.
static void sliderScreen(const char* title, uint8_t& value, uint8_t vmin, uint8_t vmax) {
    auto& fw = Framework::instance();
    M5Canvas& c = fw.canvasRef();
    bool done = false;
    while (!done) {
        M5.update();
        auto t = M5.Touch.getDetail();
        if (t.isPressed()) {
            int x = constrain(t.x, 20, ui::SCREEN_W - 20);
            value = vmin + (uint32_t)(x - 20) * (vmax - vmin) / (ui::SCREEN_W - 40);
            fw.feedActivity();
        }
        if (M5.BtnB.wasClicked()) done = true;   // B = OK

        c.fillSprite(ui::theme.bg);
        ui::drawHeader(c, title, -1.0f);
        const int y = 110;
        c.fillRect(20, y - 4, ui::SCREEN_W - 40, 8, ui::theme.dim);
        int px = 20 + (ui::SCREEN_W - 40) * (value - vmin) / max(1, (int)(vmax - vmin));
        c.fillCircle(px, y, 12, ui::theme.accent);
        c.setTextDatum(middle_center);
        c.setTextSize(3);
        c.setTextColor(ui::theme.fg, ui::theme.bg);
        c.drawInt(value, ui::SCREEN_W / 2, 60);
        c.setTextSize(1);
        c.setTextColor(ui::theme.dim, ui::theme.bg);
        c.drawString("drag to change   |   BtnB: OK", ui::SCREEN_W / 2, 160);
        c.pushSprite(0, 0);
        delay(16);
    }
}

static void toggleBool(const char* label, bool& v) {
    v = !v;
    Serial.printf("[settings] %s -> %d\n", label, (int)v);
}

// ------------------------------------------------------- WiFi credentials --
// On-screen keyboard: 3 pages of chars, tap a key to append, DEL / OK at the
// bottom. Used for SSID then password when WiFi is enabled.
namespace {

const char* const KB_PAGES[] = {
    "abcdefghijklm",
    "nopqrstuvwxyz",
    "0123456789-_. "
};
constexpr int KB_ROWS = 4, KB_COLS = 7, KB_KEY_H = 34;

int kbTapToIndex(int16_t tx, int16_t ty) {          // -1 = no key
    if (ty < 30) return -1;                          // below header
    int row = (ty - 30) / KB_KEY_H;
    int col = tx / (ui::SCREEN_W / KB_COLS);
    if (row < 0 || row >= KB_ROWS || col < 0 || col >= KB_COLS) return -1;
    return row * KB_COLS + col;
}

String keyboardScreen(const char* title, bool mask) {
    auto& fw = Framework::instance();
    M5Canvas& c = fw.canvasRef();
    String out;
    int page = 0;
    bool done = false, cancelled = false;

    while (!done && !cancelled) {
        M5.update();
        auto t = M5.Touch.getDetail();
        bool tapped = t.wasClicked();

        if (M5.BtnA.wasClicked()) { page = (page + 2) % 3; }        // prev page
        if (M5.BtnC.wasClicked()) { page = (page + 1) % 3; }        // next page
        if (M5.BtnB.wasClicked()) done = true;                      // OK

        if (tapped) {
            int idx = kbTapToIndex(t.x, t.y);
            const char* keys = KB_PAGES[page];
            int n = (int)strlen(keys);
            if (idx >= 0 && idx < n) {
                char ch = keys[idx];
                if (ch == ' ') {
                    if (out.length()) out.remove(out.length() - 1); // backspace key
                } else if (out.length() < 40) {
                    out += ch;
                }
                fw.feedActivity();
            } else if (t.y > 30 + KB_ROWS * KB_KEY_H) {
                if (t.x < ui::SCREEN_W / 2) cancelled = true;       // CANCEL
                else                        done = true;            // OK
            }
        }

        // ---- draw ----------------------------------------------------------
        c.fillSprite(ui::theme.bg);
        ui::drawHeader(c, title, -1.0f);
        // entry line (masked for passwords)
        c.setTextDatum(middle_left);
        c.setTextSize(2);
        c.setTextColor(ui::theme.fg, ui::theme.bg);
        String shown = out;
        if (mask) { shown = ""; for (uint i = 0; i < out.length(); ++i) shown += '*'; }
        shown += "_";
        c.drawString(shown.c_str(), 8, 38);
        // keys
        const char* keys = KB_PAGES[page];
        int kw = ui::SCREEN_W / KB_COLS;
        for (int r = 0; r < KB_ROWS; ++r) {
            for (int k = 0; k < KB_COLS; ++k) {
                int i = r * KB_COLS + k;
                if (i >= (int)strlen(keys)) break;
                int x = k * kw, y = 52 + r * KB_KEY_H;
                c.drawRect(x, y, kw-1, KB_KEY_H-1, ui::theme.dim);
                c.setTextDatum(middle_center);
                c.setTextSize(2);
                c.setTextColor(ui::theme.fg, ui::theme.bg);
                char s[2] = { keys[i], 0 };
                c.drawString(s, x + kw/2, y + KB_KEY_H/2);
            }
        }
        // bottom action bar
        int by = 52 + KB_ROWS * KB_KEY_H;
        c.fillRect(0, by, ui::SCREEN_W/2 - 1, 26, ui::theme.warn);
        c.fillRect(ui::SCREEN_W/2, by, ui::SCREEN_W/2, 26, ui::theme.ok);
        c.setTextDatum(middle_center);
        c.setTextColor(TFT_WHITE, ui::theme.warn);
        c.drawString("CANCEL", ui::SCREEN_W/4, by + 13);
        c.setTextColor(TFT_BLACK, ui::theme.ok);
        c.drawString("OK", 3*ui::SCREEN_W/4, by + 13);
        c.setTextSize(1);
        c.setTextColor(ui::theme.dim, ui::theme.bg);
        c.setTextDatum(middle_center);
        c.drawString("BtnA/B/C: page/OK   space key = backspace", ui::SCREEN_W/2, by + 36);
        c.pushSprite(0, 0);
        delay(16);
    }
    return cancelled ? String("") : out;
}

} // namespace

void settingsMenu() {
    using namespace ui;
    auto& fw = Framework::instance();
    auto& s  = fw.settings();
    M5Canvas& c = fw.canvasRef();

    const char* items[] = {
        "Brightness", "Volume", "Rotation", "Auto sleep",
        "Sleep timeout", "WiFi enable", "WiFi network", "Factory reset", "Back"
    };
    static Menu menu;
    menu.begin("Settings");
    menu.setItems(items, 9);

    while (true) {
        M5.update();
        fw.ctx().startFrame(nullptr);
        int sel = menu.handle(fw.ctx().btnA(), fw.ctx().btnC(), fw.ctx().btnB(),
                              fw.ctx().touch().down, fw.ctx().touch().x, fw.ctx().touch().y);

        if (sel >= 0) {
            switch (sel) {
                case 0: sliderScreen("Brightness", s.brightness, 10, 255);
                        fw.setBrightness(s.brightness); break;
                case 1: { uint8_t v = s.volume;
                          sliderScreen("Volume", v, 0, 100); s.volume = v; } break;
                case 2: s.rotation = (s.rotation + 1) & 3;
                        M5.Display.setRotation(s.rotation); break;
                case 3: toggleBool("autoSleep", s.autoSleep); break;
                case 4: { uint8_t v = (uint8_t)min<uint32_t>(s.idleTimeoutMs / 1000, 120);
                          sliderScreen("Sleep (s)", v, 5, 120);
                          s.idleTimeoutMs = v * 1000UL; } break;
                case 5: toggleBool("wifi", s.wifiEnabled); break;
                case 6: { String ssid = keyboardScreen("WiFi SSID", false);
                          if (ssid.length()) {
                              strlcpy(s.wifiSsid, ssid.c_str(), sizeof(s.wifiSsid));
                              String pass = keyboardScreen("WiFi password", true);
                              strlcpy(s.wifiPass, pass.c_str(), sizeof(s.wifiPass));
                              s.wifiEnabled = true;
                              WiFi.begin(s.wifiSsid, s.wifiPass);   // try right away
                          }
                        } break;
                case 7: s = DeviceSettings(); s.save();
                        fw.setBrightness(s.brightness);
                        M5.Display.setRotation(s.rotation);
                        WiFi.mode(WIFI_OFF); break;
                case 8: s.save(); s.apply(); return;
            }
            s.save();
        }

        menu.draw(c);
        // live values column on the right
        c.setTextSize(1);
        c.setTextDatum(middle_right);
        c.setTextColor(theme.dim, theme.bg);
        c.drawString(String(s.brightness).c_str(), SCREEN_W - 14, 38);
        c.drawString(String(s.volume).c_str(),     SCREEN_W - 14, 66);
        c.drawString(String(s.rotation).c_str(),   SCREEN_W - 14, 94);
        c.drawString(s.autoSleep ? "on" : "off",   SCREEN_W - 14, 122);
        c.drawString(String(s.idleTimeoutMs / 1000) + "s", SCREEN_W - 14, 150);
        c.drawString(s.wifiEnabled ? "on" : "off", SCREEN_W - 14, 178);
        c.drawString(s.wifiSsid[0] ? s.wifiSsid : "-", SCREEN_W - 14, 206);
        c.pushSprite(0, 0);
        delay(16);
    }
}

void aboutScreen() {
    auto& fw = Framework::instance();
    M5Canvas& c = fw.canvasRef();
    bool done = false;
    while (!done) {
        M5.update();
        if (M5.BtnB.wasClicked() || M5.Touch.getDetail().wasClicked()) done = true;
        c.fillSprite(ui::theme.bg);
        ui::drawHeader(c, "About", -1.0f);
        c.setTextDatum(middle_left);
        c.setTextSize(1);
        int y = 44;
        c.setTextColor(ui::theme.fg, ui::theme.bg);
        c.drawString("M5Stack Core2 App Framework", 12, y); y += 18;
        c.setTextColor(ui::theme.dim, ui::theme.bg);
        char line[64];
        snprintf(line, sizeof(line), "ESP32-D0WDQ6-V3  240 MHz");            c.drawString(line, 12, y); y += 16;
        snprintf(line, sizeof(line), "heap free: %u KB",  (unsigned)(ESP.getFreeHeap()/1024));   c.drawString(line, 12, y); y += 16;
        snprintf(line, sizeof(line), "psram free: %u KB", (unsigned)(ESP.getFreePsram()/1024));  c.drawString(line, 12, y); y += 16;
        snprintf(line, sizeof(line), "flash size: %u MB", (unsigned)(ESP.getFlashChipSize()/1048576)); c.drawString(line, 12, y); y += 16;
        snprintf(line, sizeof(line), "sdk: %s", ESP.getSdkVersion());        c.drawString(line, 12, y); y += 16;
        snprintf(line, sizeof(line), "apps: %d registered", fw.appCount());  c.drawString(line, 12, y);
        c.pushSprite(0, 0);
        delay(50);
    }
}
