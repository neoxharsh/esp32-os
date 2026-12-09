#include "app/Ui.h"
#include <M5Unified.h>

namespace ui {

Theme theme;

// ---------------------------------------------------------------- Menu ----
void Menu::begin(const char* title) { _title = title; }

void Menu::setItems(const char* const* items, int count) {
    _items = items; _count = count; _sel = 0; _top = 0;
}

// restore selection after the caller re-assigns the same item list
void Menu::keepSelection(int idx) {
    if (_count <= 0) return;
    setSelected(constrain(idx, 0, _count - 1));
}

void Menu::setSelected(int idx) {
    if (_count <= 0) return;
    _sel = constrain(idx, 0, _count - 1);
    if (_sel < _top) _top = _sel;
    if (_sel >= _top + VISIBLE) _top = _sel - VISIBLE + 1;
}

int Menu::handle(bool up, bool down, bool select,
                 bool touchDown, int16_t tx, int16_t ty) {
    if (up)   setSelected(_sel - 1);
    if (down) setSelected(_sel + 1);

    int clicked = -1;
    if (touchDown && ty >= ROW_H) {              // header is row 0
        int row = (ty - ROW_H) / ROW_H;
        if (row < VISIBLE) {
            int idx = _top + row;
            if (idx < _count) {
                if (idx == _sel) clicked = idx;  // tap selected -> activate
                else             setSelected(idx);
            }
        }
    }
    (void)tx;
    if (select) clicked = _sel;
    return clicked;
}

void Menu::draw(M5Canvas& c) const {
    c.fillSprite(theme.bg);
    drawHeader(c, _title, -1.0f);
    if (_count == 0) {
        c.setTextDatum(middle_center);
        c.setTextColor(theme.dim, theme.bg);
        c.drawString("(no apps registered)", SCREEN_W/2, (SCREEN_H+ROW_H)/2);
        return;
    }
    for (int row = 0; row < VISIBLE; ++row) {
        int idx = _top + row;
        if (idx >= _count) break;
        int y = ROW_H + row * ROW_H;
        bool selRow = (idx == _sel);
        if (selRow) c.fillRect(0, y, SCREEN_W, ROW_H-1, theme.accent);
        c.setTextDatum(middle_left);
        c.setTextColor(selRow ? TFT_WHITE : theme.fg, selRow ? theme.accent : theme.bg);
        c.setTextSize(2);
        c.drawString(_items[idx], 12, y + ROW_H/2 - 1);
    }
    drawScrollbar(c, SCREEN_W-6, ROW_H, SCREEN_H-ROW_H, _top, VISIBLE, _count);
}

// ------------------------------------------------------------- widgets ----
void drawHeader(M5Canvas& c, const char* title, float battery) {
    c.fillRect(0, 0, SCREEN_W, 24, theme.accent);
    c.setTextDatum(middle_left);
    c.setTextColor(TFT_WHITE, theme.accent);
    c.setTextSize(2);
    c.drawString(title, 8, 12);
    if (battery >= 0) drawBattery(c, SCREEN_W-34, 6, battery);
}

void drawBattery(M5Canvas& c, int x, int y, float level) {
    // body 22x10, cap 3px
    c.drawRect(x, y, 22, 11, TFT_WHITE);
    c.fillRect(x+22, y+3, 3, 5, TFT_WHITE);
    int w = (int)(20 * constrain(level, 0.f, 1.f));
    uint16_t col = level > 0.5f ? theme.ok : (level > 0.2f ? theme.warn : TFT_RED);
    if (w > 0) c.fillRect(x+1, y+1, w, 9, col);
}

void drawScrollbar(M5Canvas& c, int x, int y, int h, int top, int visible, int total) {
    if (total <= visible) return;
    int th = max(8, h * visible / total);
    int ty = y + (h - th) * top / max(1, total - visible);
    c.fillRect(x, y, 4, h, theme.bg);
    c.fillRect(x, ty, 4, th, theme.dim);
}

void drawToast(M5Canvas& c, const char* msg, uint32_t msShown) {
    if (msShown > 2000) return;
    int w = c.textWidth(msg) + 24;
    int x = (SCREEN_W - w) / 2;
    c.fillRect(x, SCREEN_H-40, w, 26, theme.dim);
    c.setTextDatum(middle_center);
    c.setTextColor(TFT_WHITE, theme.dim);
    c.drawString(msg, SCREEN_W/2, SCREEN_H-27);
}

} // namespace ui