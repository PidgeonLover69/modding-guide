// pad.h: reads the controller through the loader.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// ViceHook exports getPadState; older versions may not have it. It gives every controller it reads, merged, in
// the same layout as Windows' XINPUT_GAMEPAD. It is looked up while the game runs, so that the
// plugin still loads under a ViceHook without it; there pad::read just answers false.
// Only call pad::read from your script.
#pragma once
#include "loader.h"

namespace pad {

// The button bits. They are the same numbers as XINPUT_GAMEPAD_* in Windows' xinput.h.
enum : uint16_t {
    kDpadUp = 0x0001, kDpadDown = 0x0002, kDpadLeft = 0x0004, kDpadRight = 0x0008,
    kMenu = 0x0010, kView = 0x0020, kLeftStick = 0x0040, kRightStick = 0x0080,
    kLB = 0x0100, kRB = 0x0200, kA = 0x1000, kB = 0x2000, kX = 0x4000, kY = 0x8000,
};

struct State {
    uint16_t buttons = 0;                         // the bits above
    uint8_t leftTrigger = 0, rightTrigger = 0;    // 0 to 255
    int16_t leftX = 0, leftY = 0, rightX = 0, rightY = 0;  // -32768 to 32767, up and right positive
};
static_assert(sizeof(State) == 12, "the loader's layout");

namespace detail {
typedef BOOL (*GetPadState)(State*);
inline GetPadState lookUp() {
    static const GetPadState get = [] {
        const HMODULE loader = GetModuleHandleW(L"ViceHook.dll");
        return loader ? reinterpret_cast<GetPadState>(GetProcAddress(loader, "getPadState")) : nullptr;
    }();
    return get;
}
}  // namespace detail

// True when this ViceHook has getPadState at all.
inline bool available() { return detail::lookUp() != nullptr; }

// Fills `out` and answers true when a controller was read. All zero and false otherwise.
inline bool read(State* out) {
    *out = State{};
    const detail::GetPadState get = detail::lookUp();
    return get && get(out) != FALSE;
}

}  // namespace pad
