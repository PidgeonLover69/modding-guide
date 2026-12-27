# 03-spawn: a car in front of you

Sit in any car and press **F7**: the mod remembers that car's model. Get out and press **F7** again: a copy of it stands 6 metres in front of you. **Shift + F7** removes every car the mod made. When the plugins are loaded again (Insert), the mod removes its cars by itself.

It shows how to keep handles to things you made, how a function that waits (`spawnVehicle`) is called from the script, and how an unload handler, or a note for the next copy, cleans up. It copies a car you already sit in, so it needs no list of the game's models.

Explained in [chapter 4](../../docs/04-talking-to-the-game.md).

## Build

Double-click `build.bat`, or type in a command window:

```bat
cd /d C:\modding-guide\examples\03-spawn
build.bat
```

Result: `build\Spawn.asi`. Or build and copy in one go with `build.bat "C:\path\to\your\mods"`, or by dropping the mods folder on `build.bat`.

## Install

Copy `build\Spawn.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- In `ViceHook.log`: `Spawn: started. F7 in a car remembers it, ...`.
- In a car, F7: a message `Spawn: car remembered. Get out and press F7`, and in `ViceHook.log` a line `Spawn: remembered model` with a 16-digit number.
- On foot, F7: after a moment the same kind of car stands in front of you, facing the way you face, and a message `Spawn: here it is`.
- On foot, F7 before you remembered a car: `Spawn: sit in a car and press F7 first`.
- If your ViceHook is older than 0.3.0 and has no `spawnVehicle` (the plugin looks it up at run time), F7 on foot says `Spawn: this ViceHook has no spawnVehicle`.
- After 10 cars: `Spawn: 10 cars already. Shift + F7 removes them`.
- Shift + F7: the cars the mod made are gone. One you sit in stays, and the game may clear it away later.
- Insert: the cars the mod made are gone (on a ViceHook older than 0.10.0, without unload handlers, its next copy does it, see `examples/common/note.h`).

## Remove

Press Shift + F7 first, so that no car of the mod stays. Then delete `Spawn.asi` from the mods folder and press Insert, or restart the game.
