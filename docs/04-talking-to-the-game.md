# 4. Talking to the game

In chapter 3 you called four game functions to fill up the player's health. This chapter is about all the others: how a call works, how to find the right function, how to keep hold of the things in the world, how to wait for the game without freezing it, and how to leave the game as you found it. At the end are seven small recipes you can paste into a plugin.

The examples [03-spawn](../examples/03-spawn), [04-weather](../examples/04-weather), [05-camera](../examples/05-camera), [10-places](../examples/10-places) and [11-follow](../examples/11-follow) belong to this chapter.

## How a call works

A game function (a native) is known by its 64-bit id. `examples/common/natives.h` gives each one the examples use a name and argument types, like this line:

```cpp
// A part: one line of examples/common/natives.h.
inline float GET_ENTITY_HEADING(Entity entity) { return game::call<float>(0x91D0AAF83DCF226Aull, entity); }
```

`game::call<float>(id, arguments...)` (in `call.h`) hands the id and the arguments to ViceHook, which calls the game. What you need to know about the arguments:

- **Every argument is one or two 8-byte cells.** A whole number, a `float`, a `BOOL` or a `Hash` is one cell. A handle (`Entity`, `Ped`, `Vehicle`) and a position (`Vector3`) are two. `call.h` does this for you.
- **The type must be right.** `1` and `1.0f` are different cells. A `float` where the game wants a whole number gives it a strange number, not an error.
- **A pointer is one cell.** Some natives write their answer into memory you give them. That memory must be aligned to 16 bytes: write `alignas(16)` before the variable. `MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD` in `natives.h` is such a native, and recipe 1 below uses it the right way.
- **Angles are in radians**, not degrees: a full turn is 6.283 (2 times pi), a quarter turn 1.571. A heading of 0 faces north, and it grows to the left.
- **A wrong call does not crash the game, mostly.** When a native crashes on what you gave it, ViceHook catches that, the answer is zero, and `ViceHook.log` names the native. After three crashes in a row ViceHook does not call it again until the game restarts (from ViceHook's documentation). Some wrong calls do harm without crashing, so do not count on this.

You can also use ViceHook's own `natives.h` instead of the examples' small one. It has every native ViceHook knows, about 6,800, in its release zip under `SDK\inc`, with its `main.h` for ViceHook's functions. Then you build against ViceHook's SDK, as its own plugin template does. The examples keep their own small files so that you can see every line and need nothing else.

## Finding the right native

About half of the natives have names; people found out what they do and wrote the names into a shared database. To look one up:

- **ViceHook's [natives page](https://vicehook.com/natives.html)** lists all of them. Search for a word, like `WEATHER` or `CAM_`.
- **ViceHook's console** in the game: `find WEATHER` lists names, `info SET_CLOCK_TIME` shows one, and you can call one right there to see what it does. ViceHook's [console page](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/console.md) shows how.
- **ViceHook's `natives.h`**: open it in Notepad and search.

Each native has a word that says how sure its name is. The ones you meet most:

| Word | What it means |
|---|---|
| `verified-high`, `verified-medium` | Checked in the game by what it does |
| `corroborated` | A name from other people's work. It sits where the game's own order says it should, but what it does was not checked |
| `guide` | A name nobody checked |
| `unnamed` | No name yet, only `_0x` and the id |

So test a `corroborated` or `guide` native in the console before you build a mod on it. The examples write the word on each line of their `natives.h`.

Three more things to know:

- **Copy the arguments from the list.** Many natives take more or fewer arguments than you would guess, and lists of ids made for other games mean nothing here.
- **Check that the native is there.** `nativeExists(id)` is TRUE when this version of the game has it. Ask it from your script, not from `DllMain`. A native that is missing answers zero, so a mod that needs it should say so and stay off (chapter 10, and `examples/09-template`).
- **Some answers are wider than the list says.** ViceHook's list types the model of an entity (`GET_ENTITY_MODEL`) as a 32-bit `Hash`, but models in this game have 64-bit keys, and ViceHook's own code reads all 64 bits. The examples' `natives.h` does the same.

## Handles and entities

An **entity** is anything in the world with a place: a person (a **ped**), a vehicle or an object. Natives hand them to you as **handles** (chapter 1). Rules for handles:

- **Keep the handle, not a copy of what it showed.** A position you read is old in the next frame. Read it again when you need it.
- **Check before you use it.** `ENTITY::DOES_ENTITY_EXIST(h)` is FALSE when the thing is gone: the game clears away people and cars that are far from you. An empty handle (all zero, `h.valid()` is false) means "nothing".
- **What your plugin makes belongs to it.** The game does not clear it away. That is good while you need it and bad when you forget it.
- **There is a limit.** ViceHook's documentation measured that the game stops a script at 120 peds or 98 vehicles that it owns, and all plugins count as one script together. ViceHook's `spawnVehicle` then refuses at once, with a line in the log.
- **Let go when you are done.** Either delete it (`ENTITY::DELETE_ENTITY(&h)`, only for things you made), or hand it back to the game (`ENTITY::SET_VEHICLE_AS_NO_LONGER_NEEDED(&h)`), which clears it away when you are far. Both take a pointer to the handle, as ViceHook's own code passes them. `examples/03-spawn` does both: it deletes its cars, but hands back the one you sit in.

The player is a ped like any other. `PLAYER::PLAYER_PED_ID()` gives its handle, and it can change, for example when the game switches characters. Ask for it again in every tick instead of keeping it from the start.

## Making things

The game has no simple native that makes a car or a person in one call. Its own natives for that run over several frames. ViceHook gives plugins functions that do the whole job: `spawnVehicle`, `spawnPed` and `spawnObject`, since ViceHook 0.3.0. The examples look `spawnVehicle` up at run time and say so when it is missing. Each takes the game's 64-bit model key, a position, for cars and people a heading, and waits a few frames for the thing to appear.

Where does a model key come from? You can copy one from something that is already in the world: `ENTITY::GET_ENTITY_MODEL(car)` gives the key of a car. That is what `examples/03-spawn` does, so it needs no list of the game's models. ViceHook's console shows the key of the car you sit in too (`GET_ENTITY_MODEL veh`), and ViceHook's documentation explains how keys are made from model names.

Because `spawnVehicle` waits, call it only from your script: never from a keyboard handler, never from an unload handler.

### Moving what you made, tick by tick

A thing you made can also be moved in every tick. `examples/11-follow` makes a copy of your car and lets it follow you. Its steering is arithmetic in a file of its own, `steer.h`: each tick it reads where the car and the player are, works out a speed toward the player that ends 8 metres away, and gives it to the car:

```cpp
// A part: the end of steerCar in examples/11-follow/follow.cpp.
if (a.vx != 0 || a.vy != 0) {
    Vector3 rotation = ENTITY::GET_ENTITY_ROTATION(g_car, 2);
    rotation.z = a.heading;
    ENTITY::SET_ENTITY_ROTATION(g_car, rotation, 2, FALSE);
}
ENTITY::SET_ENTITY_VELOCITY(g_car, Vector3{a.vx, a.vy, vz});
```

`vz`, the speed up or down, is the car's own: the change of its height since the last tick, divided by the time since then. Measure that time with `QueryPerformanceCounter`. `GetTickCount64` moves in steps of about 16 milliseconds, so between two ticks it often says that no time passed. So it still falls and climbs hills by itself. Three things here were found in the game, not in any list. `SET_ENTITY_HEADING` also puts a car level, so on a slope it would lose its tilt; that is why the code changes only the heading in the rotation it has. With `TRUE` as the last value its wheels sank into the road; with `FALSE` they stay on it. And the speed comes last: set before the rotation, it was gone again and the car stood still. The same shape works for anything you steer: read, work out, set, in every tick, and stop when the player is gone or dead.

## Waiting for things to load

The game loads the world around the player as you move. Far from where you are, the ground may not be there yet. Put the player there and they fall through it.

The way out is always the same: ask, then look again in each tick until it is there, with a time limit, and keep the game running meanwhile.

```cpp
// A part: wait up to 5 seconds for the ground around `who`, without freezing the game.
for (int i = 0; i < 50 && !ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(who); ++i) scriptWait(100);
```

`scriptWait(100)` gives the frame back to the game and comes back about 0.1 seconds later. So this loop lets the game run for up to 5 seconds. Meanwhile your script does nothing else; that is fine for a short wait. For a longer one, keep a time in a variable and look once per tick in your normal loop, so that your mod still draws and reacts. `examples/10-places` waits that way: `goToNext` holds the player in the air and notes a time, and `arrive` looks once per tick whether the ground is there or the time is up.

Never wait in `DllMain`, in a keyboard handler or in an unload handler. `scriptWait` does nothing there, and a loop around it never ends.

## The tick budget

While your tick runs, the game waits for it (chapter 1). Every plugin's tick adds to the time of a frame. At 60 frames a second, a frame has 16.7 milliseconds for everything: the game, its drawing and all mods.

- **Aim far below 1 millisecond a tick.** ViceHook names a plugin in `ViceHook.log` once when it takes more than 5 ms of a frame (from its documentation).
- **A native call costs a little.** A few dozen per tick are fine. A few thousand are not. Look at what you call in a loop.
- **Spread slow work out.** Do a search of the whole area every half second, not every tick. Keep the answer in a variable and use it in between.
- **Measure.** `QueryPerformanceCounter` (a Windows function, see `examples/08-fly`) gives the time to a millionth of a second: read it at the start and the end of your tick. Dragon Mode writes its own cost into its log every 10 seconds; search for `ms a frame` in its `src/dragon.cpp`. ViceHook's function `setPerfLog` makes ViceHook write the share of a frame that each plugin takes into its log every 10 seconds (ViceHook's [compatibility page](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/cpp-compatibility.md) shows it).

## Cleaning up

When you press Insert, ViceHook unloads every plugin and loads it again (chapter 2). It takes back what plugins gave ViceHook: key handlers, input holds, menus, sounds, drawing. It does not take back what a plugin did in the game with natives (from ViceHook's documentation):

| Left behind after a reload | What to do |
|---|---|
| Cars, people and objects you made | Delete them, or hand them back to the game |
| A setting of the player you changed (frozen, can't be hurt, no collision) | Set it back |
| A camera of your own | Give the game's camera back |
| The weather or the clock you set | Let the game choose again |
| Memory you wrote yourself | Write the old value back |
| Threads you started | Stop them in `DLL_PROCESS_DETACH`, before the DLL is gone |

The place for this is an **unload handler**: a function that ViceHook calls once, just before a reload unloads your plugin. It runs on the script thread, so natives work in it. It must not wait. It does not run when the game closes, because then there is nothing to clean up. ViceHook has it since version 0.10.0. The examples look it up at run time through `newer.h`, so that they still load on an older ViceHook:

```cpp
// A part: in DllMain, when the plugin is loaded. cleanUp is your own function.
if (const newer::UnloadHandlerRegister f = newer::unloadHandlerRegister()) f(module, cleanUp);
```

Write your clean-up so that it also works when there is nothing to clean up, and when the player is gone. Every example from 03 on that changes the game has one: look for `onUnload`. (07-settings changes nothing in the game, so it needs none.)

For a ViceHook without unload handlers, the same examples also leave a note while something is changed (`examples/common/note.h`). When the plugin starts again after Insert, it finds the note and cleans up then. Chapter 6 explains how it works.

## Recipes

Each recipe is one task, written as a few functions. They are parts: paste one into the frame below, and call its function where the frame says. Every native in them is in `examples/common/natives.h`; every ViceHook function in `loader.h` or `newer.h`.

The frame is a whole plugin. Make a folder beside the examples, for example `examples\recipes`, save this as `recipes.cpp`, and make a `build.bat` beside it with this one line:

```bat
call "%~dp0..\common\build-plugin.bat" "%~dp0" Recipes recipes.cpp %*
```

```cpp
// Recipes: a frame for the recipes of chapter 4. F7 calls the recipe; Shift + F7 calls its
// second function, if it has one. MIT License, see LICENSE in the root of this repository.
#include <stdio.h>

#include "files.h"
#include "hash.h"
#include "input.h"
#include "natives.h"
#include "newer.h"

namespace {

// ---- Paste one recipe here. ----

void onUnload() {
    // ---- If the recipe has a clean-up function, call it here. ----
}

void scriptMain() {
    for (;;) {
        input::frame();
        if (input::pressed(keys::kF1 + 6)) {  // F7
            if (input::down(keys::kShift)) {
                // ---- The recipe's second function here, if it has one. ----
            } else {
                // ---- The recipe's function here. ----
            }
        }
        scriptWait(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        files::setUp(module, L"Recipes");  // the folder mods\Recipes, for recipe 7
        if (const newer::UnloadHandlerRegister f = newer::unloadHandlerRegister()) f(module, onUnload);
        keyboardHandlerRegister(input::onKey);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(input::onKey);
        scriptUnregister(module);
        files::shutDown();
    }
    return TRUE;
}
```

### Recipe 1: Teleport to a saved spot

`saveSpot` remembers where you stand. `goToSpot` puts you back there, or the car you drive with you in it. Far away, the ground may not be loaded yet, so the player is held in the air until it is, at most 5 seconds. Call `saveSpot` on Shift + F7, `goToSpot` on F7, and `letGo` in `onUnload`: if you press Insert during those 5 seconds, the player must not stay frozen.

```cpp
// A part: recipe 1, teleport to a saved spot.
Vector3 g_spot;
float g_spotHeading = 0;
bool g_haveSpot = false;
Entity g_held;  // what hangs in the air while the ground loads

void saveSpot() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    g_spot = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    g_spotHeading = ENTITY::GET_ENTITY_HEADING(me);
    g_haveSpot = true;
    showNotification("Spot saved");
}

void letGo() {
    if (g_held.valid() && ENTITY::DOES_ENTITY_EXIST(g_held)) ENTITY::FREEZE_ENTITY_POSITION(g_held, FALSE);
    g_held = Entity{};
}

void goToSpot() {
    if (!g_haveSpot || g_held.valid()) return;
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vehicle car = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
    g_held = car.valid() ? car : me;  // move the car, and the player in it goes along
    ENTITY::FREEZE_ENTITY_POSITION(g_held, TRUE);
    ENTITY::SET_ENTITY_COORDS(g_held, g_spot, FALSE, FALSE, FALSE, FALSE, -1.0f);
    STREAMING::REQUEST_COLLISION_AT_COORD(g_spot);
    for (int i = 0; i < 50 && g_held.valid() && !ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(g_held); ++i) scriptWait(100);
    if (!g_held.valid()) return;  // the unload handler let go meanwhile
    ENTITY::SET_ENTITY_HEADING(g_held, g_spotHeading);
    letGo();
}
```

`SET_ENTITY_COORDS` with `FALSE, FALSE, FALSE, FALSE, -1.0` is how ViceHook's own cookbook calls it. To teleport to a place without knowing its height, ask the game for the ground first; `examples/08-fly` has a function `groundBelow` that does. `examples/10-places` is the full version: up to ten places, kept in a file, and a wait that does not stop the mod.

### Recipe 2: Spawn a vehicle

A copy of the car you sit in, 5 metres to your right. `examples/03-spawn` is the full version: it remembers the model, keeps up to 10 cars and removes them again.

```cpp
// A part: recipe 2, a copy of the car you sit in, beside you.
Vehicle g_made;

void removeMade() {
    if (g_made.valid() && ENTITY::DOES_ENTITY_EXIST(g_made)) ENTITY::DELETE_ENTITY(&g_made);
    g_made = Vehicle{};
}

void spawnBeside() {
    const newer::SpawnVehicle spawn = newer::spawnVehicle();
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vehicle mine = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
    if (!spawn || !mine.valid()) {
        showNotification(spawn ? "Sit in a car first" : "This ViceHook has no spawnVehicle");
        return;
    }
    removeMade();  // one at a time
    const Vector3 place = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(mine, Vector3{5.0f, 0.0f, 0.0f});
    if (!spawn(ENTITY::GET_ENTITY_MODEL(mine), place, ENTITY::GET_ENTITY_HEADING(mine), &g_made))
        showNotification("The game made no car: see ViceHook.log");
}
```

Call `spawnBeside` on F7, `removeMade` on Shift + F7 and in `onUnload`. In `GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS`, x is to the right of the entity, y ahead and z up, in metres.

### Recipe 3: Time and weather

`examples/04-weather` is the full version. The weather is chosen by the hash of its name; `hash.h` makes it. The two names here are the ones ViceHook's cookbook uses. ViceHook's console lists more.

```cpp
// A part: recipe 3, noon and fog, and back to the game's own weather.
bool g_weatherSet = false;

void noonAndFog() {
    CLOCK::SET_CLOCK_TIME(12, 0, 0, FALSE);
    MISC::SET_WEATHER_TYPE(joaat("fog"), TRUE, TRUE, TRUE, 0.0f, TRUE, FALSE);  // at once, and it stays
    g_weatherSet = true;
}

void gameWeather() {
    if (!g_weatherSet) return;
    MISC::CLEAR_OVERRIDE_WEATHER();
    MISC::CLEAR_WEATHER_TYPE_PERSIST();  // the game chooses again; it can take a minute
    g_weatherSet = false;
}
```

Call `noonAndFog` on F7, `gameWeather` on Shift + F7 and in `onUnload`. `SET_CLOCK_TIME` and `SET_WEATHER_TYPE` are `verified-high` in ViceHook's list; the arguments are the ones its cookbook passes. `CLOCK::PAUSE_CLOCK(TRUE, FALSE)` stops the clock, `PAUSE_CLOCK(FALSE, FALSE)` lets it run again.

### Recipe 4: A crowd that runs

Everybody within 40 metres runs away from you. It asks ViceHook for the people near a point (`worldGetNear`, since ViceHook 0.32.0; the recipe says so when it is missing) and gives each one the task to flee.

```cpp
// A part: recipe 4, the people around you run away from you.
void crowdRuns() {
    const newer::WorldGetNear getNear = newer::worldGetNear();  // not "near": Windows' headers take that word
    if (!getNear) {
        showNotification("This ViceHook has no worldGetNear");
        return;
    }
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    Entity people[48];
    int found = getNear(VH_WORLD_PEDS, &at, 40.0f, people, 48);
    if (found > 48) found = 48;  // there may be more than fit
    int told = 0;
    for (int i = 0; i < found; ++i) {
        const Ped p = people[i];
        if (p == me || PED::IS_PED_A_PLAYER(p) || ENTITY::IS_ENTITY_DEAD(p)) continue;  // the list has you in it
        TASK::TASK_FLEE_PED(p, me, 0, 0);  // 0, 0 as Dragon Mode passes them
        ++told;
    }
    char line[64];
    snprintf(line, sizeof line, "%d people run", told);
    showNotification(line);
}
```

ViceHook lists only people the game has given a script handle, so some may be missing. Dragon Mode found that people far away whom the game has simplified take no orders; they just go on. `TASK_FLEE_PED` is `corroborated`, so try it in the console if it does nothing.

### Recipe 5: A camera of your own

A look from 30 metres above you, straight down, for 5 seconds. `examples/05-camera` is a camera that follows you.

```cpp
// A part: recipe 5, a look from above for 5 seconds.
int g_cam = -1;

void cameraBack() {
    if (g_cam < 0) return;
    CAM::RENDER_SCRIPT_CAMS(FALSE, FALSE, 0, TRUE, FALSE, 0);  // the game's camera, at once
    CAM::SET_CAM_ACTIVE(g_cam, FALSE);
    CAM::DESTROY_CAM(g_cam, FALSE);
    g_cam = -1;
}

void lookFromAbove() {
    if (g_cam >= 0) return;
    g_cam = CAM::CREATE_CAMERA(joaat("DEFAULT_SCRIPTED_CAMERA"), FALSE);  // the kind ViceHook's code uses
    if (g_cam < 0) return;
    const Vector3 me = ENTITY::GET_ENTITY_COORDS(PLAYER::PLAYER_PED_ID(), FALSE);
    CAM::SET_CAM_COORD(g_cam, Vector3{me.x, me.y, me.z + 30.0f}, FALSE);
    CAM::SET_CAM_ROT(g_cam, Vector3{-1.55f, 0.0f, 0.0f}, 2, FALSE);  // pitch almost -pi/2: down
    CAM::SET_CAM_ACTIVE(g_cam, TRUE);
    CAM::RENDER_SCRIPT_CAMS(TRUE, TRUE, 700, TRUE, FALSE, 0);  // blend over 0.7 seconds
    for (int i = 0; i < 50 && g_cam >= 0; ++i) scriptWait(100);
    if (g_cam < 0) return;  // the unload handler gave it back meanwhile
    CAM::RENDER_SCRIPT_CAMS(FALSE, TRUE, 700, TRUE, FALSE, 0);
    scriptWait(700);
    cameraBack();
}
```

Call `lookFromAbove` on F7 and `cameraBack` in `onUnload`. The rotation is pitch, roll and yaw in radians, with the order 2, as Dragon Mode passes it. `RENDER_SCRIPT_CAMS(TRUE, TRUE, 700, ...)` blends from the game's camera to yours; `FALSE` gives the game's camera back.

### Recipe 6: An explosion

An explosion 25 metres in front of you.

```cpp
// A part: recipe 6, an explosion 25 metres ahead.
void boom() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vector3 at = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me, Vector3{0.0f, 25.0f, 0.0f});
    FIRE::ADD_EXPLOSION(at, 2, 1.0f, TRUE, FALSE, 0.5f);
}
```

The five values after the position are the ones ViceHook's own menu passes: 2, 1.0, TRUE, FALSE, 0.5. ViceHook's list names them only `p1` to `p5`, so what each one does in this game is not checked; changing the 2 should give another kind of explosion. `ADD_EXPLOSION` is `corroborated`. Do not use it near people you do not want to hurt, and not near yourself.

### Recipe 7: A sound of your own

Plays a sound file from the plugin's own folder, `mods\Recipes\hello.wav`, through Windows, with ViceHook's `audioPlay` (since ViceHook 0.14.0; the recipe says so when it is missing). Use a sound you made yourself, or one whose licence lets you share it (chapter 11). WAV, MP3, AAC, FLAC and WMA work, up to about 12 minutes.

```cpp
// A part: recipe 7, a sound of your own.
void playMySound() {
    const newer::AudioPlay play = newer::audioPlay();
    if (!play) {
        showNotification("This ViceHook has no audioPlay");
        return;
    }
    wchar_t file[700];
    files::path(L"hello.wav", file, 700);
    if (play(file, 0.8f, FALSE) == 0) showNotification("No sound: is hello.wav in mods\\Recipes?");
}
```

The volume goes from 0 to 1, and `FALSE` plays it once. The sound does not follow the game's volume settings, because Windows plays it, not the game. A reload stops every sound by itself. ViceHook also has `audioPlayAt`, which plays a sound at a place in the world.

## Try this

1. Build `03-spawn`, sit in a car, press F7, get out, press F7 three times. Then press Insert: the cars are gone. Look for `onUnload` in `spawn.cpp` to see why.
2. In `04-weather`, add a third weather name after `"fog"` and raise `kWeatherCount` to 3. Find a name with `find WEATHER` in ViceHook's console. What happens with a name the game does not know?
3. Make the recipe frame, paste recipe 1, and teleport from one end of the map to the other. Watch the player hang in the air for a moment while the ground loads.
4. In `05-camera`, change `55.0f` in `SET_CAM_FOV` to `30.0f`. What changes?
5. Measure the time of your tick, as in "The tick budget", and draw it on the screen with `drawText`.

## When it does not work

- **A native does nothing, or answers 0.** Look in `ViceHook.log`: a native that crashed is named there. Check the id and the argument types against ViceHook's list. Call it in ViceHook's console with the same values. A `corroborated` or `guide` native may simply not do what its name says.
- **The game crashes on a call.** Most often a pointer argument that is not aligned to 16 bytes, or a handle where a number belongs. Comment calls out one by one until it stops.
- **`spawnVehicle` answers FALSE.** `ViceHook.log` says why. Most often the 98-car limit (shared by all plugins), or a model key that is not a vehicle.
- **Things stay behind after Insert.** Your plugin has no unload handler, or your ViceHook is older than 0.10.0 and your plugin leaves no note (`note.h`). The log line `Spawn: started` should come again after the reload.
- **The player falls through the ground after a teleport.** The ground was not loaded yet. Wait for `HAS_COLLISION_LOADED_AROUND_ENTITY`, as in recipe 1.
- **The game stutters while your mod runs.** Your tick is too slow. Measure it. Move searches and loops out of the tick, and do them every half second.
- **The camera stays the mod's after an error.** Press Insert: the unload handler or the note (`note.h`) gives it back. If not, your plugin has neither for the camera. Restarting the game always helps.
- **Nothing at all happens.** [When nothing happens](nothing-happens.md) goes through every check in order.
