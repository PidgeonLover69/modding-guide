# Living beside other mods

Players run your mod together with others, start it late, and press Insert while it is busy. This page is about those three cases. Most of it comes from faults that Dragon Mode and Snowfall really had, found by players or by a review, and fixed. Their changelogs are public: [Dragon Mode](https://github.com/PidgeonLover69/dragon-mode/blob/main/CHANGELOG.md) and [Snowfall](https://github.com/PidgeonLover69/snowfall-mod/blob/main/CHANGELOG.md).

You need chapters 4 and 10. The parts about hooks and graphics need chapter 8.

## What went wrong, and the cure

| Version | What players saw | The cause | The cure |
|---|---|---|---|
| Dragon Mode 1.0.1 | A second dragon at a wrong place, several times a second | It sometimes took the camera of an earlier picture | Read the camera only from the right table, never past its end (chapter 8, step 3) |
| Dragon Mode 1.0.2 | The camera jumped into the dragon's body and stayed there | The game had taken the picture back to its own camera | Look in every tick and take the picture back at once (`keep` in `examples/05-camera`) |
| Dragon Mode 1.0.3, Snowfall 1.0.1 | At some starts: "cannot be drawn on this setup" | The mod was loaded a moment after the game had set up its graphics, and waited for good | Find the graphics that are already there; when that is not possible, say "loaded too late, start the game again" |
| Snowfall 1.0.1 | After Insert, no snow until the next start of the game | The new copy did not get going again after the reload | Start again from nothing in every new copy, and test Insert with the mod busy |
| Dragon Mode 1.0.4, Snowfall 1.0.2 | With both loaded: a warning that the two do not work together | Both put themselves between the game and the graphics driver, and could lead each other in a circle | Take each place once, and leave the other mod in its place |
| Dragon Mode 1.0.4, Snowfall 1.0.2 | With another mod loaded first, and both late: "loaded too late" | The search for the graphics did not look past the other mod | Search past the functions of other mods |
| Dragon Mode 1.0.5, Snowfall 1.0.3 | The mod stayed off, as on an unknown version of the game | Another loader brought it in at the very start, before ViceHook knew the game | Wait until the game is known, then check. Check in your script, not in `DllMain` |
| Dragon Mode 1.0.5 | After being put down far away, the player was held in place even though the game had moved them meanwhile | The mod waited for the ground and put the player back in every tick | When the game itself moves the player, stop holding: the game has the last word |

Three lessons stand out. A mod must work when it is loaded late. A mod must survive Insert. And two mods that hook the same thing must each leave the other alone.

## Loading late

A plugin does not always load before the game sets things up. Insert loads every plugin while the game runs, and another mod may load slowly first. So never count on seeing the start of anything:

- **Something you would meet when it is made, look for it instead.** A mod that waits to see the graphics device being made waits forever when it was made before. Windows gives the same device to everyone who asks for the same graphics card in the same program, so Dragon Mode asks again (`lookForDevice` in its `src/render/host.cpp`, chapter 8).
- **When you cannot get going, say why in one sentence.** "Dragon Mode was loaded too late. Close the game and start it again." is better than nothing at all, and much better than a mod that hangs.
- **Write into your log what you found:** the graphics card, its driver, the program, the ViceHook version. Both mods do since their fix. A bug report is then one file.
- **Plain script mods have it easy.** A script starts on the next frame after the plugin loaded, and natives work then. The examples of this guide need nothing more.

## Insert, and copies that stay

A reload (chapter 2) unloads every plugin and loads them again.

- **A simple plugin** only needs an unload handler that puts back what it changed (chapter 4). Every example from 03 on that changes the game has one. For a ViceHook older than 0.10.0, without unload handlers, they also leave a note for their next copy (`examples/common/note.h`, chapter 6).
- **Close your files.** A file you keep open stays open after your plugin is gone, and the next copy cannot open it again. `files::shutDown()` closes the log of `files.h`; call it in `DLL_PROCESS_DETACH`.
- **A plugin with hooks of its own, or with entries in other objects' tables,** may stay in memory after a reload: the game can still be inside one of its functions. Since ViceHook 0.32.0, ViceHook then keeps the plugin's old copy in memory until the game closes, and that old copy gets no `DLL_PROCESS_DETACH`. The new copy loads beside it, and two copies run. So stop your own threads in your unload handler too, not only in `DLL_PROCESS_DETACH`.
- **Or keep one copy on purpose.** Dragon Mode pins itself in memory, because its drawing must never be unloaded. A later copy finds the first one through a named piece of shared memory and runs the first copy's script, so that only one dragon exists (`DllMain` in its `src/plugin.cpp`). Decide early which way your mod goes.
- **Whatever happens only once at the start must happen again.** If your mod finds something when it loads (a device, a place in memory, a hook), a new copy after Insert must find it again, or get it from the copy that stayed. Snowfall 1.0.1 fixed a reload after which it did nothing until a restart.
- **Test it.** Press Insert five times in a row, with your mod busy each time: one menu, one creature, one camera, no faults in the log, and your own log goes on after each reload.

## Two mods on one hook

Many players run several mods that hook the same things. Behave like a guest:

- **Keep what was there, and call it.** When you put your function in front of something, keep the function that stood there before, which may be another mod's, and call it. Never call "the real one" past it. Dragon Mode's review found both mods calling Windows' `d3d12.dll` directly instead of the function that held the place before, which cut out the other mod, or an overlay installed as `d3d12.dll`. Both were fixed.
- **Take each place once.** Never take a table entry again while another mod's function stands there. If you do, each mod keeps the other's function as "the one before", and they call each other forever. Chapter 8, "Two mods that draw", shows `takeOnce`.
- **Break circles anyway.** Your own call can still come back round to you through another mod. A flag for each thread says "I am already inside":

  ```cpp
  // A part: a hook that passes its own calls on when they come back round.
  thread_local bool t_inside = false;

  void myHook(void* object) {
      if (t_inside) return before(object);   // our own call again: just pass it on
      t_inside = true;
      // ... your work ...
      before(object);                        // the function that stood here before you
      t_inside = false;
  }
  ```

  `before` is the function you kept when you took the place.
- **Use ViceHook's hooks where you can.** `hookInstall` (since ViceHook 0.12.0) puts your function in front of a function of the game and gives you a way to call the function as it was. ViceHook takes it out for you before a reload, and refuses a second hook on the same function through `hookInstall`, so two plugins cannot end up in a circle there. Its `expected` bytes check would put the game's bytes into your source; check your checksum yourself first (chapter 10), and pass none.
- **Read the controller only while the game is in front.** Dragon Mode's review found both mods opening their menus from a controller while another program was in front. `examples/common/pad.h` checks that.
- **Keys.** Choose keys that other mods rarely use, let players change them, and claim them with `inputClaim` (chapter 5). Use an input owner for a menu, so that two open menus do not both take the arrow keys.
- **Give the game back what you hold.** If two mods set the weather, the last one wins. A mod that sets it once and lets go when it is done does less harm than one that sets it in every frame.

## A test with other mods

Before a release, load your mod together with Dragon Mode, a mod menu and any other mod you can get, and go through this:

1. Start the game with all of them. Every mod says it started, and none says "loaded too late".
2. Open each menu, one after the other and both at once. The keys go to the menu on top.
3. Use your mod while the others are busy.
4. Press Insert five times. After each one, every mod works again, and your log goes on.
5. Take your mod out, press Insert, and check that the others still work.
