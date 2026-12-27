# 1. How it fits together

Before you write a mod, it helps to know which programs take part and what each one does. This chapter has no steps. It explains the words that the rest of the guide uses.

## The pieces

When you play with mods, four things work together.

1. **The game.** Its own program, unchanged.
2. **The PC build.** The program that runs the game on Windows. You start the game with it. There are several of them, made by different people. This guide works with any PC build that loads ViceHook.
3. **The mod loader.** ViceHook, a file named `ViceHook.dll`. The PC build loads it when the game starts. ViceHook then loads the mods. It also gives the mods what they need: a way to call the game's functions, to read keys and controllers, and to draw on the screen.
4. **The plugins.** Your mods. A plugin is a file that ends in `.asi`. Inside it is a normal Windows DLL (a library of program code that another program loads), only with another ending.

The folder that holds `ViceHook.dll` is the **mods folder**. ViceHook loads every `.asi` file in it. It does not look into folders inside it.

```text
 you start the PC build
        |
        v
 the PC build runs the game, and loads mods\ViceHook.dll
        |
        v
 ViceHook loads every mods\*.asi  (your plugin, Dragon Mode, a menu, ...)
        |
        v
 each plugin's script runs once per frame, beside the game's own scripts
```

ViceHook can also run mods written in Lua, a small scripting language. This guide uses C++ plugins, because they can do everything, also the things Lua cannot reach, like drawing your own 3D model.

**If you have made plugins for another game before:** the frame is the one you know from other script hooks. `scriptRegister` in `DllMain`, a script that loops and calls `scriptWait` (ViceHook's own SDK also calls it `WAIT`), a keyboard handler, natives called by a 64-bit id. Three things differ. A handle and a position are 16 bytes each, not 4 and 12. The ids belong to this game only: a list of ids made for another game means nothing here. And Insert loads every plugin again while the game runs, so your plugin must put back what it changed (chapter 4). [Recipes at a glance](recipes.md) takes you to the code for common jobs.

## What happens when a plugin loads

ViceHook does these steps for each `.asi` file (from ViceHook's documentation):

1. It copies the file to a folder under `%TEMP%\ViceHook` and loads the copy. So the file in the mods folder is never locked, and you can build a new one over it while the game runs.
2. Windows calls the plugin's `DllMain` function. Here the plugin tells ViceHook which function is its **script**. It must do nothing else here: no game functions, no waiting.
3. On the next frame in which the game runs its scripts, the plugin's script starts.

## The script and its tick

The game has scripts of its own. They run on one thread (one line of work inside the program), one after the other, once per frame. ViceHook adds the scripts of the plugins to that line.

Your script is a function with a loop that never ends. Each pass through the loop is one **tick**. At the end of each tick, the script calls `scriptWait`. That gives the frame back to the game. The script goes on in the next frame, right after the `scriptWait`.

```cpp
// A part, not a whole plugin: the shape of every script.
void scriptMain() {
    for (;;) {
        // look at the game, react to keys, draw text ...
        scriptWait(0);   // 0: go on in the next frame
    }
}
```

Three things follow from this. They matter for every mod.

- **While your script runs, the game waits.** A tick must be short. If a job takes long, split it and call `scriptWait(0)` in between.
- **A script that never calls `scriptWait` freezes the game.** ViceHook's documentation says the game ends itself after 30 seconds without a frame, and `ViceHook.log` names a script that has not waited for 2, 15 and 25 seconds.
- **Two scripts never run at the same moment.** So a plugin's scripts can share variables without a lock.

`scriptWait(1000)` makes the script sleep for at least a second. Use it for work that does not need every frame.

## Game functions (natives)

The game's scripts do their work by calling functions of the game: "where is the player", "make it rain", "put this car here". Modders call these functions **natives**. Each one has a 64-bit number, its **id**. The game knows them by that id.

ViceHook lets your script call natives too. The names, like `PLAYER_PED_ID` or `GET_ENTITY_COORDS`, are not in the game. People found out what each id does and wrote names for them into a shared database. ViceHook's `natives.h` lists them, and marks how sure its authors are about each one.

Rules for natives, from ViceHook's documentation:

- Call them only from your script, not from `DllMain` and not from a keyboard handler.
- If a native crashes on what you gave it, ViceHook catches that, the answer is zero, and the log names the native.
- A native that does not exist in this build of the game also answers zero.

Things in the game world, like people, cars and objects, are passed around as **handles**. A handle is a small value that stands for one thing in the world. You cannot look inside it. You keep it and give it back to other natives. Chapter 4 is about natives and handles.

## Drawing

The game's scripts have no functions for drawing text or boxes on the screen. So ViceHook draws a flat layer on top of the game, and gives plugins `drawText`, `drawRect` and more. Everything you draw is gone in the next frame, so a script draws again in every tick.

A 3D thing in the world, like Dragon Mode's dragon, is much harder. The plugin has to add its own drawing to the game's picture, with depth and shadows, through Direct3D 12 (the part of Windows that the PC build uses to talk to the graphics card). Chapter 8 explains it, and is honest about how hard it is.

## How Dragon Mode fits in

[Dragon Mode](https://github.com/PidgeonLover69/dragon-mode) is one plugin, `DragonMode.asi`, with a folder of its own beside it. Its source in `src/` has two halves:

- **The script half** (`plugin.cpp`, `dragon.cpp`, `game.cpp`, `menu.cpp`, `settings.cpp`). It runs as a script with a tick, like the examples in this guide. It reads the keys and the controller, calls natives to move the player, the camera, the fire and the people around, draws its menu with ViceHook's drawing functions, and reads its settings file.
- **The drawing half** (`drawing.cpp` and `src/render/`). It draws the dragon model into the game's picture, with its own shadows, through Direct3D 12. This half does not use ViceHook for drawing.

You can make many good mods with the script half alone. Chapters 3 to 6 stay there.

## What a mod can do, and what it cannot

| A plugin can | Notes |
|---|---|
| Call the game's natives | Move the player, spawn cars, change time and weather, start effects. Chapter 4 |
| Read keys and controllers | Through ViceHook. Chapter 3 |
| Draw text, boxes and pictures on top of the game | Through ViceHook. Chapter 3 and 5 |
| Keep its own files | A settings file and a log in its own folder. Chapter 5 |
| Draw its own 3D model into the world | Hard, and tied to how the PC build draws. Chapter 8 |
| Read and write the game's memory | Possible, and risky: it breaks with another version. Chapter 10 |

| A plugin cannot, or should not | Why |
|---|---|
| Work in online play | This guide is for offline single player. ViceHook stays off when it finds anti-cheat software |
| Assume one version of the game forever | Another version can move or change everything. Chapter 10 shows how to stay off when the version does not match |
| Change the game's files | That needs other tools. This guide does not cover it |
| Undo what the game saved | The game saves by itself, also while mods run. Make a copy of your saves first (chapter 2) |

## Words used in this guide

The words above, and the C++ words the examples use, are on one page: [Words](glossary.md).

## Try this

1. Open your mods folder: the folder that holds `ViceHook.dll`.
2. Open `ViceHook.log` in it with Notepad. ViceHook writes a new one every time the game starts.
3. Find the first line. It names ViceHook's version.
4. Find the line that starts with `ready:`. If it is there, ViceHook works. It also names the key that loads the plugins again (Insert, unless someone changed it).
5. Find the lines that start with `plugin`. Each one names a plugin that was loaded.

## When it does not work

- **There is no `ViceHook.log`, or it is old.** The PC build did not load ViceHook. ViceHook's [install page](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/install.md) says where the mods folder is for each PC build and what to turn on.
- **The log says `UNKNOWN build`.** Your game is a version ViceHook does not know. Plain natives may still work, but parts of ViceHook stay off. Mods that need one exact version, like Dragon Mode, say so on screen and stay off.
- **The log says ViceHook stays off because of anti-cheat software.** ViceHook only works offline, in single player. There is no setting to change that.
- **There are two `ViceHook.dll` files.** Only one runs. The log names the other one. Remove it.
