// hash.h: the 32-bit hash the game uses for names ("joaat").
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// Many game functions take a name as its hash: a weather, a camera kind. The hash is Bob Jenkins'
// one-at-a-time hash of the name in lower case. ViceHook's documentation (cpp-world.md) has the
// same function. This file has no Windows code in it, so examples/tests can test it.
#pragma once
#include <stdint.h>

inline uint32_t joaat(const char* name) {
    uint32_t hash = 0;
    for (; *name; ++name) {
        const char c = *name >= 'A' && *name <= 'Z' ? char(*name + 32) : *name;
        hash += uint8_t(c);
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    hash += hash << 15;
    return hash;
}
