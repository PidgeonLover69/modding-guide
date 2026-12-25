// loader.h: the functions of the mod loader (ViceHook.dll) that the examples use.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// Each line below declares a function that ViceHook.dll exports. The names and argument types
// match ViceHook's public SDK, so the examples link against the real ViceHook.dll. The comments
// are our own. Older ViceHook versions may not have every one of them.
//
// loader.def (next to this file) lists the same names. build.bat turns it into ViceHook.lib,
// so you do not need ViceHook's own SDK to build the examples.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <stdint.h>

#include "types.h"

#define LOADER_API extern "C" __declspec(dllimport)

// ---- Scripts ---------------------------------------------------------------------------------
// A script is a function that never returns. It runs on the game's own script thread, one
// script after the other. It must call scriptWait in every pass of its loop: while it runs,
// the game waits for it.

// Makes `main` the script of this plugin. Call it from DllMain.
LOADER_API void scriptRegister(HMODULE module, void (*main)());
// Ends every script of this plugin. Call it when Windows unloads the plugin.
LOADER_API void scriptUnregister(HMODULE module);
// Gives the frame back to the game. The script goes on after at least `ms` milliseconds;
// 0 means the next frame. Only inside a script.
LOADER_API void scriptWait(DWORD ms);

// ---- Game functions (natives) ----------------------------------------------------------------
// The game's scripts call its functions by a 64-bit id. call.h wraps these four.
// Only from a script.

LOADER_API void nativeInit(uint64_t id);         // starts a call.
LOADER_API void nativePush64(uint64_t cell);     // adds one 8-byte argument.
LOADER_API uint64_t* nativeCall();               // makes the call, returns the result cells.
LOADER_API BOOL nativeExists(uint64_t id);       // TRUE when this game has that function. Not from DllMain.

// ---- Keys ------------------------------------------------------------------------------------
// The loader calls a keyboard handler once for each key that goes down or up, while the game
// window is in front. `key` is a Windows virtual-key code (VK_F9, 'A', ...). Do not call game
// functions in a handler: note the key there, and act on it in your script.
typedef void (*KeyboardHandler)(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended,
                                BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow);
LOADER_API void keyboardHandlerRegister(KeyboardHandler handler);
LOADER_API void keyboardHandlerUnregister(KeyboardHandler handler);

// Keeps input from the game for this one frame. Call it in every frame you need it.
// VH_BLOCK_PAD_NAV keeps the controller's D-pad, A and B from the game.
#define VH_BLOCK_KEYBOARD 1
#define VH_BLOCK_PAD_NAV 2
LOADER_API void blockGameInput(uint32_t what);

// ---- Drawing on the screen -------------------------------------------------------------------
// The loader draws a flat layer on top of the game. x and y go from 0 to 1 across the window,
// from the top left corner. Draw again in every frame: the layer is emptied each frame.
// Colours are 0xRRGGBBAA (red, green, blue, opacity).

LOADER_API void drawRect(float x, float y, float w, float h, uint32_t rgba);
// size: the height of the text as a part of the window's height. align: 0 left, 1 centre,
// 2 right.
LOADER_API void drawText(const char* utf8, float x, float y, float size, uint32_t rgba, int align);
// A short message in the corner of the screen for a few seconds.
LOADER_API void showNotification(const char* utf8);

// ---- About the game and the loader -----------------------------------------------------------
LOADER_API uint32_t getGameVersion();   // the build stamp of the game's program.
LOADER_API uint32_t getHookVersion();   // the loader's version as 0xMMmmpp: 0.12.0 is 0x000C00.
LOADER_API void logLine(const char* utf8);  // writes one line into ViceHook.log.

// ---- The controller --------------------------------------------------------------------------
// getPadState is not in loader.def on purpose: older ViceHook versions may not have it, and a
// plugin that imports a missing function does not load at all. pad.h looks it up while the game runs.
