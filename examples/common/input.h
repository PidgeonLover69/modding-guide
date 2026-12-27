// input.h: which keys and controller buttons are held, and which were just pressed.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// How to use it:
//   - in DllMain: keyboardHandlerRegister(input::onKey), and keyboardHandlerUnregister(input::onKey)
//     when the plugin is unloaded;
//   - at the start of every tick of your script: input::frame();
//   - then ask input::down(key), input::pressed(key), input::comboDown(buttons),
//     input::comboPressed(buttons) and input::padPressed(button).
//
// Keys come from ViceHook's keyboard handler, not from Windows' GetAsyncKeyState: while a menu
// keeps the keyboard from the game, Windows answers "no key pressed" to the whole game, also to
// your plugin. The controller is read through pad.h, which reads it only while the game window
// is in front.
#pragma once
#include "keys.h"
#include "loader.h"
#include "pad.h"

namespace input {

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
// (Controller buttons come here too, as VK_GAMEPAD_A and so on; this file reads them from pad.h.)
inline void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL, BOOL isUpNow) {
    if (key >= 256) return;
    detail::g_down[key] = !isUpNow;
    if (!isUpNow) ++detail::g_hits[key];
}

// Call once at the start of every tick.
inline void frame() {
    for (int k = 0; k < 256; ++k) {
        detail::g_pressed[k] = detail::g_hits[k] > 0;  // a tap shorter than one frame counts too
        detail::g_hits[k] = 0;
    }
    detail::g_padBefore = detail::g_pad.buttons;
    detail::g_hasPad = pad::read(&detail::g_pad);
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
// One button went down in this tick.
inline bool padPressed(uint16_t button) { return comboPressed(button); }

// A stick as -1 to 1, with a small dead zone in the middle so that a stick at rest reads 0.
inline float stick(int16_t raw) {
    const float dead = 0.15f;
    const float v = raw / 32767.0f;
    const float size = v > 0 ? v : -v;
    if (size <= dead) return 0;
    const float out = (size - dead) / (1 - dead);
    return v > 0 ? (out > 1 ? 1 : out) : (out > 1 ? -1 : -out);
}
// A trigger as 0 to 1. Below 30 of 255 it reads 0, so a trigger at rest does nothing.
inline float trigger(uint8_t raw) { return raw < 30 ? 0.0f : float(raw - 30) / 225.0f; }

}  // namespace input
