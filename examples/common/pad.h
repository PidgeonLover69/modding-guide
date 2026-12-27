// pad.h: reads the controller through the loader.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// ViceHook's getPadState (since ViceHook 0.6.0) gives every controller it reads, merged, in the
// same layout as Windows' XINPUT_GAMEPAD. It is looked up while the game runs (newer.h), so that
// the plugin still loads under an older ViceHook; there pad::read just answers false.
// The button bits are in keys.h: keys::kLB, keys::kDpadUp and so on.
// Only call pad::read from your script.
#pragma once
#include "keys.h"
#include "newer.h"

#pragma comment(lib, "user32.lib")  // GetForegroundWindow, GetWindowThreadProcessId

namespace pad {

struct State {
    uint16_t buttons = 0;                         // keys::kLB | keys::kA ...
    uint8_t leftTrigger = 0, rightTrigger = 0;    // 0 to 255
    int16_t leftX = 0, leftY = 0, rightX = 0, rightY = 0;  // -32768 to 32767, up and right positive
};
static_assert(sizeof(State) == 12, "the loader's layout");

typedef BOOL (*GetPadState)(State* out);

// True when this ViceHook has getPadState at all.
inline bool available() { return newer::find<GetPadState>("getPadState") != nullptr; }

// True when the game window is the one in front. ViceHook passes controller buttons on also while
// the game is only visible behind another program, and a player there should not start things.
inline bool gameInFront() {
    const HWND w = GetForegroundWindow();
    DWORD process = 0;
    if (w) GetWindowThreadProcessId(w, &process);
    return w && process == GetCurrentProcessId();
}

// Fills `out` and answers true when a controller was read and the game is in front.
// All zero and false otherwise.
inline bool read(State* out) {
    *out = State{};
    const GetPadState get = newer::find<GetPadState>("getPadState");
    return get && gameInFront() && get(out) != FALSE;
}

}  // namespace pad
