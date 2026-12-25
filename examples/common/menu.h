// menu.h: a small menu of your own, drawn with ViceHook's boxes and text, used with the keyboard
// or a controller.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// Keys: the arrow keys move and change, Enter uses a row, Backspace closes the menu.
// Controller: the D-pad moves and changes, A uses a row, B closes the menu.
// The menu opens and closes with a key and a controller combination you choose.
//
// While it is open, the game gets none of these keys and buttons. When ViceHook has inputOwnerPush
// (older versions may not), the menu also becomes the "owner" of the input (newer.h, inputOwnerPush), so that another menu
// that does the same does not react to the same keys meanwhile.
//
// How to use it: see examples/06-menu. In short, every tick after input::frame():
//     const menu::Answer a = myMenu.tick(module);   // opens, closes, moves, changes
//     if (a.event == menu::Event::Used && a.row == 0) ...
//     myMenu.draw();
#pragma once
#include "input.h"
#include "menu_model.h"
#include "newer.h"

namespace menu {

class Menu {
public:
    Menu(const char* title, Row* rows, int count) : model(rows, count), title_(title) {}

    Model model;
    int openKey = 0;       // a key that opens and closes the menu, 0 for none
    uint16_t openPad = 0;  // controller buttons, held together, that do the same; 0 for none

    bool isOpen() const { return model.open; }

    void setOpen(HMODULE module, bool open) {
        if (open == model.open) return;
        model.open = open;
        if (open) {
            if (const auto push = newer::inputOwnerPush()) owner_ = push(module, title_, VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV);
        } else {
            if (owner_) if (const auto pop = newer::inputOwnerPop()) pop(owner_);
            owner_ = 0;
            waitForRelease_ = true;  // the game never sees the second half of the press that closed it
        }
    }

    // Call once per tick, after input::frame(). Returns what happened in the menu this tick.
    Answer tick(HMODULE module) {
        const double now = double(GetTickCount64()) / 1000.0;
        const pad::State& p = input::padState();
        const uint16_t before = padBefore_;  // the buttons one tick earlier
        padBefore_ = p.buttons;
        const bool keyHit = openKey && input::pressed(openKey);
        const bool padHit = openPad && input::comboPressed(openPad);
        if (openPad && input::comboDown(openPad)) blockGameInput(VH_BLOCK_PAD_NAV);  // the D-pad half of the combination
        Answer answer;
        if (keyHit || padHit) {
            setOpen(module, !model.open);
            if (!model.open) answer.event = Event::Closed;
            return answer;
        }
        if (waitForRelease_) {
            const bool still = input::down(keys::kBackspace) || (openKey && input::down(openKey)) || (p.buttons & (pad::kB | openPad));
            if (still) blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV);
            else waitForRelease_ = false;
        }
        if (!model.open) return answer;
        if (!owner_) blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV);  // ViceHook does this for an owner

        // Up, Down, Left and Right repeat while held. Use and Back do not.
        const bool held[4] = {input::down(keys::kUp) || (p.buttons & pad::kDpadUp),
                              input::down(keys::kDown) || (p.buttons & pad::kDpadDown),
                              input::down(keys::kLeft) || (p.buttons & pad::kDpadLeft),
                              input::down(keys::kRight) || (p.buttons & pad::kDpadRight)};
        static const Press which[4] = {Press::Up, Press::Down, Press::Left, Press::Right};
        for (int i = 0; i < 4; ++i)
            if (repeat_[i].update(held[i], now) && answer.event == Event::None) answer = model.press(which[i]);
        if (answer.event == Event::None) {
            const bool use = input::pressed(keys::kEnter) || ((p.buttons & pad::kA) && !(before & pad::kA));
            const bool back = input::pressed(keys::kBackspace) || ((p.buttons & pad::kB) && !(before & pad::kB));
            if (use) {
                answer = model.press(Press::Use);
            } else if (back) {
                answer.event = Event::Closed, answer.row = model.at;
                setOpen(module, false);
            }
        }
        return answer;
    }

    // Draws the menu, if it is open. Call it every tick: the drawing is gone in the next frame.
    void draw() const {
        if (!model.open) return;
        const float x = 0.03f, y = 0.18f, w = 0.27f, rowH = 0.034f;
        const int n = model.count();
        drawRect(x, y, w, rowH * float(n + 2), 0x101418E0);
        drawRect(x, y, w, rowH, 0x2A5CAAFF);
        drawText(title_, x + 0.01f, y + 0.007f, 0.022f, 0xFFFFFFFF, 0);
        char value[48];
        for (int i = 0; i < n; ++i) {
            const float ry = y + rowH * float(i + 1);
            const bool selected = i == model.at;
            if (selected) drawRect(x, ry, w, rowH, 0xFFFFFF30);
            drawText(model.row(i).label, x + 0.01f, ry + 0.007f, 0.020f, 0xFFFFFFFF, 0);
            drawText(model.valueText(i, value, sizeof value), x + w - 0.01f, ry + 0.007f, 0.020f, 0xFFD080FF, 2);
        }
        drawText("Arrows or D-pad, Enter or A, Backspace or B", x + 0.01f, y + rowH * float(n + 1) + 0.009f, 0.016f, 0xB0B8C0FF, 0);
    }

private:
    const char* title_;
    int owner_ = 0;
    bool waitForRelease_ = false;
    uint16_t padBefore_ = 0;
    Repeat repeat_[4];
};

}  // namespace menu
