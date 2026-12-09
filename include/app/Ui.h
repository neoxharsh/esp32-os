#pragma once
#include <Arduino.h>

class M5Canvas;

// ---------------------------------------------------------------------------
// Reusable UI widgets for launcher + apps. All draw on a caller-supplied
// M5Canvas so they compose with the double-buffered display path.
// ---------------------------------------------------------------------------
namespace ui {

constexpr int16_t SCREEN_W = 320;
constexpr int16_t SCREEN_H = 240;

struct Theme {
    uint16_t bg      = 0x0005;   // black
    uint16_t fg      = 0xFFFF;   // white
    uint16_t accent  = 0x05BF;   // m5 blue
    uint16_t dim     = 0x630C;   // grey
    uint16_t ok      = 0x07E0;   // green
    uint16_t warn    = 0xFD20;   // orange
};
extern Theme theme;

// --- menu list --------------------------------------------------------------
// Scrollable, touch- and button-driven list. Returns index of item chosen this
// frame (-1 = none). Buttons: A=up B=select C=down.
class Menu {
public:
    void begin(const char* title);
    void setItems(const char* const* items, int count);
    void setSelected(int idx);
    void keepSelection(int idx);          // re-set list but restore selection
    int  selected() const { return _sel; }
    // returns clicked item index or -1
    int  handle(bool up, bool down, bool select,
                bool touchDown, int16_t tx, int16_t ty);
    void draw(M5Canvas& c) const;
private:
    const char* _title = "";
    const char* const* _items = nullptr;
    int  _count = 0;
    int  _sel   = 0;
    int  _top   = 0;   // first visible row
    static constexpr int ROW_H   = 28;
    static constexpr int VISIBLE = 7;
};

// --- misc widgets ------------------------------------------------------------
void drawHeader (M5Canvas& c, const char* title, float battery /*0..1, <0 hide*/);
void drawToast  (M5Canvas& c, const char* msg, uint32_t msShown);
void drawBattery(M5Canvas& c, int x, int y, float level);
void drawScrollbar(M5Canvas& c, int x, int y, int h, int top, int visible, int total);

} // namespace ui