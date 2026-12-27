# 09-template: a clean start for your own mod

A complete small mod to copy and make your own. It has the parts most mods need:

- a menu (**Home**, or **LB** and **D-pad up**), from `examples/common/menu.h`;
- a settings file, `mods\MyMod\MyMod.ini`, read again when you save it while playing;
- a log of its own, `mods\MyMod\MyMod.log`;
- a check when it starts: is ViceHook new enough, is this game build one the mod knows, are all game functions there. If not, it says why once and stays off;
- an unload handler, the place to put things back before a reload.

What it does as a mod is small on purpose: it shows the game's clock at the top of the screen, and its menu has `Say hello` and `Show the clock`.

Explained in [chapter 5](../../docs/05-a-menu-and-settings.md) and [chapter 10](../../docs/10-not-breaking-other-peoples-games.md).

## Make it yours

1. Copy the folder `09-template` to a new folder beside it, for example `examples\my-idea`.
2. Rename `mymod.cpp` to a name of your own, and change `mymod.cpp` and `MyMod` in the last line of `build.bat` to match.
3. In the `.cpp` file, change `MyMod` everywhere (the folder name in `files::setUp`, the file name in `g_file`, `kName`, the menu title).
4. Look for `YOUR MOD` in the file. Each one marks a place to fill in: the natives you call, your menu rows, what the mod does in each tick, what to put back.
5. Build and test as in chapter 2.

## Build

Double-click `build.bat`, or type in a command window:

```bat
cd /d C:\modding-guide\examples\09-template
build.bat
```

Result: `build\MyMod.asi`. Or build and copy in one go with `build.bat "C:\path\to\your\mods"`, or by dropping the mods folder on `build.bat`.

## Install

Copy `build\MyMod.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- About 3 seconds after loading: the game's clock `HH:MM` at the top in the middle.
- `mods\MyMod\MyMod.log` with a line `MyMod 1.0.0: game build ..., ViceHook ...: all there`, and `mods\MyMod\MyMod.ini`.
- Home: the menu `MyMod` with three rows. `Say hello` shows `Hello from MyMod.`. `Show the clock` turns the clock off and on, and the change is written into `MyMod.ini`.
- Change `greeting` in `MyMod.ini` and save: `Say hello` shows the new text.
- Change `menu_key = End`, save: End opens the menu, Home does not.
- Insert: `unloaded` in `MyMod.log` (this needs ViceHook's unload handler, since 0.10.0), then `---- loaded again (Insert) ----` and the start line again: the log goes on.

To see "stays off": add a made-up id such as `0x0000000000000001ull` to `kNatives`, build and load. The screen says `MyMod stays off: this version of the game lacks a function the mod needs`, and the log names the id. Take it out again afterwards.

## Remove

Delete `MyMod.asi` and the folder `MyMod` from the mods folder, and press Insert or restart the game.
