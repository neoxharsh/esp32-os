#include <app/App.h>
#include <app/AppContext.h>
#include <app/Ui.h>
#include <M5Unified.h>

// ---------------------------------------------------------------------------
// Demo app 1: clock + IMU readout. Shows the minimal app surface:
//   name() / setup() / loop(), drawing on ctx.canvas(), reading touch/buttons.
// ---------------------------------------------------------------------------
class ClockApp : public App {
public:
    const char* name()    const override { return "Clock"; }
    const char* version() const override { return "1.1"; }
    const char* author()  const override { return "you"; }

    void setup(AppContext& ctx) override {
        _start = millis();
        ctx.logf("clock started");
    }

    void loop(AppContext& ctx) override {
        auto& c = ctx.canvas();
        auto t  = ctx.touch();

        // any tap or BtnC exits back to the launcher
        if (ctx.btnC() || (t.down && t.y > ui::SCREEN_H - 40)) {
            ctx.requestExit();
            return;
        }

        c.fillSprite(ui::theme.bg);
        ui::drawHeader(c, "Clock", ctx.batteryLevel());

        // big time-of-day (RTC-synced when WiFi/NTP is set up)
        uint32_t s = (millis() - _start) / 1000;
        char buf[16];
        snprintf(buf, sizeof(buf), "%02u:%02u:%02u",
                 (unsigned)((s/3600)%24), (unsigned)((s/60)%60), (unsigned)(s%60));
        c.setTextDatum(middle_center);
        c.setTextColor(ui::theme.fg, ui::theme.bg);
        c.setTextSize(4);
        c.drawString(buf, ui::SCREEN_W/2, 90);

        // IMU
        float ax=0, ay=0, az=0;
        M5.Imu.getAccelData(&ax, &ay, &az);
        c.setTextSize(2);
        c.setTextColor(ui::theme.dim, ui::theme.bg);
        c.setTextDatum(middle_left);
        c.drawString(String("ax ") + ax, 20, 150);
        c.drawString(String("ay ") + ay, 20, 172);
        c.drawString(String("az ") + az, 20, 194);

        c.setTextSize(1);
        c.setTextDatum(middle_center);
        c.setTextColor(ui::theme.dim, ui::theme.bg);
        c.drawString("tap bottom or BtnC to exit", ui::SCREEN_W/2, ui::SCREEN_H-20);

        ctx.display();   // flush canvas -> panel
    }

private:
    uint32_t _start = 0;
};

REGISTER_APP(ClockApp)