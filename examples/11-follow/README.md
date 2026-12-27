# 11-follow: a car that follows you

Sit in a car and press **Delete**, or **LB** and **D-pad right** on a controller: a copy of that car appears 8 metres behind you and follows you, whether you drive or walk. Press it again, anywhere, and the copy goes away. When the plugins are loaded again (Insert), the mod removes its car by itself.

It shows a thing the mod makes and then moves in every tick. The steering is arithmetic in `steer.h`: come toward the player, the further away the faster, up to 90 km/h, stop 8 metres away, turn toward where it goes. `examples/tests` tests it. The plugin reads where the car and the player are, and turns the car with `SET_ENTITY_ROTATION` and gives it its speed with `SET_ENTITY_VELOCITY`. Its tilt and its way up and down stay the car's own, so it still falls and climbs hills.

This is a simple way to steer: the car is pushed, nobody drives it. It can bump into traffic and walls, it does not follow roads, and when it stands on a slope it slowly turns sideways. Getting a driver to drive it needs the game's own tasks for drivers, which this guide does not list.

Explained in [chapter 4](../../docs/04-talking-to-the-game.md), "Moving what you made, tick by tick".

## Build

Double-click `build.bat`, or type in a command window:

```bat
cd /d C:\modding-guide\examples\11-follow
build.bat
```

Result: `build\Follow.asi`. Or build and copy in one go with `build.bat "C:\path\to\your\mods"`, or by dropping the mods folder on `build.bat`.

## Install

Copy `build\Follow.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- In `ViceHook.log`: `Follow: started. Delete or LB + D-pad right in a car makes a copy that follows you`.
- In a car, Delete: after a moment the same kind of car stands behind you, and a message `Follow: it follows you. Delete again sends it away`.
- Drive off: it comes after you, the faster you drive the further behind. When you stop, it comes up and stops about 8 metres away.
- Get out and walk: it follows you on foot too.
- Drive away fast, more than 120 metres: it is put behind you again.
- In deep water the copy is lost like any car: `Follow: the car is gone`.
- Get into the copy yourself: it stops steering itself while you sit in it.
- Delete again: `Follow: the car is gone`.
- On foot, Delete with no copy: `Follow: sit in a car and press Delete`.
- If your ViceHook is older than 0.3.0 and has no `spawnVehicle`: `Follow: this ViceHook has no spawnVehicle`.
- Insert while it follows you: the copy is gone (on a ViceHook older than 0.10.0, without unload handlers, its next copy does it, see `examples/common/note.h`).

## Remove

Press Delete first, so that no car of the mod stays. Then delete `Follow.asi` from the mods folder and press Insert, or restart the game.
