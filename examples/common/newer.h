// newer.h: ViceHook functions that older versions do not have, looked up while the game runs.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// A plugin that imports a function its ViceHook does not have is not loaded at all
// (ViceHook.log: "Windows error 127"). So the functions below are not in loader.def. Each one
// is asked for by name when it is needed. The answer is a function you can call, or null when
// this ViceHook does not have it: then do without it, and say so once.
//
//     if (const auto f = newer::unloadHandlerRegister()) f(module, cleanUp);
//
// The names and argument types match ViceHook's public SDK (sdk/inc/main.h and
// sdk/abi/exports.txt, version 0.35.0). "Since" names the first ViceHook version that has the
// function. The comments are our own.
#pragma once
#include "loader.h"

namespace newer {

// The function `name` of ViceHook.dll as the type F, or nullptr when this ViceHook does not have it.
template <typename F>
inline F find(const char* name) {
    const HMODULE loader = GetModuleHandleW(L"ViceHook.dll");
    const FARPROC found = loader ? GetProcAddress(loader, name) : nullptr;
    return reinterpret_cast<F>(reinterpret_cast<void (*)()>(found));  // the step between keeps compilers quiet
}

// Since 0.10.0. Runs `handler` once, just before a reload (Insert) unloads the plugin, on the
// script thread: natives work there, waiting does not. It does not run when the game closes.
// Call it from DllMain.
typedef void (*UnloadHandlerRegister)(HMODULE module, void (*handler)());
inline UnloadHandlerRegister unloadHandlerRegister() { return find<UnloadHandlerRegister>("unloadHandlerRegister"); }

// Since 0.3.0. Makes a vehicle and waits for it, a few frames: only from your script, never from
// a keyboard handler or an unload handler. `model` is the game's 64-bit model key, `heading` in
// radians. FALSE when the game refused it; ViceHook.log says why.
typedef BOOL (*SpawnVehicle)(uint64_t model, Vector3 at, float heading, Vehicle* out);
inline SpawnVehicle spawnVehicle() { return find<SpawnVehicle>("spawnVehicle"); }

// Since 0.32.0. The people (kind VH_WORLD_PEDS) within `radius` metres of `at`, nearest first, up
// to `cap` handles. Returns how many there are (can be more than cap), 0 for none, -1 when it
// can't. The player is in the list. Only from your script.
#define VH_WORLD_PEDS 0
#define VH_WORLD_VEHICLES 1
typedef int (*WorldGetNear)(int kind, const Vector3* at, float radius, Entity* out, int cap);
inline WorldGetNear worldGetNear() { return find<WorldGetNear>("worldGetNear"); }

// Since 0.14.0. Plays a sound file (WAV, MP3, AAC, FLAC, WMA) through Windows, at volume 0 to 1.
// An id above 0, or 0 when it can't start. A reload stops every sound.
typedef int (*AudioPlay)(const wchar_t* path, float volume, BOOL loop);
inline AudioPlay audioPlay() { return find<AudioPlay>("audioPlay"); }

// Since 0.9.1. Keeps the game from saving by itself for `ms` more milliseconds; 0 lets it save,
// and a save that waited is made then. Call it every frame with a short time, like 1000. Only
// from your script.
typedef uint32_t (*HoldGameSaves)(DWORD ms);
inline HoldGameSaves holdGameSaves() { return find<HoldGameSaves>("holdGameSaves"); }

// Since 0.31.0. Keeps controller buttons, triggers and sticks from the game for this frame.
// `mask` takes the keys.h button bits and the four values below. Call it every frame you need it.
#define VH_PADMASK_LT 0x10000
#define VH_PADMASK_RT 0x20000
#define VH_PADMASK_LEFT_STICK 0x40000
#define VH_PADMASK_RIGHT_STICK 0x80000
typedef BOOL (*HoldGamePad)(HMODULE module, const char* owner, uint32_t mask);
inline HoldGamePad holdGamePad() { return find<HoldGamePad>("holdGamePad"); }

// Since 0.9.0. Keeps one key from the game for this frame; your keyboard handler still gets it.
// Call it every frame you need it.
typedef void (*BlockGameKey)(int vk);
inline BlockGameKey blockGameKey() { return find<BlockGameKey>("blockGameKey"); }

// Since 0.21.0. While a window of yours is open: puts you on top of the input. Other plugins that
// also use this get no keys meanwhile, and the game gets none of what `block` names
// (VH_BLOCK_KEYBOARD, VH_BLOCK_PAD_NAV). Returns an id, 0 when it can't. Pop it when the window
// closes. ViceHook takes it away by itself when the plugin is unloaded.
typedef int (*InputOwnerPush)(HMODULE module, const char* name, uint32_t block);
typedef BOOL (*InputOwnerPop)(int id);
inline InputOwnerPush inputOwnerPush() { return find<InputOwnerPush>("inputOwnerPush"); }
inline InputOwnerPop inputOwnerPop() { return find<InputOwnerPop>("inputOwnerPop"); }

// Since 0.12.0. Whether a ViceHook function works in this game: 1 it works, 0 it can't work here,
// -1 this ViceHook does not have it. Ask from your script, once the game runs.
typedef int (*GetHookFeature)(const char* name);
inline GetHookFeature getHookFeature() { return find<GetHookFeature>("getHookFeature"); }

}  // namespace newer
