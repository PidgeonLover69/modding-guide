# 6. Turning the player into something

In this chapter you take over the player: your script decides where the player is, how they fly, and what the camera looks at. Then you give everything back, so that the game goes on as if nothing happened. The second half is the harder one, and the one that people notice when it is missing.

You need chapters 3 and 4: the script's tick, handles, and calling natives. Two examples go with this chapter, and the code below is taken from them:

- [`examples/08-fly`](../examples/08-fly): Page Down, or both sticks pressed in, lets the player fly. The flight model is `flight.h`, the plugin `fly.cpp`.
- [`examples/05-camera`](../examples/05-camera): Page Up switches to a camera that follows the player. Load both, and you fly with a camera of your own.

## The idea

[Dragon Mode](https://github.com/PidgeonLover69/dragon-mode) does not turn the player into another creature. The player is still there. The mod makes the player invisible, holds them still, and moves them along inside the dragon's body in every tick. The dragon is only a picture, drawn at the same place ([chapter 8](08-drawing-it-yourself.md)).

For the game, the player is alive and somewhere in the world, so the streets around them keep loading. But your mod now has to do everything the game did before: ground, walls, falling, the camera.

## Taking over

When you press Page Down, `takeOff` in `fly.cpp` remembers who flies, starts the flight model where the player stands, and calls `holdPlayer`:

```cpp
// A part: from examples/08-fly/fly.cpp.
void holdPlayer(Ped me) {
    ENTITY::FREEZE_ENTITY_POSITION(me, TRUE);           // the model moves it, not gravity
    ENTITY::SET_ENTITY_COLLISION(me, FALSE, FALSE, FALSE);
    ENTITY::SET_ENTITY_INVINCIBLE(me, TRUE);
    PED::SET_PED_CAN_RAGDOLL(me, FALSE);
}
```

- `FREEZE_ENTITY_POSITION` holds the player still, so they do not fall. `SET_ENTITY_COLLISION` with `FALSE` lets them pass through things, so a wall does not push them away from where you put them.
- `SET_PED_CAN_RAGDOLL` with `FALSE` keeps them from tumbling when something hits them.
- The game's own scripts put some of these back now and then. So `flyTick` calls `holdPlayer` again every half second. Dragon Mode found the same, and does the same.
- Dragon Mode also hides the player with `SET_ENTITY_VISIBLE`. In a first version, leave them visible: then you see what your code does. Its id is in Dragon Mode's [`sdk/natives.h`](https://github.com/PidgeonLover69/dragon-mode/blob/main/sdk/natives.h), and chapter 3 shows how to add a native.

`takeOff` also writes down `g_who`, the player that flies. The game can switch to another character at any time; then the flight must end for the one who flew, not for the new one.

## A small flight model

A **flight model** is a few lines of arithmetic that say how fast you are and where you go next. It does not have to be real. It has to feel right. Keep it in a file of its own without any game function: then you can test it in a small program, without starting the game. `examples/tests` does that for `flight.h`.

`fly::step` in `flight.h` runs once per tick. Its heart is short:

```cpp
// A part: from examples/08-fly/flight.h, fly::step.
const float rate = t.turnRate / (1 + s->speed / 30);          // fast, it turns wider
s->heading = wrap(s->heading - in.turn * rate * dt);           // right makes the heading smaller
...
s->at.x += -sinf(s->heading) * s->speed * dt;                  // heading 0 faces north, +y
s->at.y += cosf(s->heading) * s->speed * dt;
s->at.z += s->climb * dt;
```

- **Angles are in radians** in this game: a full turn is about 6.28, not 360. Heading 0 looks along +y, and it grows to the left. So forward is `-sin(heading), cos(heading)`.
- **`dt`** is the time since the last tick in seconds. Everything is multiplied by it, so the flight is the same at 30 and at 60 frames per second. `step` cuts `dt` at 0.1 seconds, so that a loading pause does not throw the player far away.
- **The numbers that make the feel** are in `fly::Tune`: top speed, how fast it speeds up and turns, how fast it climbs. Change them and fly again.
- **It never goes below the ground it knows.** Low, slow and not climbing, it lands.

This model is simple on purpose: up and down have keys of their own. A model that feels more like a bird or a plane climbs with its nose instead, and trades speed for height:

- the speed changes by `-9.81 * sin(pitch)` each second: nose down is faster, nose up is slower;
- leaning turns you: the heading changes by `9.81 * tan(bank) / speed` each second, and the lean needs a moment to come, which makes it feel heavy;
- air slows you by `drag * speed * speed`, so there is a top speed without a limit in the code.

Dragon Mode's own model is `struct Flight` in [`src/dragon_core.h`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/dragon_core.h). It has six states (ground, crouch, leap, air, hover, land), lift and walls, and no game function in it either. It cuts each frame into steps of at most 8.5 milliseconds, so that a slow frame does not change the flight.

## The tick

While the player flies, `fly.cpp` calls `flyTick` once per tick:

1. It keeps the steering keys and sticks from the game (`keepFromGame`), so the player does not also jump or shoot, and keeps the game from saving (`holdGameSaves`, see below).
2. It asks the game for the ground below with `groundBelow`, a small function around `GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD`. That native writes its answer into memory that must be aligned to 16 bytes, so `groundBelow` uses `alignas(16)`. Dragon Mode's is `floor` in [`src/dragon.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/dragon.cpp).
3. It runs `fly::step` with what the keys and the controller ask (`readInput`).
4. It puts the player where the model says, with `SET_ENTITY_COORDS_NO_OFFSET` and `SET_ENTITY_HEADING`.
5. When the model has landed, it calls `land`.

Before that, `scriptMain` checks every tick whether the flight must end at once: the player is dead, the screen went dark, or another character is played. Then the game is about to do something of its own, so let go. Dragon Mode's function `blocked` also stops for missions and vehicles.

`fly::Tune::feet` says how high the player's position is above their feet: 1 metre in the example. Dragon Mode uses 1.04.

Two things the example does not do:

- **Walls.** It flies through houses. For walls you need a **ray**: a straight line, and the question what it hits first. Dragon Mode asks with `START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE` (function `sight` in `src/dragon.cpp`). As the name says, it is expensive: a few in each tick, not hundreds.
- **Keeping keys from the game without ViceHook's help.** `blockGameKey` (since ViceHook 0.9.0) and `holdGamePad` (since 0.31.0) do it in the example, when ViceHook has them. Dragon Mode uses the native `DISABLE_CONTROL_ACTION`, which keeps one action from the game for one frame. `holdTitle` in `src/dragon.cpp` has its list.

## A camera of your own

The game's camera follows the player at walking distance. In flight you want your own. `examples/05-camera` makes one:

```cpp
// A part: from take() in examples/05-camera/camera.cpp.
g_cam = CAM::CREATE_CAMERA(joaat("DEFAULT_SCRIPTED_CAMERA"), FALSE);   // in make()
CAM::SET_CAM_ACTIVE(g_cam, TRUE);
CAM::RENDER_SCRIPT_CAMS(TRUE, TRUE, 700, TRUE, FALSE, 0);  // 700 ms of blending, as Dragon Mode does
```

- `CREATE_CAMERA` gives a number for the camera, or a negative one when it did not work. Dragon Mode tries two kinds.
- `RENDER_SCRIPT_CAMS(TRUE, ...)` switches from the game's camera to the cameras of scripts.
- In every tick, `place` puts the camera behind the player and turns it, with `SET_CAM_COORD` and `SET_CAM_ROT` (pitch, roll and yaw in radians). The arithmetic is in `follow.h`. It turns the camera after the player softly: in each tick it closes a part of the gap, the same part per second on fast and slow PCs.
- **The game can take the picture back at any time**, for example when the player starts to walk. Then your camera is still there, but nobody sees it. So `keep` looks in every tick after the first 1.5 seconds: when `CAM::IS_GAMEPLAY_CAM_RENDERING` says yes, it calls `SET_CAM_ACTIVE` and `RENDER_SCRIPT_CAMS(TRUE, FALSE, 0, ...)` again. Dragon Mode 1.0.2 fixed exactly this; its function is `rigKeep`. A camera of a scene or of another mod is left alone.
- `struct Camera` in Dragon Mode's `dragon_core.h` also goes further back with speed, and uses rays so that no wall gets between.

## Giving back control

One function does it, whatever the reason was. In `fly.cpp` it is `land`, in `camera.cpp` it is `giveBack`. The rules they follow:

- **It can be called twice.** `land` empties `g_who` first, so a second call does nothing.
- **It works when the player is gone.** The camera goes back even then, and nothing is called on a handle that no longer exists.
- **It puts back everything that was changed**, in any order the game accepts: collision on, not frozen, can tumble again, put down on the ground below, speed zero. "Nothing hurts" stays on for 3 more seconds, so that a landing from high up does not hurt. The game's camera comes back with `RENDER_SCRIPT_CAMS(FALSE, ...)`.
- **It must not wait** when the unload handler calls it: `land(false)` then skips the 3 soft seconds and switches "nothing hurts" off at once.

Dragon Mode's version is `end` in `src/dragon.cpp`. It handles more cases:

- **No free ground.** Below may be a car or deep water. `freeSpot` looks for a free place near by, and the mod remembers the last dry ground it flew over.
- **Ground that is not loaded.** Far away, the player would fall through the world. `awaitGround` holds them still and asks with `REQUEST_COLLISION_AT_COORD`, until `HAS_COLLISION_LOADED_AROUND_ENTITY` says yes, for at most 12 seconds.
- **The game's own camera** may still look straight up or down. `levelTick` turns it level again.

### When the plugins are loaded again

Pressing Insert ends your script in the middle of its `scriptWait`. In `DllMain` it is too late to clean up: natives do not work there. ViceHook 0.10.0 and newer call your unload handler first (chapter 4), and `land` belongs into it. Older ones have none. There the player would stay frozen in the air, with a camera that nobody moves. The same happens when your script crashes and ViceHook stops it.

The way out for both: leave a note that outlives the plugin, and let the next copy clean up. A Windows **environment variable** (a named text that belongs to the running program) is enough. `examples/common/note.h` has it ready for any plain value:

```cpp
// A part: how examples/08-fly uses note.h.
note::leave(kNote, &g_who, sizeof g_who);                       // in takeOff: something is changed now
note::remove(kNote);                                            // all is put back
if (note::take(kNote, &g_who, sizeof g_who)) land(false);       // first in scriptMain
```

Give the note a name that no other mod uses. It is gone when the game closes.

Dragon Mode goes another way, because its drawing must never be unloaded. Its first copy stays in memory, and a later copy only starts the first one's script again, which then ends the dragon: see [`src/plugin.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/plugin.cpp) and [Living beside other mods](beside-other-mods.md).

## Saving meanwhile

The game saves by itself, also while your mod runs. At that moment the player may be frozen, invisible and 200 metres up. What such a save looks like when it is loaded is not checked for this guide. Assume that it can be bad, and keep a copy of your saves (chapter 2).

ViceHook 0.9.1 and newer have `holdGameSaves`, which keeps the game from saving for a short time; a save that waited is made when you let go. `examples/08-fly` calls it in every tick while flying, and lets go in `land`. On an older ViceHook the game can save while you fly.

Dragon Mode keeps the game from saving another way: it sets a byte in the game's memory and puts it back at the end (`holdSaves` in [`src/game.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/game.cpp)). In another version of the game that byte can be somewhere else, so the mod first compares the version and a few places in the program, and leaves the byte alone if one differs. Do not copy that without the checks (chapter 10).

For your first mod: fly for short times, land before you save, and tell the people who use it.

## Try this

1. **Heavier.** In `flight.h`, change `turnRate` in `fly::Tune` from `1.6f` to `0.8f`. How does it feel now?
2. **Speed in the camera.** In `05-camera`, make the distance in `place` grow with the player's speed. You need `ENTITY::GET_ENTITY_SPEED` (add it as chapter 3 shows).
3. **Test without the game.** Add a check to `examples/tests/tests.cpp` that flies forward for 10 seconds and prints the speed. Run the tests.
4. **Nose up.** Change `fly::step` so that up and down tilt the heading's pitch instead, as in the list above. Keep the old one in a copy.

## When it does not work

- **The player shakes or falls slowly.** Something else moves them too: they are not frozen, or another mod holds them. Scripts of the game undo some of it as well: say the settings again every half second.
- **The player flies sideways or backwards.** Check that you use radians, and the signs: forward is `-sin(heading), cos(heading)`.
- **The camera jumps back to the game's when you walk.** The game took the picture back: see "A camera of your own".
- **The camera does not change.** `CREATE_CAMERA` answered a negative number, or another mod has a camera of its own. Write the number into the log.
- **After landing the camera stays where it was.** `RENDER_SCRIPT_CAMS(FALSE, ...)` was not called. Look for a way out of your tick that does not go through your give-back function.
- **You land inside the ground or fall through it.** The ground was not loaded, or the height was measured from below a roof. Hold the player still until `HAS_COLLISION_LOADED_AROUND_ENTITY` says yes.
- **You pressed Insert in the air and hang there.** Your ViceHook has no unload handler and the note was not written, or `note::take` is not the first thing in `scriptMain`.
