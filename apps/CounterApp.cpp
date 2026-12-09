#include <app/App.h>
#include <app/AppContext.h>
#include <app/Ui.h>
#include <m5settings.h>
#include <M5Unified.h>

// ---------------------------------------------------------------------------
// Demo app 3: exercises the m5settings library - a counter that survives
// reboots. Shows how an app links against a libs/ unit (see platformio.ini
// lib_extra_dirs) instead of owning the code.
// ---------------------------------------------------------------------------
class CounterApp : public App {
public:
    const char* name() const override { return "Counter"; }

    void setup(AppContext& ctx) override {
        SettingsStore store("counter");
        _count = store.getInt("count", 0);
    }

    void loop(AppContext& ctx) override {
        auto& c = ctx.canvas();

        if (ctx.btnA()) { ++_count; _save(); }          // +1
        if (ctx.btnB()) { _count = 0; _save(); }        // reset
        if (ctx.btnC()) { ctx.requestExit(); return; }  // exit

        auto t = ctx.touch();
        if (t.down && t.y > 40 && t.y < ui::SCREEN_H-30) {
            if (!_touchWasDown) { ++_count; _save(); }  // count taps, not frames
            _touchWasDown = true;
        } else {
            _touchWasDown = false;
        }

        c.fillSprite(ui::theme.bg);
        ui::drawHeader(c, "Counter", ctx.batteryLevel());
        c.setTextDatum(middle_center);
        c.setTextColor(ui::theme.fg, ui::theme.bg);
        c.setTextSize(6);
        c.drawInt(_count, ui::SCREEN_W/2, 120);
        c.setTextSize(1);
        c.setTextColor(ui::theme.dim, ui::theme.bg);
        c.drawString("tap / BtnA:+1   BtnB:reset   BtnC:exit", ui::SCREEN_W/2, ui::SCREEN_H-18);
        ctx.display();
    }

private:
    int32_t _count = 0;
    bool    _touchWasDown = false;
    void _save() { SettingsStore("counter").putInt("count", _count); }
};

REGISTER_APP(CounterApp)