// note.h: a note that outlives the plugin, so that its next copy can put back what it left behind.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// ViceHook 0.10.0 and newer call an unload handler before a reload (newer.h). Older ones do not:
// there, Insert ends the script in the middle of a tick, and what it changed in the game stays.
// So the plugin leaves a note while something is changed, and looks for it when it starts:
//
//     note::leave("MY_MOD_CAMERA", &g_cam, sizeof g_cam);           // something is changed now
//     note::remove("MY_MOD_CAMERA");                                // all is put back
//     if (note::take("MY_MOD_CAMERA", &g_cam, sizeof g_cam)) ...    // first in scriptMain
//
// The note is a Windows environment variable: a named text that belongs to the running program.
// It is gone when the game closes. Give yours a name that no other mod uses.
#pragma once
#include "loader.h"

namespace note {

const size_t kMost = 512;  // bytes in one note

inline void remove(const char* name) { SetEnvironmentVariableA(name, nullptr); }

// Writes the bytes of a plain value (a number, a handle, an array of them) as text.
// False when it is bigger than kMost bytes, or Windows refused it.
inline bool leave(const char* name, const void* data, size_t size) {
    if (size > kMost) return false;
    char text[kMost * 2 + 1];
    const unsigned char* from = static_cast<const unsigned char*>(data);
    for (size_t i = 0; i < size; ++i) {
        text[2 * i] = char('a' + (from[i] >> 4));
        text[2 * i + 1] = char('a' + (from[i] & 15));
    }
    text[2 * size] = 0;
    return SetEnvironmentVariableA(name, text) != FALSE;
}

// Reads the note back and removes it. False, and `data` unchanged, when there is none.
inline bool take(const char* name, void* data, size_t size) {
    if (size > kMost) return false;
    char text[kMost * 2 + 1];
    const DWORD n = GetEnvironmentVariableA(name, text, sizeof text);
    remove(name);
    if (n != size * 2) return false;
    unsigned char* to = static_cast<unsigned char*>(data);
    for (size_t i = 0; i < size; ++i)
        to[i] = static_cast<unsigned char>((text[2 * i] - 'a') << 4 | (text[2 * i + 1] - 'a'));
    return true;
}

}  // namespace note
