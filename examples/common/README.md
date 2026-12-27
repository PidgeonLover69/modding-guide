# examples/common: shared headers

Every example includes some of these. They were written for this guide (MIT License), except the names and ids in `natives.h` (CC BY 4.0, see [CREDITS.md](../../CREDITS.md)). Every file is a header: an example needs no other file to build, only `/I..\common`.

| File | What it is |
|---|---|
| `build-plugin.bat` | The build steps. Each example's `build.bat` is one line that calls it with its own name |
| `find-msvc.bat` | Finds the Visual Studio C++ tools for `build-plugin.bat` |
| `loader.h` | The functions of `ViceHook.dll` that the examples import, with a comment for each |
| `loader.def` | The same functions as a list. The build turns it into `ViceHook.lib`, which the linker needs |
| `newer.h` | ViceHook functions that older versions do not have, looked up while the game runs, so that the examples still load on a ViceHook without them |
| `note.h` | A note that outlives the plugin: after Insert, its next copy finds it and puts back what was left changed. For a ViceHook without unload handlers |
| `types.h` | Handles (`Entity`, `Ped`, `Vehicle`, `Object`) and positions (`Vector3`) |
| `call.h` | `game::call<Result>(id, arguments...)`: calls a game function by its id |
| `natives.h` | The game functions the examples call |
| `hash.h` | `joaat`: the hash the game uses for names, such as a weather or a camera kind |
| `pad.h` | Reads the controller through ViceHook, if it can, and only while the game is in front |
| `input.h` | Which keys and buttons are held and which were just pressed, from ViceHook's keyboard handler and `pad.h` |
| `keys.h` | Key codes and controller bits by name, names for settings files ("Page Up", "LB + D-pad up"), and checks for choices that get in the way |
| `menu_model.h` | What a small menu knows and how it answers a press, without drawing |
| `menu.h` | The menu drawn on the screen and used with keys and a controller |
| `ini.h` | Takes a file of "name = value" lines apart |
| `settings.h` | A settings file described by a table, read into your variables, written with explanations |
| `files.h` | The plugin's own folder, whole files read and written safely, and a log of its own |
| `settings_file.h` | A settings file on the disk: written fresh when it is missing, read again when the player saves it |

`keys.h`, `menu_model.h`, `ini.h`, `settings.h` and `hash.h` contain no Windows code. `examples/tests` tests them on any computer.

## Which ViceHook you need

The examples import a few ViceHook functions directly. The oldest of them, `blockGameInput` and `showNotification`, came with ViceHook 0.2.0, so every example needs 0.2.0 or newer. Everything else they look up while the game runs, and do without when it is missing. This table says since which version ViceHook has each function the guide uses, from ViceHook's `sdk/abi/exports.txt` (version 0.35.0):

| Since | Function | Used by |
|---|---|---|
| 0.1.0 | `scriptRegister`, `scriptWait`, natives, keyboard handlers, `drawText`, `drawRect`, `logLine` | every example |
| 0.2.0 | `blockGameInput`, `showNotification` | every example |
| 0.3.0 | `spawnVehicle`, `spawnPed`, `spawnObject` | 03-spawn, 11-follow, recipe 2 |
| 0.6.0 | `getPadState` (the controller) | every example with a controller |
| 0.9.0 | `blockGameKey` | 08-fly |
| 0.9.1 | `holdGameSaves` | 08-fly |
| 0.10.0 | `unloadHandlerRegister` | every example that changes the game |
| 0.12.0 | `getHookFeature`, `memRead`, `memWrite`, `hookInstall` | chapter 10 |
| 0.14.0 | `audioPlay` | recipe 7 |
| 0.20.0 | `inputClaim` | chapter 5 |
| 0.21.0 | `inputOwnerPush`, `inputOwnerPop`; the plugin manifest | `menu.h`, chapter 11 |
| 0.31.0 | `holdGamePad`; ViceHook's own copies of your saves | 08-fly, chapter 2 |
| 0.32.0 | `worldGetNear`; old copies of a plugin kept after a reload | recipe 4, chapter 10 |

If you add a ViceHook function to `loader.h`, add its name to `loader.def` too, or the build stops with an "unresolved external symbol" error. Add only functions that your ViceHook has: a plugin that imports a missing one does not load (`Windows error 127` in `ViceHook.log`). For a function that older versions do not have, use `newer.h` instead.
