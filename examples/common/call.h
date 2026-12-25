// call.h: calls a game function by its id, with typed arguments and a typed result.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// How a call works: nativeInit(id) starts it, nativePush64 adds the arguments one 8-byte cell
// at a time, nativeCall runs it and hands back the result cells. game::call<Result>(id, args...)
// does those three steps for you. An argument of 16 bytes (a handle, a position) becomes two
// cells. Only call it from your script, never from DllMain or a keyboard handler.
#pragma once
#include <string.h>

#include "loader.h"

namespace game {

namespace detail {
template <typename A, typename B> struct same { static constexpr bool value = false; };
template <typename A> struct same<A, A> { static constexpr bool value = true; };

template <typename T>
inline void push(const T& value) {
    static_assert(sizeof(T) <= 16, "an argument is one or two cells");
    if constexpr (same<T, bool>::value) {
        nativePush64(value ? 1 : 0);
    } else {
        uint64_t cells[2] = {0, 0};
        memcpy(cells, &value, sizeof(T));
        nativePush64(cells[0]);
        if constexpr (sizeof(T) > 8) nativePush64(cells[1]);
    }
}
}  // namespace detail

template <typename Result, typename... Args>
inline Result call(uint64_t id, Args... args) {
    nativeInit(id);
    (detail::push(args), ...);
    if constexpr (detail::same<Result, void>::value) {
        nativeCall();
    } else {
        const uint64_t* cells = nativeCall();
        Result out{};
        if constexpr (detail::same<Result, bool>::value) {
            out = (cells[0] & 0xFF) != 0;
        } else {
            static_assert(sizeof(Result) <= 16, "a result is one or two cells");
            memcpy(&out, cells, sizeof(Result));
        }
        return out;
    }
}

}  // namespace game
