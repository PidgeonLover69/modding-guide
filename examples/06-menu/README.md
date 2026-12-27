# 06-menu: a small menu of your own

**Home**, or **LB** and **D-pad up** together on a controller, opens a small menu at the left of the screen. **Home** again closes it.

| Row | What it does |
|---|---|
| Fill up health | Fills your health |
| Nothing hurts me | On: you cannot be hurt. Off: as before |
| Hour | Left and right set the hour of the game's clock |
| Weather | The game's own, sunny or fog |
| Close | Closes the menu |

Keys: the arrow keys move and change, Enter uses a row, Backspace closes. Controller: the D-pad moves and changes, A uses a row, B closes. While the menu is open, the game gets none of the keyboard, nor the D-pad, A and B. When ViceHook has `inputOwnerPush` (since 0.21.0; the menu looks it up at run time), the menu is also the owner of the input meanwhile, so another menu that does the same does not react to the same keys.

The menu itself is in `examples/common/menu.h` and `menu_model.h`, so that other mods can use it too. `examples/09-template` does.

Explained in [chapter 5](../../docs/05-a-menu-and-settings.md).

## Build

Double-click `build.bat`, or type in a command window:

```bat
cd /d C:\modding-guide\examples\06-menu
build.bat
```

Result: `build\MyMenu.asi`. Or build and copy in one go with `build.bat "C:\path\to\your\mods"`, or by dropping the mods folder on `build.bat`.

## Install

Copy `build\MyMenu.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- Home: a dark box with a blue title bar `My menu` and five rows. The first row is lighter: it is selected. Each value stands at the right in gold.
- Arrow down or D-pad down: the next row. Held, it moves on by itself after a short moment. From the last row it goes round to the first.
- On `Hour`, arrow right: the hour goes up, and the game's light changes at once. It stops at 23 and at 0.
- On `Nothing hurts me`, Enter or A: `On`. Fall from a height: no damage. Off again: damage as before.
- While the menu is open, the arrow keys, Enter and Backspace, the D-pad, A and B do nothing in the game. After Backspace or B closes the menu, the game does not see that key either.
- With `Nothing hurts me` on, switch to another character: the new one cannot be hurt, and the mod no longer protects the one before. (The game itself often keeps the character you do not play from being hurt, also without this mod.)
- Insert with `Nothing hurts me` on: after the reload you can be hurt again (on a ViceHook older than 0.10.0, without unload handlers, its next copy does it, see `examples/common/note.h`).

## Remove

Switch `Nothing hurts me` off and set `Weather` back to `The game's` first. Then delete `MyMenu.asi` from the mods folder and press Insert, or restart the game.
