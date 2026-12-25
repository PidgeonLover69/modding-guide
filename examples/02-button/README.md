# 02-button: a button that does something

Press **F9**, or hold **LB** and press **D-pad left** on a controller, and your health is filled up. A line at the top left shows your health, so you see the change.

It shows the three things almost every mod needs: a keyboard handler, reading the controller, and calling game functions from the script.

Explained in [chapter 3](../../docs/03-first-mod.md), part 2.

## Build

In "x64 Native Tools Command Prompt for VS 2022":

```bat
cd /d C:\modding-guide\examples\02-button
build.bat
```

Result: `build\Button.asi`. Or build and copy in one go with `build.bat "C:\path\to\your\mods"`.

## Install

Copy `build\Button.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- At the top left, a dark box: `Health X of Y.  F9 or LB + D-pad left fills it up.`
- Lose some health in the game, then press F9: a message `Button: health filled up`, and X becomes Y.
- The same with LB held and D-pad left pressed. While LB is held, D-pad left should do nothing in the game.
- In `ViceHook.log`: `Button: started, keyboard and controller`. If your ViceHook has no `getPadState` (older versions may not have it; the plugin looks it up at run time), it says `keyboard only`, and the controller does nothing.
- If you press the button while the player is dead: `Button: not now`.

## Remove

Delete `Button.asi` from the mods folder and press Insert, or restart the game.
