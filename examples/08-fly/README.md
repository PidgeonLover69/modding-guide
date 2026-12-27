# 08-fly: the player flies

**Page Down**, or both sticks pressed in together on a controller, lifts the player a few metres into the air. Then:

| | Keyboard | Controller |
|---|---|---|
| Faster, slower | W, S | Left stick forward, back |
| Turn | A, D | Left stick left, right |
| Up, down | Space, Ctrl | Right trigger, left trigger |

With nothing pressed, the player holds its height. Low and slow, it lands by itself. **Page Down** again puts it down on the ground below. A line at the bottom shows the speed and the height above the ground.

While flying, nothing hurts the player, and the game does not save by itself (this needs ViceHook's `holdGameSaves`, since 0.9.1). After landing, nothing hurts it for 3 more seconds.

The player keeps its standing pose while it flies: the mod moves the player, it does not give it an animation. That needs chapter 7.

The flight model is in `flight.h`, written for this guide and tested in `examples/tests`. It is not Dragon Mode's code. Change the numbers in `fly::Tune` to change how it feels.

Explained in [chapter 6](../../docs/06-turning-the-player.md).

## Build

Double-click `build.bat`, or type in a command window:

```bat
cd /d C:\modding-guide\examples\08-fly
build.bat
```

Result: `build\Fly.asi`. Or build and copy in one go with `build.bat "C:\path\to\your\mods"`, or by dropping the mods folder on `build.bat`.

## Install

Copy `build\Fly.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- Page Down outdoors: the player rises about 4.5 metres and stays there. A message names the keys. The line at the bottom shows `0 km/h` and the height.
- W held: faster, up to about 160 km/h. Let go: it slows down by itself. A and D: it turns, wider when fast.
- Space and Ctrl: up and down. Over a roof, the height counts from the roof.
- While flying, W, A, S, D, Space and Ctrl do nothing else in the game. When ViceHook has `holdGamePad` (since 0.31.0), the same goes for the left stick and the triggers; with an older one `ViceHook.log` says so.
- Fly low and slow with Ctrl held: `Fly: landed`, and the player stands on the ground.
- Page Down high up: `Fly: put down on the ground below`. Nothing hurts the player for 3 more seconds. Over water, the ground is the bottom: the player is put down there and swims up, and the height at the bottom of the screen counts from there too. Where the ground is not loaded, the player falls.
- In a car, Page Down: `Fly: get out of the vehicle first`.
- Insert while flying: the player is put down on the ground below (on a ViceHook older than 0.10.0, without unload handlers, its next copy does it, see `examples/common/note.h`).

## Remove

Land first. Then delete `Fly.asi` from the mods folder and press Insert, or restart the game.
