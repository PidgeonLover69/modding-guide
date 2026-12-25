// types.h: the value types that game functions take and give back.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// Every argument and every result of a game function is made of 8-byte cells. A handle to a
// person, car or object takes two cells (16 bytes). A position (Vector3) takes two cells too:
// x and y in the first, z in the second. The layouts match ViceHook's SDK.
#pragma once
#include <stdint.h>

typedef uint64_t Any;   // one raw cell
typedef uint32_t Hash;  // a 32-bit hash of a name

#pragma pack(push, 1)
// A handle to something in the game world: a person (Ped), a car (Vehicle) or an object.
// You cannot look inside it. Keep it, compare it, give it back to game functions.
// All zero means "nothing".
struct Entity {
    uint64_t a = 0, b = 0;
    bool valid() const { return a != 0 || b != 0; }
    bool operator==(const Entity& o) const { return a == o.a && b == o.b; }
    bool operator!=(const Entity& o) const { return !(*this == o); }
};
typedef Entity Ped;
typedef Entity Vehicle;
typedef Entity Object;

// A position or a direction in the world, in metres. The fourth number is not used.
struct Vector3 {
    float x = 0, y = 0, z = 0;
    float unused = 0;
};
#pragma pack(pop)

static_assert(sizeof(Entity) == 16, "a handle is two cells");
static_assert(sizeof(Vector3) == 16, "a position is two cells");
