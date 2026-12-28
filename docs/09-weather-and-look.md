# 9. Weather and the look of the world

Changing the weather is one of the easiest mods. Making a new kind of weather, like snow that the game does not have, is one of the hardest. This chapter shows where the border lies. It describes in general terms how a snow mod works, like [Snowfall](https://github.com/PidgeonLover69/snowfall-mod) (GPL 3.0, its source is public), so that you can plan one of your own.

You need chapter 4 for the first half. For the second half you need [chapter 8](08-drawing-it-yourself.md).

## What natives can do

The game has its own weather, clock, rain and wind, and natives to change them. Some from ViceHook's list:

| Native | What it does, by its name | Marked in ViceHook's list |
|---|---|---|
| `SET_WEATHER_TYPE` | Another weather, named by the hash of its name | `verified-high` |
| `SET_CLOCK_TIME` | Another time of day | `verified-high` |
| `SET_RAIN` | How much it rains | `corroborated` |
| `SET_WIND_SPEED` | How strong the wind is | `corroborated` |

`examples/04-weather` uses some of them. They are cheap and safe, and the game does everything else.

Look at the mark before you trust a name. One native was called `SET_WIND_DIRECTION` in an older list. The current list says that it sets how wet the world looks. The names are the work of people who try things out, and sometimes they learn better. So try each native alone, and watch what really happens.

Two rules for every weather mod:

- **Remember what was there, and give it back.** If your mod only wants grey clouds, it should lay them over the weather, not replace it for good.
- **Do not fight.** The game changes the weather too, for example in a mission. If somebody else has just set it, leave it alone. A mod that sets it again in every tick will break something.

## What natives cannot do

If the game has no such picture, no native can make it. White ground, snow on roofs, drifts against a wall: that is a change to how each pixel looks. It needs drawing of your own.

| Part of a snow mod | Way |
|---|---|
| Menu, settings, on and off | Script (chapter 5) |
| How much snow lies now | Script: a number that grows and shrinks slowly |
| Grey sky, no rain | Natives, or the game's own values |
| White ground | Own drawing |
| Falling flakes | Own drawing |
| No snow under roofs | Own drawing, with a picture from above |
| Footprints, sliding cars | Each one is a project of its own. Leave them out of the first version |

## How snow lies on the ground

You do not add white shapes to the world. You repaint what is there. After the game has drawn its surfaces, and before it lights them, you go over the whole picture once. For each pixel you know how far away it is and which way the surface looks. From that you work out its place in the world, and decide: is there snow here, and how much? Then you change the colour, the roughness and the direction of that surface. The game lights it afterwards, so the snow gets the right sun, shadows and lamps without any more work.

The decision itself is short. This is a whole file:

```cpp
// snow.h: how much snow lies on one spot, from 0 (none) to 1 (closed). No game function in it.
#pragma once
#include <algorithm>

inline float smooth(float from, float to, float x) {      // 0 below `from`, 1 above `to`, soft between
    const float t = std::max(0.0f, std::min(1.0f, (x - from) / (to - from)));
    return t * t * (3.0f - 2.0f * t);
}

// amount: how much has fallen, 0 to 1.   up: 1 on flat ground, 0 on a wall.
// roof:   metres to the lowest thing above this spot, below 0 when there is only sky.
// noise:  a random but fixed number for this spot, 0 to 1.
inline float snowAt(float amount, float up, float roof, float noise) {
    if (amount <= 0.0f || roof > 0.3f) return 0.0f;       // under a roof the ground stays bare
    const float slope = smooth(0.30f, 0.65f, up);         // steep places hold none
    const float patches = smooth(noise - 0.2f, noise + 0.2f, amount * 1.4f - 0.2f);   // little snow: patches first
    return slope * patches;
}

// Call it once in each tick: snow comes and goes slowly.
inline float grow(float amount, float want, float seconds, float dt) {
    const float step = dt / std::max(0.1f, seconds);
    return amount + std::max(-step, std::min(step, want - amount));
}
```

In the finished mod these lines run in a shader, because they are needed for every pixel. But write them in C++ first. Then you can test them with a small program and print the numbers.

- **Slopes.** `up` is the height part of the surface's direction. Flat ground has 1, a wall has 0. So streets and roofs turn white, and walls do not.
- **Patches.** Real snow does not come evenly. The noise must depend on the place in the world, not on the place in the picture. Else the pattern swims when you turn the camera.
- **Roofs.** Something has to tell the shader what is above each spot. A ray for each pixel is far too slow. The usual way is a **picture from above**: depth, seen from high over the player, straight down. Where something in it is higher than your spot, there is a roof. It covers only the ground around the player, so let the effect fade out toward its edge.
- **Trees** let some snow through. In the picture from above a roof is smooth and a tree is rough, and that tells them apart.
- **Time.** Nobody believes snow that appears at once. `grow` lets it come and melt over some seconds.

Snow is not simply white. Give it a slightly blue-grey colour, keep it rough, and leave the bumps of the ground a little visible. Pure white looks like a fault in the picture.

## Falling flakes

Do not keep a list of ten thousand flakes in the script. The usual way:

1. Give each flake a number. Its place comes from that number and the time, so nothing has to be stored.
2. Keep the flakes in a box around the camera. A flake that leaves the box on one side comes in on the other.
3. Compare each flake with the depth picture, so that walls hide it. Use the picture from above too, so that none fall under a roof.
4. Let wind move them. When you move fast, stretch them a little.

**Rain** works the same way, with streaks in place of flakes. A streak is as long as the way the drop falls while the picture is taken, and it leans with the wind. A few depths, up to about 40 m, are enough: ours cost less than 0.1 ms on a fast card. If there is no picture from above, draw no rain at all. Rain in a living room is worse than none.

You can draw them before or after the picture is scaled up. Before: the upscaler may smear them, unless they have motion vectors. After: they stay sharp, but you have to keep them away from the menus and texts yourself.

## Why it must stay off when it is not sure

A mod with natives alone rarely does harm in another version of the game. If a native is missing, it answers zero.

A snow mod is different. It reads the game's memory, and it draws in the middle of the game's work. All the places it uses belong to one version of the game. In another version, the same place can hold something else. If the mod writes there, the game crashes, or it goes on with a wrong number, and that may even end up in a save.

So the rule is: **check first, change later, and when in doubt, do nothing.**

1. **Before anything else, compare the version.** `getGameVersion` gives the build stamp (chapter 1).
2. **Do not trust that alone.** Compare the program at each place you use, for example by a checksum (one number worked out from some bytes). Dragon Mode does it in `knownBase` in [`src/game.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/game.cpp). Only the checksums stand in its source, nothing of the game itself.
3. **Check that nobody else is there.** Another mod may already have changed the same place.
4. **Check while it runs.** If the picture does not have the targets you expect, do not draw in that frame.
5. **Say it once, in plain words**, on the screen and in the log: "This version of the game is not supported, so the mod stays off."
6. **Turn on last.** Switch the visible part on only when all parts have said that they work. White ground without the roof check looks worse than no snow.

People forgive a mod that says "not on this version". They do not forgive a broken save. Chapter 10 has the code for these checks.

## A good order of work

1. A key that changes weather and time, with natives.
2. A number that grows and melts, shown as text on the screen.
3. `snow.h` in a small test program, with a printed table.
4. Your own pass over the picture, tested with WARP (chapter 8), that paints everything slightly grey.
5. Slopes. Then patches. Then roofs. Look at each one alone, by day and at night.
6. Flakes last.

## Try this

1. Print a table with `snowAt`: for amounts of 0.25, 0.5 and 1, and noise of 0, 0.5 and 1. At which amount is the ground closed everywhere?
2. Change `0.30f` and `0.65f` so that a steeper roof still turns white.
3. Rewrite the function for something else that comes from above: rain puddles (only flat places), sand, or fallen leaves (more under trees, not less).
4. Take a photo of real snow in a street, and write down five places where none lies. Does your function know them all?

## When it does not work

- **The weather jumps back.** The game set it again, or another mod did. Do not answer by setting it in every tick. Find out who it is: switch the other mods off, one after the other.
- **It snows inside houses.** There is no picture from above, or its place and scale are wrong. Paint it over the screen for a test.
- **The pattern swims when the camera turns.** Your noise uses the place in the picture, or the camera of the wrong frame.
- **The edge of the snow flickers.** A hard limit. Use a soft one, like `smooth`.
- **The snow is grey by day or glows at night.** You draw after the light instead of before it.
- **It worked yesterday, and today the mod stays off.** The game was updated. That is what the check is for. Do not remove it. Find the new places first.
