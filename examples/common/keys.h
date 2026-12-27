// keys.h: names for keys and controller buttons, so that players can choose their own in a
// settings file, and checks for choices that would get in the way of playing.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// This file has no Windows code in it, so examples/tests can test it on any computer.
// Key codes are Windows' virtual-key codes (Microsoft's page "Virtual-Key Codes" lists them).
// Controller buttons are bits, the same numbers as XINPUT_GAMEPAD_* in Windows' xinput.h. pad.h
// reads the controller with them.
#pragma once
#include <stdint.h>
#include <string.h>

namespace keys {

// A few virtual-key codes by name. For letters and digits the code is the character: 'K', '5'.
enum : int {
    kBackspace = 0x08, kTab = 0x09, kEnter = 0x0D, kShift = 0x10, kCtrl = 0x11, kAlt = 0x12, kPause = 0x13,
    kEscape = 0x1B, kSpace = 0x20, kPageUp = 0x21, kPageDown = 0x22, kEnd = 0x23, kHome = 0x24,
    kLeft = 0x25, kUp = 0x26, kRight = 0x27, kDown = 0x28, kInsert = 0x2D, kDelete = 0x2E,
    kNum0 = 0x60, kF1 = 0x70, kScrollLock = 0x91,
};

// Controller buttons, as bits. LS and RS are the sticks pressed in.
enum : uint16_t {
    kDpadUp = 0x0001, kDpadDown = 0x0002, kDpadLeft = 0x0004, kDpadRight = 0x0008,
    kMenu = 0x0010, kView = 0x0020, kLS = 0x0040, kRS = 0x0080,
    kLB = 0x0100, kRB = 0x0200, kA = 0x1000, kB = 0x2000, kX = 0x4000, kY = 0x8000,
};

namespace detail {
struct Named { int code; const char* name; };

// The keys a player may pick, with the name the settings file uses for each.
inline const Named* keyList(int* count) {
    static const Named list[] = {
        {kF1 + 0, "F1"},   {kF1 + 1, "F2"},   {kF1 + 2, "F3"},   {kF1 + 3, "F4"},   {kF1 + 4, "F5"},
        {kF1 + 5, "F6"},   {kF1 + 6, "F7"},   {kF1 + 7, "F8"},   {kF1 + 8, "F9"},   {kF1 + 9, "F10"},
        {kF1 + 10, "F11"}, {kF1 + 11, "F12"}, {kInsert, "Insert"}, {kDelete, "Delete"}, {kHome, "Home"},
        {kEnd, "End"},     {kPageUp, "Page Up"}, {kPageDown, "Page Down"}, {kPause, "Pause"},
        {kScrollLock, "Scroll Lock"}, {kEnter, "Enter"}, {kBackspace, "Backspace"}, {kEscape, "Escape"},
        {kSpace, "Space"}, {kTab, "Tab"}, {kShift, "Shift"}, {kCtrl, "Ctrl"}, {kAlt, "Alt"},
        {kUp, "Up"}, {kDown, "Down"}, {kLeft, "Left"}, {kRight, "Right"},
        {kNum0 + 0, "Num 0"}, {kNum0 + 1, "Num 1"}, {kNum0 + 2, "Num 2"}, {kNum0 + 3, "Num 3"},
        {kNum0 + 4, "Num 4"}, {kNum0 + 5, "Num 5"}, {kNum0 + 6, "Num 6"}, {kNum0 + 7, "Num 7"},
        {kNum0 + 8, "Num 8"}, {kNum0 + 9, "Num 9"},
        {'A', "A"}, {'B', "B"}, {'C', "C"}, {'D', "D"}, {'E', "E"}, {'F', "F"}, {'G', "G"}, {'H', "H"},
        {'I', "I"}, {'J', "J"}, {'K', "K"}, {'L', "L"}, {'M', "M"}, {'N', "N"}, {'O', "O"}, {'P', "P"},
        {'Q', "Q"}, {'R', "R"}, {'S', "S"}, {'T', "T"}, {'U', "U"}, {'V', "V"}, {'W', "W"}, {'X', "X"},
        {'Y', "Y"}, {'Z', "Z"}, {'0', "0"}, {'1', "1"}, {'2', "2"}, {'3', "3"}, {'4', "4"}, {'5', "5"},
        {'6', "6"}, {'7', "7"}, {'8', "8"}, {'9', "9"},
    };
    *count = int(sizeof list / sizeof list[0]);
    return list;
}

inline const Named* padList(int* count) {
    static const Named list[] = {
        {kLB, "LB"}, {kRB, "RB"}, {kLS, "LS"}, {kRS, "RS"}, {kView, "View"}, {kMenu, "Menu"},
        {kDpadUp, "D-pad up"}, {kDpadDown, "D-pad down"}, {kDpadLeft, "D-pad left"}, {kDpadRight, "D-pad right"},
        {kA, "A"}, {kB, "B"}, {kX, "X"}, {kY, "Y"},
    };
    *count = int(sizeof list / sizeof list[0]);
    return list;
}

inline char lower(char c) { return c >= 'A' && c <= 'Z' ? char(c + 32) : c; }

// True when a and b name the same thing: upper or lower case, spaces and '-' do not count.
// `n` is how many characters of a to compare.
inline bool sameName(const char* a, size_t n, const char* b) {
    size_t i = 0;
    for (;;) {
        while (i < n && (a[i] == ' ' || a[i] == '\t' || a[i] == '-')) ++i;
        while (*b == ' ' || *b == '-') ++b;
        if (i == n || *b == 0) return i == n && *b == 0;
        if (lower(a[i]) != lower(*b)) return false;
        ++i, ++b;
    }
}
}  // namespace detail

// The name of a key, or "" for one that is not in the list.
inline const char* keyName(int code) {
    int n = 0;
    const detail::Named* list = detail::keyList(&n);
    for (int i = 0; i < n; ++i) if (list[i].code == code) return list[i].name;
    return "";
}

// The key with this name ("page up", "F7", "num 5"), 0 for "none", -1 for an unknown name.
inline int keyFromName(const char* text) {
    const size_t len = strlen(text);
    if (detail::sameName(text, len, "none")) return 0;
    int n = 0;
    const detail::Named* list = detail::keyList(&n);
    for (int i = 0; i < n; ++i) if (detail::sameName(text, len, list[i].name)) return list[i].code;
    return -1;
}

// The buttons of a combination as text, like "LB + D-pad up". "none" for 0.
inline const char* padName(uint16_t mask, char* out, size_t cap) {
    if (cap == 0) return out;
    size_t used = 0;
    const auto add = [&](const char* p) { for (; *p && used + 1 < cap; ++p) out[used++] = *p; };
    if (mask == 0) add("none");
    int n = 0;
    const detail::Named* list = detail::padList(&n);
    for (int i = 0; i < n; ++i) {
        if (!(mask & list[i].code)) continue;
        if (used) add(" + ");
        add(list[i].name);
    }
    out[used] = 0;
    return out;
}

// The buttons named in text like "LB + D-pad up", 0 for "none", -1 when one name is unknown.
inline int padFromName(const char* text) {
    if (detail::sameName(text, strlen(text), "none")) return 0;
    int n = 0;
    const detail::Named* list = detail::padList(&n);
    int mask = 0;
    for (const char* from = text;;) {
        const char* plus = strchr(from, '+');
        const size_t len = plus ? size_t(plus - from) : strlen(from);
        int found = -1;
        for (int i = 0; i < n && found < 0; ++i) if (detail::sameName(from, len, list[i].name)) found = list[i].code;
        if (found < 0) return -1;
        mask |= found;
        if (!plus) return mask;
        from = plus + 1;
    }
}

// Why a key should not open a mod's menu, or nullptr when it is fine.
inline const char* keyProblem(int code) {
    switch (code) {
        case kInsert: return "Insert loads all plugins again";
        case kEscape: return "Escape opens the game's pause menu";
        case kEnter: case kBackspace: case kUp: case kDown: case kLeft: case kRight:
            return "this key moves around in the menus";
        case 'W': case 'A': case 'S': case 'D': case kSpace: case kShift: case kCtrl:
            return "this key is needed for walking and driving";
        default: return keyName(code)[0] ? nullptr : "this key is not in the list";
    }
}

// Why a controller combination should not open a mod's menu, or nullptr when it is fine.
inline const char* padProblem(uint16_t mask) {
    int held = 0;
    for (uint16_t m = mask; m; m = uint16_t(m & (m - 1))) ++held;
    if (held < 2) return "hold two buttons together: one alone is needed for playing";
    if (mask & kMenu) return "Menu opens the game's pause menu";
    return nullptr;
}

}  // namespace keys
