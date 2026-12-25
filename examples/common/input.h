// input.h: which keys and controller buttons are held, and which were just pressed.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// How to use it:
//   - in DllMain: keyboardHandlerRegister(input::onKey), and keyboardHandlerUnregister(input::onKey)
//     when the plugin is unloaded;
//   - at the start of every tick of your script: input::frame();
//   - then ask input::down(key), input::pressed(key), input::comboDown(buttons) and
//     input::comboPressed(buttons).
//
// Keys come from ViceHook's keyboard handler, not from Windows' GetAsyncKeyState: while a menu
// keeps the keyboard from the game, Windows answers "no key pressed" to the whole game, also to
// your plugin. The controller is read through pad.h, and only while the game window is in
// front, so that a player in another window does not start things by accident.
#pragma once
#include "keys.h"
#include "loader.h"
#include "pad.h"

#pragma comment(lib, "user32.lib")  // GetForegroundWindow, GetWindowThreadProcessId

namespace input {

static_assert(keys::kLB == pad::kLB && keys::kDpadUp == pad::kDpadUp && keys::kA == pad::kA, "the same bits");

namespace detail {
inline bool g_down[256];         // held now, as the handler last heard
inline unsigned g_hits[256];     // presses since the last frame()
inline bool g_pressed[256];      // pressed during the last tick
inline pad::State g_pad;         // the controller now
inline uint16_t g_padBefore;     // its buttons one tick earlier
inline bool g_hasPad;
}  // namespace detail

// The keyboard handler. ViceHook calls it on the script thread, between two ticks, for every
// key that goes down or up while the game window is in front. It only takes note.
inline void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL, BOOL isUpNow) {
    if (key >= 256) return;
    detail::g_down[key] = !isUpNow;
    if (!isUpNow) ++detail::g_hits[key];
}

// True when the game window is the one in front.
inline bool gameInFront() {
    const HWND w = GetForegroundWindow();
    DWORD process = 0;
    if (w) GetWindowThreadProcessId(w, &process);
    return w && process == GetCurrentProcessId();
}

// Call once at the start of every tick.
inline void frame() {
    for (int k = 0; k < 256; ++k) {
        detail::g_pressed[k] = detail::g_hits[k] > 0;  // a tap shorter than one frame counts too
        detail::g_hits[k] = 0;
    }
    detail::g_padBefore = detail::g_pad.buttons;
    detail::g_hasPad = gameInFront() && pad::read(&detail::g_pad);
    if (!detail::g_hasPad) detail::g_pad = pad::State{};
}

// The key is held now (or was tapped during the last tick).
inline bool down(int key) { return key > 0 && key < 256 && (detail::g_down[key] || detail::g_pressed[key]); }
// The key went down during the last tick.
inline bool pressed(int key) { return key > 0 && key < 256 && detail::g_pressed[key]; }

// The controller as read this tick; all zero without one.
inline const pad::State& padState() { return detail::g_pad; }
inline bool hasPad() { return detail::g_hasPad; }
// All buttons of `combo` are held now.
inline bool comboDown(uint16_t combo) { return combo && (detail::g_pad.buttons & combo) == combo; }
// All of them are held now, and were not all held one tick earlier: act once per press.
inline bool comboPressed(uint16_t combo) { return comboDown(combo) && (detail::g_padBefore & combo) != combo; }

// A stick as -1 to 1, with a small dead zone in the middle so that a stick at rest reads 0.
inline float stick(int16_t raw) {
    const float v = raw / 32767.0f;
    const float dead = 0.15f;
    if (v > dead) return (v - dead) / (1 - dead) > 1 ? 1 : (v - dead) / (1 - dead);
    if (v < -dead) return (v + dead) / (1 - dead) < -1 ? -1 : (v + dead) / (1 - dead);
    return 0;
}
// A trigger as 0 to 1.
inline float trigger(uint8_t raw) { return raw < 30 ? 0.0f : (raw - 30) / 225.0f; }

}  // namespace input
