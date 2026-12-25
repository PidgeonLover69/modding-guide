# 6. Turning the player into something

In this chapter you take over the player: your script decides where the player is, how they fly, and what the camera looks at. Then you give everything back, so that the game goes on as if nothing happened. The second half is the harder one, and the one that people notice when it is missing.

You need chapters 3 and 4: the script's tick, handles, and calling natives. Two examples go with this chapter:

- [`examples/08-fly`](../examples/08-fly): Page Down, or both sticks pressed in, lets the player fly. Its flight model is simpler than the one below (it climbs with its own keys, not with the nose), and it keeps the game's camera.
- [`examples/05-camera`](../examples/05-camera): Page Up switches to a camera that follows the player. Load both, and you fly with a camera of your own.

The code here is shown in parts. It does the same jobs, but not with the same names:

| Here | In the examples |
|---|---|
| `takeOver` | `takeOff` and `holdPlayer` in `fly.cpp` |
| `Flight::tick` | `fly::step` in `flight.h` |
| `flyTick` | `flyTick` in `fly.cpp` |
| `cameraStart`, `cameraTick` | `take`, `place` in `camera.cpp`, with the arithmetic in `follow.h` |
| `giveBack` | `land` in `fly.cpp`, `giveBack` in `camera.cpp` |
| `note`, `cleanUpAfterReload` | `examples/common/note.h`, and the first lines of `scriptMain` |

## The idea

[Dragon Mode](https://github.com/PidgeonLover69/dragon-mode) does not turn the player into another creature. The player is still there. The mod makes the player invisible, holds them still, and moves them along inside the dragon's body in every tick. The dragon is only a picture, drawn at the same place ([chapter 8](08-drawing-it-yourself.md)).

For the game, the player is alive and somewhere in the world, so the streets around them keep loading. But your mod now has to do everything the game did before: ground, walls, falling, the camera.

## Taking over

```cpp
// A part, not a whole file.
Ped g_who;           // the player we took over; empty while nothing is taken
int g_camera = -1;
Flight g_flight;

void takeOver(const Ped& me) {
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    g_who = me;
    g_flight = Flight{};
    g_flight.x = at.x, g_flight.y = at.y, g_flight.z = at.z;
    g_flight.yaw = ENTITY::GET_ENTITY_HEADING(me);      // radians in this game

    ENTITY::SET_ENTITY_COLLISION(me, FALSE, FALSE, FALSE);   // nothing pushes back
    ENTITY::FREEZE_ENTITY_POSITION(me, TRUE);                // no falling
    ENTITY::SET_ENTITY_INVINCIBLE(me, TRUE);
    PED::SET_PED_CAN_RAGDOLL(me, FALSE);                     // no tumbling
}
```

- `FREEZE_ENTITY_POSITION` holds the player still, so they do not fall. `SET_ENTITY_COLLISION` with `FALSE` lets them pass through things, so a wall does not push them away from where you put them.
- Angles are in **radians** in this game: a full turn is about 6.28, not 360. Heading 0 looks along +y, and it grows to the left.
- Dragon Mode also hides the player with `SET_ENTITY_VISIBLE`. In a first version, leave them visible: then you see what your code does.

The natives of this chapter are in `examples/common/natives.h`, except `SET_ENTITY_VISIBLE`. Its id is in Dragon Mode's [`sdk/natives.h`](https://github.com/PidgeonLover69/dragon-mode/blob/main/sdk/natives.h), and chapter 3 shows how to add one. ViceHook's list marks most of them `corroborated`, not checked in the game. Dragon Mode uses all of those shown here.

## A small flight model

A **flight model** is a few lines of arithmetic that say how fast you are and where you go next. It does not have to be real. It has to feel right. Keep it in a file of its own without any game function: then you can test it in a small program, without starting the game.

This is a whole file. It is another model than the `flight.h` of `examples/08-fly`:

```cpp
// flight.h: a small flight model without any game function. Metres, seconds, radians.
#pragma once
#include <algorithm>
#include <cmath>

struct Hands { float turn = 0, climb = 0; bool push = false, brake = false; };  // -1 to 1: right, nose up

struct Flight {
    float x = 0, y = 0, z = 0, yaw = 0, pitch = 0, bank = 0, speed = 0;
    bool hovers = true;

    static float toward(float now, float want, float most) {   // one step, never too far
        return now + std::max(-most, std::min(most, want - now));
    }
    // ground: how high you stand on what is below. True in the tick in which the feet touch down.
    bool tick(const Hands& h, float ground, float dt) {
        const float g = 9.81f, slow = 10.0f, drag = 0.0028f, power = 6.0f;
        dt = std::min(dt, 0.1f);                     // a long frame must not throw you far away
        if (h.push) hovers = false;
        else if (h.brake && speed < slow) hovers = true;
        bank = toward(bank, hovers ? 0.0f : h.turn, 2.5f * dt);
        pitch = toward(pitch, hovers ? 0.0f : h.climb * 0.8f, 1.5f * dt);
        float up;                                    // metres per second
        if (hovers) {
            speed = toward(speed, 0.0f, 8.0f * dt);
            yaw -= h.turn * 1.2f * dt;
            up = h.climb * 6.0f;
        } else {
            const float gain = (h.push ? power : 0.0f) - (h.brake ? 8.0f : 0.0f) - g * std::sin(pitch) - drag * speed * speed;
            speed = std::max(0.0f, speed + gain * dt);
            yaw -= g * std::tan(bank) / std::max(speed, slow) * dt;            // leaning turns you
            up = speed * std::sin(pitch);
            if (speed < slow && !h.push) up -= 8.0f * (1.0f - speed / slow);   // too slow: it sinks
        }
        x -= std::sin(yaw) * std::cos(pitch) * speed * dt;
        y += std::cos(yaw) * std::cos(pitch) * speed * dt;
        z += up * dt;
        if (z > ground) return false;
        z = ground;                                  // never below the ground
        return up < 0.0f && speed < slow;            // slow enough to stand; faster just slides on
    }
};
```

What makes it feel like flight:

- **Speed and height trade.** Nose down is faster, nose up is slower. That is the `-g * sin(pitch)`.
- **Air slows you more the faster you are.** With these numbers the fastest level flight is about 46 metres per second, and without power it glides about 11 metres forward for each metre down.
- **Leaning turns you**, not the stick. The wing needs a moment to lean, and that makes it feel heavy.
- **`dt`** is the time since the last tick in seconds. Everything is multiplied by it, so the flight is nearly the same at 30 and at 60 frames per second.

Dragon Mode's own model is `struct Flight` in [`src/dragon_core.h`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/dragon_core.h). It has six states (ground, crouch, leap, air, hover, land), lift and walls, and no game function in it either. It cuts each frame into steps of at most 8.5 milliseconds, so that a slow frame does not change the flight.

## The tick

The flight model needs the height of the ground. The native `GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD` gives it for a point that you name. In the code below, `groundBelow` is your own small function around it: it answers false when there is no ground, else it fills in the height. Dragon Mode's is `floor` in [`src/dragon.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/dragon.cpp).

`Hands` comes from the controller: read it with `pad.h` as in chapter 3, divide a stick by 32767, and treat values below 0.15 as zero, because a stick at rest is never quite zero. `input::stick` in `examples/common/input.h` does that, and `readInput` in `fly.cpp` shows it together with the keys.

```cpp
// A part, not a whole file.
void flyTick(const Hands& hands, float dt) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (me != g_who || !ENTITY::DOES_ENTITY_EXIST(me) || ENTITY::IS_ENTITY_DEAD(me) || CAM::IS_SCREEN_FADED_OUT()) return giveBack();
    float ground = -1000.0f;                         // no answer: treat it as far below
    groundBelow(g_flight.x, g_flight.y, g_flight.z, &ground);
    const bool landed = g_flight.tick(hands, ground + 1.04f, dt);
    Vector3 to;
    to.x = g_flight.x, to.y = g_flight.y, to.z = g_flight.z;
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(me, to, FALSE, FALSE, FALSE, 0.0f);
    ENTITY::SET_ENTITY_HEADING(me, g_flight.yaw);
    cameraTick();
    if (landed) giveBack();
}
```

`1.04` is the height of the middle of the player's body above the feet, the number that Dragon Mode uses. The first `if` is the emergency exit. The player is another one (a save was loaded), is dead, or the screen went dark: the game is about to do something of its own, so let go. Dragon Mode's function `blocked` also stops for missions, vehicles and a switch of the character.

Two things are still missing:

- **Your buttons still reach the game.** `examples/08-fly` uses ViceHook's `blockGameKey` and `holdGamePad`, when ViceHook has them. Without them the keys and sticks also reach the game. Dragon Mode uses the native `DISABLE_CONTROL_ACTION`, which keeps one action from the game for one frame. `holdTitle` in `src/dragon.cpp` has the list that Dragon Mode uses.
- **You fly through houses.** For walls you need a **ray**: a straight line, and the question what it hits first. Dragon Mode asks with `START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE` (function `sight` in the same file). As the name says, it is expensive: a few in each tick, not hundreds.

## A camera of your own

The game's camera follows the player at walking distance. In flight you want your own:

```cpp
// A part, not a whole file.
void cameraStart() {
    g_camera = CAM::CREATE_CAMERA(joaat("DEFAULT_SCRIPTED_CAMERA"), FALSE);  // joaat is in hash.h
    if (g_camera < 0) return;                               // it failed: the game's own camera stays
    CAM::SET_CAM_ACTIVE(g_camera, TRUE);
    CAM::RENDER_SCRIPT_CAMS(TRUE, TRUE, 700, TRUE, FALSE, 0);   // glide over to it in 700 ms
}

void cameraTick() {
    if (g_camera < 0) return;
    const float back = 7.0f, up = 2.0f;                         // metres
    Vector3 at, turn;
    at.x = g_flight.x + std::sin(g_flight.yaw) * back;
    at.y = g_flight.y - std::cos(g_flight.yaw) * back;
    at.z = g_flight.z + up;
    turn.x = -0.2f, turn.y = 0, turn.z = g_flight.yaw;          // pitch, roll, yaw, in radians
    CAM::SET_CAM_COORD(g_camera, at, FALSE);
    CAM::SET_CAM_ROT(g_camera, turn, 2, FALSE);
}
```

- `CREATE_CAMERA` gives a number for the camera, or a negative one when it did not work. Dragon Mode tries two kinds.
- `RENDER_SCRIPT_CAMS(TRUE, ...)` switches from the game's camera to the cameras of scripts.
- **The game can take the picture back at any time**, for example when the player starts to walk. Then your camera is still there, but nobody sees it. So look in every tick after the first 1.5 seconds: when `CAM::IS_GAMEPLAY_CAM_RENDERING` says yes, call `SET_CAM_ACTIVE` and `RENDER_SCRIPT_CAMS(TRUE, FALSE, 0, ...)` again. `keep` in `examples/05-camera` does that, and `rigKeep` in Dragon Mode. Leave the camera of a scene or of another mod alone.
- This camera is stiff. To make it soft, move it only a part of the way in each tick. `struct Camera` in `dragon_core.h` does that, goes further back with speed, and uses rays so that no wall gets between.

## Giving back control

One function does it, whatever the reason was:

```cpp
// A part, not a whole file.
void giveBack() {
    if (!g_who.valid()) return;
    const Ped who = g_who;
    g_who = Ped{};                                   // first: this must run only once
    note(false);
    if (g_camera >= 0) {                             // back to the game's camera in 700 ms
        CAM::RENDER_SCRIPT_CAMS(FALSE, TRUE, 700, TRUE, FALSE, 0);
        CAM::SET_CAM_ACTIVE(g_camera, FALSE);
        CAM::DESTROY_CAM(g_camera, FALSE);
        g_camera = -1;
    }
    if (!ENTITY::DOES_ENTITY_EXIST(who)) return;     // the game took the player away itself
    ENTITY::SET_ENTITY_VISIBLE(who, TRUE);
    ENTITY::SET_ENTITY_COLLISION(who, TRUE, TRUE, FALSE);
    PED::SET_PED_CAN_RAGDOLL(who, TRUE);
    Vector3 at = ENTITY::GET_ENTITY_COORDS(who, FALSE);
    float ground = 0;
    if (groundBelow(at.x, at.y, at.z, &ground)) {
        at.z = ground + 1.04f;                       // the middle of the body above the feet
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(who, at, FALSE, FALSE, FALSE, 0.0f);
    }
    ENTITY::SET_ENTITY_VELOCITY(who, Vector3{});
    ENTITY::FREEZE_ENTITY_POSITION(who, FALSE);
    ENTITY::SET_ENTITY_INVINCIBLE(who, FALSE);
}
```

It can be called twice, because it empties `g_who` first. And the camera goes back even when the player is gone. Dragon Mode's version is `end` in `src/dragon.cpp`. It handles more cases:

- **No free ground.** Below may be a car or deep water. `freeSpot` looks for a free place near by, and the mod remembers the last dry ground it flew over.
- **Ground that is not loaded.** Far away, the player would fall through the world. `awaitGround` holds them still and asks with `REQUEST_COLLISION_AT_COORD`, until `HAS_COLLISION_LOADED_AROUND_ENTITY` says yes, for at most 12 seconds.
- **Danger.** The player stays invincible for 3 more seconds.
- **The game's own camera** may still look straight up or down. `levelTick` turns it level again.

### When the plugins are loaded again

Pressing Insert ends your script in the middle of its `scriptWait`. In `DllMain` it is too late to clean up: natives do not work there. Newer ViceHook versions call your unload handler first (chapter 4), and `giveBack` belongs into it. Older ones have none. There the player would stay frozen in the air, with a camera that nobody moves. The same happens when your script crashes and ViceHook stops it.

The way out for both: leave a note that outlives the plugin, and let the next copy clean up. A Windows **environment variable** (a named text that belongs to the running program) is enough. `examples/common/note.h` has it ready for any plain value; written out it is this:

```cpp
// A part, not a whole file.
const char* const kNote = "MY_FLY_MOD_CAMERA";       // give yours a name nobody else has

void note(bool flying) {                             // call note(true) right after cameraStart()
    char text[16];
    snprintf(text, sizeof text, "%d", g_camera);
    SetEnvironmentVariableA(kNote, flying ? text : nullptr);
}

void cleanUpAfterReload() {                          // call it first in scriptMain
    char text[16];
    if (!GetEnvironmentVariableA(kNote, text, sizeof text)) return;
    g_camera = atoi(text);
    g_who = PLAYER::PLAYER_PED_ID();
    giveBack();
}
```

Dragon Mode goes another way, because its drawing must never be unloaded. Its first copy stays in memory, and a later copy only starts the first one's script again, which then ends the dragon: see [`src/plugin.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/plugin.cpp) and chapter 10.

## Saving meanwhile

The game saves by itself, also while your mod runs. At that moment the player may be frozen, invisible and 200 metres up. What such a save looks like when it is loaded is not checked for this guide. Assume that it can be bad, and keep a copy of your saves (chapter 2).

Dragon Mode keeps the game from saving by itself while you are the dragon. It sets a byte in the game's memory and puts it back at the end: `holdSaves` in [`src/game.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/game.cpp). In another version of the game that byte can be somewhere else. So the mod first compares the version number and a few places in the program, and leaves the byte alone if one differs. Do not copy that without the checks.

Newer ViceHook versions have `holdGameSaves`, which does it for you. `examples/08-fly` uses it when it is there. On a ViceHook without it, the game can save while you fly.

For your first mod: fly for short times, land before you save, and tell the people who use it.

## Try this

1. **Heavier.** In `flight.h`, change the `2.5f` in the line for `bank` to `1.0f`. How does it feel now?
2. **Speed in the camera.** Make `back` grow with `g_flight.speed`, from 7 to 14 metres.
3. **Test without the game.** Write a small `main` that includes `flight.h`, calls `tick` 600 times with `push` and prints the speed. Build it with `cl /EHsc /std:c++17 test.cpp`.

## When it does not work

- **The player shakes or falls slowly.** Something else moves them too: they are not frozen, or another mod holds them. Scripts of the game undo some of it as well. Dragon Mode sets freeze, collision and invisibility again every half second.
- **The player flies sideways or backwards.** Check that you use radians, and the signs: forward is `-sin(yaw), cos(yaw)`.
- **The camera jumps back to the game's when you walk.** The game took the picture back: see "A camera of your own".
- **The camera does not change.** `CREATE_CAMERA` answered a negative number, or another mod has a camera of its own. Write the number into the log.
- **After landing the camera stays where it was.** `RENDER_SCRIPT_CAMS(FALSE, ...)` was not called. Look for a way out of your tick that does not go through `giveBack`.
- **You land inside the ground or fall through it.** The ground was not loaded, or the height was measured from below a roof. Hold the player still until `HAS_COLLISION_LOADED_AROUND_ENTITY` says yes.
- **You pressed Insert in the air and hang there.** The note was not written, or `cleanUpAfterReload` is not the first call in `scriptMain`.
