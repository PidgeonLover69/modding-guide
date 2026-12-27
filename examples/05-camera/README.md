# 05-camera: a camera of your own

**Page Up** switches to a camera of the mod's own. It follows the player from behind and a bit above, or the car the player drives, and turns softly after it. **Page Up** again gives the game's camera back. **Shift + Page Up** changes the distance: near, middle, far.

The game's camera comes back by itself when the player dies, when the picture fades to black, when the game switches to another character, and when the plugins are loaded again (Insert; on a ViceHook older than 0.10.0, without unload handlers, its next copy does it, see `examples/common/note.h`).

It shows the camera functions, a small piece of arithmetic in a file of its own (`follow.h`, tested in `examples/tests`), and handing control back in every case.

Explained in [chapter 4](../../docs/04-talking-to-the-game.md) and [chapter 6](../../docs/06-turning-the-player.md).

## Build

Double-click `build.bat`, or type in a command window:

```bat
cd /d C:\modding-guide\examples\05-camera
build.bat
```

Result: `build\Camera.asi`. Or build and copy in one go with `build.bat "C:\path\to\your\mods"`, or by dropping the mods folder on `build.bat`.

## Install

Copy `build\Camera.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- Page Up on foot: the view glides in 0.7 seconds to a place about 7 metres behind you and 2 metres up, looking at your back. Walk and turn: the camera turns after you, a moment late.
- In a car: the camera is twice as far behind.
- The mouse and the right stick do not move this camera. That is expected.
- Shift + Page Up: near, middle, far, then near again.
- Page Up again: the view glides back to the game's camera.
- The game sometimes switches back to its own camera, for example when you start to walk. The mod then takes the picture back at once, and says so once in `ViceHook.log`. If the game keeps its own camera: `Camera: the game does not show it here`, and this one goes off.

## Remove

Switch the camera off first (Page Up). Then delete `Camera.asi` from the mods folder and press Insert, or restart the game.
