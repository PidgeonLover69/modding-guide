# examples/common: shared headers

Every example includes some of these. They were written for this guide (MIT License), except the names and ids in `natives.h` (CC BY 4.0, see [CREDITS.md](../../CREDITS.md)). Every file is a header: an example needs no other file to build, only `/I..\common`.

| File | What it is |
|---|---|
| `loader.h` | The functions of `ViceHook.dll` that the examples import, with a comment for each |
| `loader.def` | The same functions as a list. `build.bat` turns it into `ViceHook.lib`, which the linker needs |
| `newer.h` | ViceHook functions that older versions may not have (unload handler, `spawnVehicle`, sound, input owner and more), looked up while the game runs, so that the examples still load on a ViceHook without them |
| `note.h` | A note that outlives the plugin: after Insert, its next copy finds it and puts back what was left changed. For a ViceHook without unload handlers |
| `types.h` | Handles (`Entity`, `Ped`, `Vehicle`, `Object`) and positions (`Vector3`) |
| `call.h` | `game::call<Result>(id, arguments...)`: calls a game function by its id |
| `natives.h` | The game functions the examples call |
| `hash.h` | `joaat`: the hash the game uses for names, such as a weather or a camera kind |
| `pad.h` | Reads the controller through ViceHook, if it can |
| `input.h` | Which keys and buttons are held and which were just pressed, from ViceHook's keyboard handler and `pad.h` |
| `keys.h` | Names of keys and buttons for settings files ("Page Up", "LB + D-pad up"), and checks for choices that get in the way |
| `menu_model.h` | What a small menu knows and how it answers a press, without drawing |
| `menu.h` | The menu drawn on the screen and used with keys and a controller |
| `ini.h` | Takes a settings file of "name = value" lines apart |
| `settings.h` | A settings file described by a table, read into your variables, written with explanations |
| `files.h` | The plugin's own folder, whole files read and written safely, and a log of its own |
| `find-msvc.bat` | Finds the Visual Studio C++ tools for `build.bat` |

`keys.h`, `menu_model.h`, `ini.h`, `settings.h` and `hash.h` contain no Windows code. `examples/tests` tests them on any computer.

If you add a ViceHook function to `loader.h`, add its name to `loader.def` too, or the build stops with an "unresolved external symbol" error. Add only functions that your ViceHook has: a plugin that imports a missing one does not load (`Windows error 127` in `ViceHook.log`). For a function that older versions may not have, use `newer.h` instead.
