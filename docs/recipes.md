# Recipes at a glance

"I want to ...", and where the code for it is. A recipe is a few functions in chapter 4, pasted into the recipe frame there. An example is a whole mod in `examples/`, ready to build.

| I want to ... | Look at | Natives and ViceHook functions it uses |
|---|---|---|
| Show a line of text | [01-hello](../examples/01-hello) | `drawText`, `drawRect` |
| React to a key or a controller button | [02-button](../examples/02-button), `input.h` | keyboard handler, `getPadState` |
| Fill the player's health | [02-button](../examples/02-button) | `GET_ENTITY_MAX_HEALTH`, `SET_ENTITY_HEALTH` |
| Make a car | [03-spawn](../examples/03-spawn), recipe 2 | `spawnVehicle`, `GET_ENTITY_MODEL` |
| Remove what I made | [03-spawn](../examples/03-spawn) | `DELETE_ENTITY`, `SET_VEHICLE_AS_NO_LONGER_NEEDED` |
| Move a thing I made, every tick | [11-follow](../examples/11-follow) | `SET_ENTITY_ROTATION`, `SET_ENTITY_VELOCITY` |
| Change the time or the weather | [04-weather](../examples/04-weather), recipe 3 | `SET_CLOCK_TIME`, `SET_WEATHER_TYPE` |
| Stop the clock | recipe 3 | `PAUSE_CLOCK` |
| Have a camera of my own | [05-camera](../examples/05-camera), recipe 5 | `CREATE_CAMERA`, `RENDER_SCRIPT_CAMS` |
| Open a menu | [06-menu](../examples/06-menu), `menu.h` | `blockGameInput`, `inputOwnerPush` |
| Let players change keys and numbers | [07-settings](../examples/07-settings), `settings_file.h` | files only |
| Make the player fly | [08-fly](../examples/08-fly), chapter 6 | `FREEZE_ENTITY_POSITION`, `SET_ENTITY_COORDS_NO_OFFSET` |
| Start a mod of my own with all of this | [09-template](../examples/09-template) | menu, settings, log, checks |
| Teleport, and wait for the ground | [10-places](../examples/10-places), recipe 1 | `SET_ENTITY_COORDS`, `HAS_COLLISION_LOADED_AROUND_ENTITY` |
| Remember things in a file of my own | [10-places](../examples/10-places) | `files::writeAll`, `ini.h` |
| Find the ground below a point | `groundBelow` in [08-fly](../examples/08-fly) | `GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD` |
| Make the people around run | recipe 4 | `worldGetNear`, `TASK_FLEE_PED` |
| An explosion | recipe 6 | `ADD_EXPLOSION` |
| Play a sound of my own | recipe 7 | `audioPlay` |
| Keep my own log | `files.h`, chapter 5 | `files::log` |
| Put things back on Insert | every example from 03 on, chapter 4 | `unloadHandlerRegister`, `note.h` |
| Stay off on a game version I do not know | [09-template](../examples/09-template), chapter 10 | `getGameVersion`, `nativeExists` |
| Keep the game from saving | [08-fly](../examples/08-fly), chapter 6 | `holdGameSaves` |
| Keep keys or sticks from the game | [08-fly](../examples/08-fly), chapter 5 | `blockGameKey`, `holdGamePad`, `blockGameInput` |
| Measure how long my tick takes | chapter 4, "The tick budget" | `QueryPerformanceCounter` |

## The keys of the examples

All examples can be loaded together, except 06-menu and 09-template, which both use Home. Your PC build may use some of these keys too.

| Example | Keyboard | Controller |
|---|---|---|
| 01-hello | none | none |
| 02-button | F9 | LB + D-pad left |
| 03-spawn | F7, Shift + F7 | none |
| 04-weather | F11, Shift + F11 | none |
| 05-camera | Page Up, Shift + Page Up | none |
| 06-menu | Home; in the menu: arrows, Enter, Backspace | LB + D-pad up; in the menu: D-pad, A, B |
| 07-settings | Pause (from its settings file) | LS + RS (from its settings file) |
| 08-fly | Page Down; while flying: W, A, S, D, Space, Ctrl | LS + RS; while flying: left stick, triggers |
| 09-template | Home (from its settings file) | LB + D-pad up (from its settings file) |
| 10-places | End, Shift + End | LB + D-pad down |
| 11-follow | Delete | LB + D-pad right |

07-settings and 08-fly both use LS + RS: with both loaded, that combination does both.
