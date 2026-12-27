# 04-weather: time of day and weather

**F11** moves the clock one hour on. **Shift + F11** changes the weather: sunny, then fog, then back to the game's own weather. A line at the top left shows the time of day in the game.

It shows game functions that change the world, a name turned into the hash the game wants, and putting the world back in an unload handler.

Explained in [chapter 4](../../docs/04-talking-to-the-game.md).

## Build

Double-click `build.bat`, or type in a command window:

```bat
cd /d C:\modding-guide\examples\04-weather
build.bat
```

Result: `build\Weather.asi`. Or build and copy in one go with `build.bat "C:\path\to\your\mods"`, or by dropping the mods folder on `build.bat`.

## Install

Copy `build\Weather.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- At the top left: `HH:MM   F11 one hour on, Shift + F11 weather`, with the game's time.
- F11: the hour goes up by one, the minutes stay. After 23 comes 00. The light changes with it.
- Shift + F11: `Weather: sunny`, and the sky clears at once. Again: `Weather: fog`. Again: `Weather: the game chooses again`, and some time later the game's own weather comes back.
- Insert while sunny or fog: the game chooses the weather again (on a ViceHook older than 0.10.0, without unload handlers, its next copy does it, see `examples/common/note.h`).

## Remove

Press Shift + F11 until it says that the game chooses again. Then delete `Weather.asi` from the mods folder and press Insert, or restart the game.
