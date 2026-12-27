# 10-places: places you save and go back to

**Shift + End** saves the place where you stand, and which way you face. **End**, or **LB** and **D-pad down** on a controller, takes you to the next saved place, or the car you drive with you in it. The places are kept in a file of the mod's own, `mods\Places\places.txt`, so they are still there after a restart of the game. At most 10.

It shows two things the other examples do not:

- **A file the mod writes itself and reads back.** One line per place, `name = x, y, z, heading`. You may rename, reorder or delete places in Notepad while the game runs: the mod reads the file again within a second. The text part is in `places.h`, without any Windows code, and `examples/tests` tests it.
- **A wait that does not stop the mod.** Far away, the ground may not be loaded yet. The mod holds the player (or the car) in the air, and looks once per tick whether the ground is there, for at most 5 seconds. Meanwhile the game and the mod go on. In our test the ground was there after one tick, also 4.5 kilometres away; a slower disk may need longer.

Explained in [chapter 4](../../docs/04-talking-to-the-game.md) (the teleport and the wait) and [chapter 5](../../docs/05-a-menu-and-settings.md) (the file).

## Build

Double-click `build.bat`, or type in a command window:

```bat
cd /d C:\modding-guide\examples\10-places
build.bat
```

Result: `build\Places.asi`. Or build and copy in one go with `build.bat "C:\path\to\your\mods"`, or by dropping the mods folder on `build.bat`.

## Install

Copy `build\Places.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- In `ViceHook.log`: `Places: started. Shift + End saves a place, ...`.
- End before you saved one: `Places: none saved yet. Shift + End saves one`.
- Shift + End: `Places: saved as Place 1`. A folder `mods\Places` with `places.txt` and `Places.log` in it.
- Walk or drive far away, press End: `Places: Place 1`, and you stand there again, facing the way you faced. If the ground is not loaded yet, you hang in the air until it is.
- In a car, End: the car goes there with you in it.
- Open `places.txt` in Notepad, rename `Place 1` to `Home`, save. End shows `Places: Home`.
- Write a broken line into the file, save: `Places: some lines of places.txt could not be used. See Places.log`. The other places still work. The mod writes the whole file again when you save the next place, and then the broken line and remarks of your own are gone.
- After 10 places: `Places: 10 places already. Delete some in places.txt`.
- Insert while you hang in the air, if you ever do: you fall to the ground normally (on a ViceHook older than 0.10.0, without unload handlers, its next copy does it, see `examples/common/note.h`).
- Restart the game: the places are still there.

## Remove

Delete `Places.asi` and the folder `Places` from the mods folder, and press Insert or restart the game.
