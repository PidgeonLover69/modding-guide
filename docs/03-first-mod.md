# 3. Your first mod

In this chapter you write two small mods. The first puts a line of text on the screen. The second reacts to a key and a controller button and calls a function of the game. Both are in `examples/`, ready to build. Here you read them line by line, then change them.

You need chapter 2 done: the build tools installed, and `01-hello` built and loaded once.

## Part 1: A line on the screen

This is `examples/01-hello/hello.cpp`, the whole file:

```cpp
// Hello: a line of text at the top of the screen, and one line in ViceHook.log.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// It calls no game function at all, so it is a good first test that building and loading work.
// docs/03-first-mod.md explains it line by line.
#include <stdio.h>

#include "loader.h"

namespace {

// The script. The loader starts it on the next frame after the plugin was loaded, and it runs
// until the game closes or the plugins are loaded again (Insert).
void scriptMain() {
    // One line in ViceHook.log, so that you can see the plugin started.
    const uint32_t hook = getHookVersion();   // 0xMMmmpp
    char line[160];
    snprintf(line, sizeof line, "Hello: started. Game build %u, ViceHook %u.%u.%u", getGameVersion(),
             (hook >> 16) & 0xFF, (hook >> 8) & 0xFF, hook & 0xFF);
    logLine(line);
    showNotification("Hello: the mod is loaded");

    const ULONGLONG start = GetTickCount64();
    for (;;) {   // one pass of this loop per frame: the script's tick
        const unsigned seconds = unsigned((GetTickCount64() - start) / 1000);
        snprintf(line, sizeof line, "Hello from my first mod. It has run for %u s.", seconds);

        // A dark box with the text on it, near the top left corner. Both must be drawn again
        // in every frame, or they vanish.
        drawRect(0.02f, 0.02f, 0.34f, 0.04f, 0x101418C0);   // x, y, width, height, colour
        drawText(line, 0.03f, 0.027f, 0.022f, 0xFFFFFFFF, 0);  // left aligned, white

        scriptWait(0);   // give the frame back to the game; go on in the next frame
    }
}

}  // namespace

// Windows calls DllMain when the plugin is loaded and unloaded. Only register here:
// no game functions, no waiting.
BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
    }
    return TRUE;
}
```

### What each part does

**`#include "loader.h"`** brings in the declarations of ViceHook's functions: `scriptRegister`, `drawText` and the others. The file is in `examples/common`. `build.bat` tells the compiler to look there (`/I..\common`). `<stdio.h>` is the C library's file for `snprintf`, which writes numbers into text.

**`DllMain`** is the function that Windows calls when it loads or unloads a DLL. Every plugin has one. `reason` says why it is called:

- `DLL_PROCESS_ATTACH`: the plugin was just loaded. `scriptRegister(module, scriptMain)` tells ViceHook that `scriptMain` is this plugin's script. `module` is the plugin's own handle in Windows; ViceHook uses it to know whose script it is. `DisableThreadLibraryCalls` only tells Windows that this plugin does not need a call for every new thread.
- `DLL_PROCESS_DETACH`: the plugin is about to be unloaded, for example when you press Insert. `scriptUnregister(module)` ends its script.

Do nothing else in `DllMain`. Natives do not work there, and waiting there can lock up the game.

**`scriptMain`** is the script. ViceHook starts it on the next frame after the plugin was loaded. Before the loop it does three things once:

- `getHookVersion()` gives ViceHook's version as one number, written in hexadecimal as `0xMMmmpp`: major, minor and patch, one byte each. So `0x000C00` is 0.12.0. The `>> 16`, `>> 8` and `& 0xFF` take the three bytes apart.
- `getGameVersion()` gives the build stamp of the game's program: a number that tells which version of the game runs.
- `logLine` writes the line into `ViceHook.log`. `showNotification` shows a short message in the corner of the screen for a few seconds.

**The loop** runs once per frame. Each pass is one tick (chapter 1):

- `GetTickCount64()` is a Windows function that counts milliseconds. The difference to `start`, divided by 1000, is the number of seconds the script has run.
- `drawRect(x, y, width, height, colour)` draws a filled box. `drawText(text, x, y, size, colour, align)` draws text.
- `scriptWait(0)` gives the frame back to the game. The loop goes on in the next frame.

### Positions, sizes and colours

ViceHook draws on a flat layer over the whole game window.

- **x and y** go from 0 to 1. `x = 0` is the left edge, `x = 1` the right edge. `y = 0` is the top, `y = 1` the bottom. So `0.02, 0.02` is near the top left corner, on any screen size.
- **Width and height** of a box are in the same units: `0.34` is a bit more than a third of the window's width.
- **Text size** is the height of the text as a part of the window's height. `0.022` is about 24 pixels on a 1080-pixel-high screen.
- **align**: `0` left (x is where the text starts), `1` centre (x is the middle), `2` right (x is where it ends).
- **Colours** are written as `0xRRGGBBAA`: two hexadecimal digits each for red, green, blue and opacity, from `00` to `FF`. Hexadecimal counts with sixteen digits, 0 to 9 and then A to F, so `FF` is 255, the most; `0x` in front only says that a number is written this way. `0xFFFFFFFF` is white and fully visible. `0x101418C0` is nearly black and a bit see-through. `0xFF0000FF` would be red.

The layer is emptied in every frame. That is why the box and the text are drawn inside the loop. If you draw them only once, they flash for one frame and are gone.

## Part 2: A button that does something

This is `examples/02-button/button.cpp`, the whole file:

```cpp
// Button: press F9, or hold LB and press D-pad left on a controller, to fill up your health.
// A line at the top of the screen shows your health, so you see the change.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// docs/03-first-mod.md explains it line by line.
#include <stdio.h>

#include "loader.h"
#include "natives.h"
#include "pad.h"

namespace {

const DWORD kKey = VK_F9;                                   // the keyboard key
const uint16_t kCombo = keys::kLB | keys::kDpadLeft;        // the controller buttons, held together

// Set by the keyboard handler, read and cleared by the script. The loader calls keyboard
// handlers on the script thread, between two passes of the script, so a plain bool is enough.
bool g_keyPressed = false;

// Called once for every key that goes down or up. Only take note here: game functions must
// not be called from a keyboard handler.
void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if (key == kKey && !wasDownBefore && !isUpNow) g_keyPressed = true;   // a fresh press, not a repeat
}

// What the button does. Runs in the script, so game functions are fine here.
void fillHealth() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!me.valid() || !ENTITY::DOES_ENTITY_EXIST(me) || ENTITY::IS_ENTITY_DEAD(me)) {
        showNotification("Button: not now");
        return;
    }
    const int most = ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE);
    ENTITY::SET_ENTITY_HEALTH(me, most, Entity{}, FALSE, FALSE);
    showNotification("Button: health filled up");
}

void scriptMain() {
    logLine(pad::available() ? "Button: started, keyboard and controller"
                             : "Button: started, keyboard only (this ViceHook has no getPadState)");
    bool comboBefore = false;   // was the combination held in the last frame?
    char line[128];
    for (;;) {
        // The controller: act once when both buttons are held, not again until they are let go.
        // pad::read answers false while another program is in front.
        pad::State p;
        const bool combo = pad::read(&p) && (p.buttons & kCombo) == kCombo;
        if (combo) blockGameInput(VH_BLOCK_PAD_NAV);   // this frame, the game does not see the D-pad
        const bool comboPressed = combo && !comboBefore;
        comboBefore = combo;

        if (g_keyPressed || comboPressed) {
            g_keyPressed = false;
            fillHealth();
        }

        // The line on the screen, drawn again in every frame.
        const Ped me = PLAYER::PLAYER_PED_ID();
        if (me.valid()) {
            snprintf(line, sizeof line, "Health %d of %d.  F9 or LB + D-pad left fills it up.",
                     ENTITY::GET_ENTITY_HEALTH(me), ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE));
            drawRect(0.02f, 0.02f, 0.38f, 0.04f, 0x101418C0);
            drawText(line, 0.03f, 0.027f, 0.022f, 0xFFFFFFFF, 0);
        }
        scriptWait(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        keyboardHandlerRegister(onKey);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(onKey);
        scriptUnregister(module);
    }
    return TRUE;
}
```

It uses three more headers from `examples/common`:

- `natives.h`: the few game functions that the examples call, each with its id.
- `call.h`: the code that makes such a call. `natives.h` uses it.
- `pad.h`: reads the controller. It includes `keys.h`, which names the buttons (`keys::kLB`, `keys::kDpadLeft`) and the keys.

### The keyboard handler

`keyboardHandlerRegister(onKey)` in `DllMain` asks ViceHook to call `onKey` for every key that goes down or up while the game window is in front.

- `key` is a Windows **virtual-key code**: a number for each key. Windows names them `VK_F9`, `VK_SPACE`, `VK_LEFT` and so on. For letters and digits the code is the character itself, like `'K'` or `'5'`. Microsoft's page "Virtual-Key Codes" lists them all.
- `wasDownBefore` is TRUE when the key was already held, so this call is a repeat. `isUpNow` is TRUE when the key was let go.
- `!wasDownBefore && !isUpNow` is therefore a fresh press.

The handler only sets `g_keyPressed`. It does not heal the player itself, because game functions must not be called from a keyboard handler. The script sees the flag in its next tick and does the work there. ViceHook calls the handlers on the script thread, between two ticks, so a plain `bool` is safe here.

`keyboardHandlerUnregister(onKey)` in `DLL_PROCESS_DETACH` removes the handler again before the plugin is unloaded.

ViceHook also sends the controller's buttons to keyboard handlers, as the codes `VK_GAMEPAD_A` and so on. This example reads the controller through `pad.h` instead, which gives the sticks and triggers too.

### Calling the game

`fillHealth` calls four natives:

- `PLAYER::PLAYER_PED_ID()` gives the handle of the person you play. In the game's words, a person is a **ped**.
- `ENTITY::DOES_ENTITY_EXIST(me)` and `ENTITY::IS_ENTITY_DEAD(me)` check that the handle is good and the player is alive. Check before you act: a handle can be empty, or stand for something that is gone.
- `ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE)` gives the most health the player can have.
- `ENTITY::SET_ENTITY_HEALTH(me, most, Entity{}, FALSE, FALSE)` sets it. The last three arguments are passed the way ViceHook's own template passes them. `Entity{}` is an empty handle: nobody.

An **entity** is anything in the game world that has a place: a ped, a car, an object. So the `ENTITY` functions work on all of them.

How a call works inside, in `call.h`: `nativeInit(id)` starts it, `nativePush64` adds each argument as an 8-byte **cell**, and `nativeCall` runs it and gives back the result cells. A handle or a position takes two cells, everything else one. You do not need to touch this. To call another native, you add one line to `natives.h` (see "Finding another native" below).

### The controller

`pad::read(&p)` fills `p` with the controller's state, and answers false when there is no controller, or when another program is in front of the game. (ViceHook passes on the controller also while the game is only visible behind another window; a player typing there should not fill their health by accident.) `p.buttons` holds one bit for each button. `keys.h` names them `keys::kLB`, `keys::kDpadLeft` and so on; they are the same numbers that Windows itself uses for controllers (XInput).

- `(p.buttons & kCombo) == kCombo` is true while both LB and D-pad left are held.
- `combo && !comboBefore` is true only in the first frame of that. Without it, the health would be filled in every frame while you hold the buttons.
- `blockGameInput(VH_BLOCK_PAD_NAV)` keeps the D-pad, A and B from the game for this one frame. So the game does not also react to D-pad left while LB is held. LB itself still reaches the game.

`pad.h` asks ViceHook for `getPadState` while the game runs instead of importing it, because ViceHook has it only since version 0.6.0. A plugin that imports a function ViceHook does not have is not loaded at all (the log says `Windows error 127`). This way the plugin still loads on an older ViceHook and just works with the keyboard only. The log line `Button: started, ...` says which. The same idea, for any ViceHook function, is in `examples/common/newer.h`.

### The line on the screen

In every tick the script reads the player's health and draws it, the same way as in part 1. So when you press F9, you see the number jump to the most.

## Finding another native

ViceHook's `natives.h` lists every native its authors know, sorted into groups like `PLAYER`, `ENTITY` or `VEHICLE`. It is in ViceHook's repository at `sdk/inc/natives.h`, and in its release zip under `SDK`. Each line looks like this:

```cpp
// A part: one line from such a list.
static inline int GET_ENTITY_HEALTH(Entity p0) { return vh::invoke<int>(0x158C3F087DC97878ull, p0); }
```

The comment line above each native says how sure its authors are: `verified-high` or `verified-medium` means it was checked in the game. `corroborated` means the name comes from other people's work and fits the game's own order, but what it does was not checked; most natives in the examples are of this kind. `guide` means a name nobody checked. Prefer checked ones, and try the others in ViceHook's console first. Chapter 4 has the whole list of these words.

To use one in the examples:

1. Copy its name, its id (the `0x...ull` number), the result type and the argument types.
2. Add a line to `examples/common/natives.h` in the same form as the others, with `game::call<ResultType>(id, arguments...)`.
3. The names and ids come from a database under CC BY 4.0. If you publish your mod, credit it, as this guide does in `CREDITS.md`.

You can also include ViceHook's own `natives.h` in your mod instead, with all natives at once. Then you build against ViceHook's SDK. Chapter 4 shows both ways.

## Try this

1. **Another key.** In `button.cpp`, change `VK_F9` to `VK_F10`. Build, copy, press Insert. Now F10 fills your health. Change the text in the line on the screen too.
2. **Half, not full.** In `fillHealth`, set the health to `most / 2`. What happens when your health is already above half?
3. **Where am I?** Add a second line under the first, with your position. `ENTITY::GET_ENTITY_COORDS(me, FALSE)` gives a `Vector3`. In `snprintf`, `%.1f` writes a number with one digit after the point; pass each one as `double(pos.x)`, so the compiler does not warn:

   ```cpp
   // A part: inside the loop, after the first line is drawn.
   const Vector3 pos = ENTITY::GET_ENTITY_COORDS(me, FALSE);
   snprintf(line, sizeof line, "x %.1f   y %.1f   z %.1f", double(pos.x), double(pos.y), double(pos.z));
   drawText(line, 0.03f, 0.077f, 0.022f, 0xFFFFFFFF, 0);
   ```
4. **A different colour.** Make the box dark blue: `0x102040C0`.

## When it does not work

- **The key does nothing.** The game window must be in front. ViceHook passes no keys to plugins while its own console is open. Another mod may use the same key: try another one. Keys also do not reach plugins that ask Windows directly: while a menu keeps the keyboard from the game, Windows answers "no key pressed" for the whole game. That is why the examples use ViceHook's keyboard handler.
- **The controller does nothing.** Look in `ViceHook.log` for `Button: started, keyboard only`. Then your ViceHook is older than 0.6.0 and has no `getPadState`, and only the keyboard works. If it says `keyboard and controller`, check that the game window is in front, hold LB, then press D-pad left while LB is still held.
- **LB opens something in the game.** The game still sees LB. Chapter 5 shows how to keep buttons from the game, and how to let players choose their own buttons.
- **The line shows `Health 0 of 0`.** The game functions answered zero. A native that does not exist in this version of the game answers zero, and so does a call that ViceHook refused or caught. `ViceHook.log` says when it refused or caught one.
- **Nothing is drawn.** Check that `drawRect` and `drawText` are inside the loop, before `scriptWait(0)`. Check the colour: `00` as the last two digits means fully see-through.
- **The game freezes.** Your loop has a path without `scriptWait`. Every pass must reach it.
- **The game goes on, but your mod stopped.** ViceHook catches a crash in a plugin's script, stops that script and writes a line with `faulted` and the place, like `Button.asi+0x1A2B`. After the third fault it switches the plugin off. Fix the fault, build, and press Insert.
- **`error C2065: 'VK_F10': undeclared identifier`** or a similar compile error. Check the spelling, upper and lower case included. The first error in the list is the one to fix; the others often follow from it.
- **Still nothing.** [When nothing happens](nothing-happens.md) goes through every check in order.
