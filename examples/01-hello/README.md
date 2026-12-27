# 01-hello: a line on the screen

The smallest mod in the guide. It draws a dark box with a line of text at the top left of the screen, writes one line into `ViceHook.log`, and shows a short message when it loads. It calls no game function, so it is a good test that building and loading work.

Explained in [chapter 3](../../docs/03-first-mod.md), part 1.

## Build

Double-click `build.bat`, or type in a command window:

```bat
cd /d C:\modding-guide\examples\01-hello
build.bat
```

Result: `build\Hello.asi`. To build and copy it into your mods folder in one go, drop the mods folder on `build.bat`, or type:

```bat
build.bat "C:\path\to\your\mods"
```

## Install

Copy `build\Hello.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- A message in the corner: `Hello: the mod is loaded`.
- At the top left, a dark box with white text: `Hello from my first mod. It has run for N s.` The number counts up once a second.
- In `ViceHook.log`: `Hello: started. Game build <number>, ViceHook <version>`.
- After Insert: the message again, and the seconds start from 0.

## Remove

Delete `Hello.asi` from the mods folder and press Insert, or restart the game.
