// menu_model.h: what a small menu knows and how it answers a press, without any drawing.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// A menu is a list of rows. Each row is an action (does something when used), a toggle (on or
// off), a number (between a lowest and a highest value) or a choice (one of a few names).
// Up and Down move between rows, Left and Right change the value, Use uses the row and Back
// closes the menu. menu.h draws it and turns keys and buttons into these presses.
//
// This file has no Windows code in it, so examples/tests can test it on any computer.
#pragma once
#include <stdio.h>

namespace menu {

enum class Kind { Action, Toggle, Number, Choice };

struct Row {
    const char* label = "";
    Kind kind = Kind::Action;
    int value = 0;                         // Toggle: 0 off, 1 on. Number: the number. Choice: which name.
    int lo = 0, hi = 1, step = 1;          // Number: the range and the step. Choice: lo 0, hi the last name.
    const char* const* names = nullptr;    // Choice: hi + 1 names
};

enum class Press { None, Up, Down, Left, Right, Use, Back };
enum class Event { None, Moved, Changed, Used, Closed };

struct Answer {
    Event event = Event::None;
    int row = -1;  // the row it is about
};

class Model {
public:
    Model(Row* rows, int count) : rows_(rows), count_(count) {}

    bool open = false;
    int at = 0;  // the selected row

    Row& row(int i) { return rows_[i]; }
    const Row& row(int i) const { return rows_[i]; }
    int count() const { return count_; }

    // What a press does. Nothing while the menu is closed.
    Answer press(Press p) {
        Answer a;
        if (!open || count_ <= 0) return a;
        if (at < 0 || at >= count_) at = 0;
        Row& r = rows_[at];
        a.row = at;
        switch (p) {
            case Press::Up: at = (at + count_ - 1) % count_, a.event = Event::Moved, a.row = at; break;
            case Press::Down: at = (at + 1) % count_, a.event = Event::Moved, a.row = at; break;
            case Press::Left: a.event = change(r, -1); break;
            case Press::Right: a.event = change(r, +1); break;
            case Press::Use:
                if (r.kind == Kind::Action) a.event = Event::Used;
                else if (r.kind == Kind::Toggle || r.kind == Kind::Choice) a.event = change(r, +1);
                break;
            case Press::Back: open = false, a.event = Event::Closed; break;
            case Press::None: break;
        }
        return a;
    }

    // The value of a row as text: "On", "Off", "12", a name, or "" for an action.
    const char* valueText(int i, char* out, size_t cap) const {
        const Row& r = rows_[i];
        out[0] = 0;
        if (r.kind == Kind::Toggle) snprintf(out, cap, "%s", r.value ? "On" : "Off");
        if (r.kind == Kind::Number) snprintf(out, cap, "%d", r.value);
        if (r.kind == Kind::Choice && r.names && r.value >= r.lo && r.value <= r.hi) snprintf(out, cap, "%s", r.names[r.value]);
        return out;
    }

private:
    static Event change(Row& r, int dir) {
        const int was = r.value;
        if (r.kind == Kind::Toggle) r.value = r.value ? 0 : 1;
        if (r.kind == Kind::Number) {
            r.value += dir * (r.step > 0 ? r.step : 1);
            r.value = r.value < r.lo ? r.lo : (r.value > r.hi ? r.hi : r.value);  // stops at the ends
        }
        if (r.kind == Kind::Choice) {
            const int n = r.hi - r.lo + 1;
            if (n > 0) r.value = r.lo + ((r.value - r.lo + dir) % n + n) % n;  // goes round
        }
        return r.value != was ? Event::Changed : Event::None;
    }

    Row* rows_;
    int count_;
};

// Turns a key that is held into repeated presses: one at once, then after 0.4 seconds one
// every 0.1 seconds, as long as it is held. ViceHook's keyboard handler sends no repeats.
struct Repeat {
    bool held = false;
    double next = 0;

    // `down`: the key is held now. `now`: the time in seconds. True when a press is due.
    bool update(bool down, double now) {
        if (!down) {
            held = false;
            return false;
        }
        if (!held) {
            held = true;
            next = now + 0.4;
            return true;
        }
        if (now < next) return false;
        next += 0.1;
        if (next < now) next = now + 0.1;  // after a long frame: one press, not a burst
        return true;
    }
};

}  // namespace menu
