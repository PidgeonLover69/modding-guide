# When nothing happens

Your mod does nothing, and you do not know why. Go through these checks in this order. Each one rules out a whole part of the chain, from ViceHook to your own code, so the first check that fails is where the fault is.

Keep `ViceHook.log` open in Notepad while you go (it is in the mods folder). Most checks are a line in it.

| # | Check | How | If it fails |
|---|---|---|---|
| 1 | ViceHook runs | `ViceHook.log` exists, has today's time, and has a line that starts with `ready:` | The PC build did not load ViceHook. ViceHook's [install page](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/install.md) says where the mods folder is for each PC build. With `anti-cheat ... ViceHook stays off`, it stays off on purpose: offline single player only |
| 2 | Your plugin is in the right folder | It lies beside `ViceHook.dll`, not in a folder inside it. A line `no .asi plugins in ...` names the folder ViceHook looked in | Move it there. ViceHook does not look into folders inside the mods folder |
| 3 | It is your new build | The file's date in the mods folder is the time of your last build | Copy it again, or build with `build.bat "your mods folder"`, then press Insert |
| 4 | It loaded | A line `plugin YourMod.asi loaded` | A line `did not load (Windows error ...)` says why: 126 a DLL is missing, 127 your ViceHook is too old for a function you import, 193 it is not a 64-bit DLL, 1114 your `DllMain` failed (chapter 2) |
| 5 | Its script started | The line your script writes first, like `Hello: started.` | `scriptRegister` was not called in `DllMain`, or `DllMain` returned early. Do nothing else in `DllMain` |
| 6 | It did not crash | No line with `faulted` and your plugin's name | The line names the place, like `YourMod.asi+0x1A2B`. After three faults ViceHook switches the plugin off. Fix it, build, press Insert |
| 7 | It does not stay off on purpose | Your mod's own log (in `mods\YourMod\`) says what its checks found | It says which check failed: a ViceHook that is too old, an unknown game version, a missing native (chapter 10) |
| 8 | Its drawing shows | A line of text drawn in every tick, like `01-hello` does | The drawing is not inside the loop before `scriptWait(0)`, or its colour ends in `00`, which is fully see-through |
| 9 | The key arrives | Draw something when the key is pressed, or `logLine` it | The game window must be in front. No keys reach plugins while ViceHook's console is open. Another mod or the PC build may use the key: try another one. Keys read with Windows' `GetAsyncKeyState` vanish while a menu holds the keyboard; use ViceHook's keyboard handler (chapter 3) |
| 10 | The controller arrives | The start line says `keyboard and controller`, not `keyboard only` | Your ViceHook is older than 0.6.0. The game window must be in front. Hold the first button of a combination, then press the second |
| 11 | The natives answer | Draw what a native answers, like the player's health in `02-button` | All zero: a native that does not exist in this version answers zero, and so does one called from the wrong place. Call natives only from your script and your unload handler, never from `DllMain` or a keyboard handler. `ViceHook.log` names a native that crashed |
| 12 | The native does what its name says | Call it in ViceHook's console with the same values | A `corroborated` or `guide` name may be wrong. Look for another native with a similar name (chapter 4) |
| 13 | The game does not undo it | Set the value again a second later and watch | The game's own scripts set some things back. Say them again every half second, as Dragon Mode does (chapter 6). Another mod may set the same thing: take the others out one by one |

## After Insert, nothing happens any more

- Every plugin starts again after Insert, so check 5 again: the start line should be there a second time.
- A plugin that keeps a file open cannot open it again in its next copy. The examples close their log with `files::shutDown()` in `DLL_PROCESS_DETACH`.
- Something your mod found once at the start must be found again by the new copy ([Living beside other mods](beside-other-mods.md)).

## When you ask someone for help

Send your `ViceHook.log` and your mod's own log from the run where it went wrong (ViceHook starts a new log at every start, so copy it first), your ViceHook version (the first line of the log), your PC build, and what you did, what you expected and what happened. Logs can hold your Windows user name in folder paths; ViceHook's console command `bundle` makes a zip without it (chapter 11).
