#include <app/App.h>
#include <app/AppContext.h>
#include <app/Ui.h>
#include <M5Unified.h>

// ---------------------------------------------------------------------------
// Demo app 2: touch paint. Shows per-app persistent settings via
// ctx.settingsPut/settingsGet (NVS, namespaced per app) and full-screen
// canvas interaction. Drawing persists on the sprite until cleared.
// ---------------------------------------------------------------------------
class PaintApp : public App {
public:
    const char* name() const override { return "Paint"; }

    void setup(AppContext& ctx) override {
        // remember last colour across reboots (per-app NVS namespace)
        String col = ctx.settingsGet("colour", "0");
        _col = constrain(col.toInt(), 0, PALETTE - 1);
        ctx.canvas().fillSprite(ui::theme.bg);      // start from a clean canvas
    }

    void loop(AppContext& ctx) override {
        auto t = ctx.touch();
        auto& c = ctx.canvas();

        if (ctx.btnA()) { _col = (_col + 1) % PALETTE;                       // cycle colour
                          ctx.settingsPut("colour", String(_col)); }
        if (ctx.btnB()) { c.fillSprite(ui::theme.bg); }                      // clear
        if (ctx.btnC()) { ctx.requestExit(); return; }                       // exit

        if (t.down && t.y > 30 && t.y < ui::SCREEN_H - 26) {                 // below header
            c.fillCircle(t.x, t.y, 4, palette(_col));
        }

        // header + palette strip drawn every frame (cheap enough at 320x240)
        ui::drawHeader(c, "Paint", ctx.batteryLevel());
        for (int i = 0; i < PALETTE; ++i) {
            uint16_t w = ui::SCREEN_W / PALETTE;
            c.fillRect(i*w, ui::SCREEN_H-24, w, 24, palette(i));
            if (i == _col) c.drawRect(i*w, ui::SCREEN_H-24, w, 24, TFT_WHITE);
        }
        ctx.display();
    }

private:
    static constexpr int PALETTE = 6;
    int _col = 0;

    static uint16_t palette(int i) {
        static const uint16_t cols[PALETTE] = {
            TFT_WHITE, TFT_RED, TFT_YELLOW, TFT_GREEN, TFT_BLUE, 0xF81F };
        return cols[i];
    }
};

REGISTER_APP(PaintApp)