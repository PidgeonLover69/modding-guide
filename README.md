# Modding guide: your own mods with ViceHook

This guide shows you how to make your own mods for the game on Windows, from nothing to your own idea. It comes with small example mods that you can build, load and change.

Written by PidgeonLover and Claude.

This guide is for offline single player only. Nothing in it is for online play.

## Who it is for

You can use a PC well, and the game already runs on your PC with mods. You have never made a mod, and maybe you have never compiled a program. That is fine: chapter 2 starts at "install the tools", and every step can be followed as it is written.

The main example is [Dragon Mode](https://github.com/PidgeonLover69/dragon-mode), a mod that turns the player into a dragon. Many people asked how it was made and how to make other mods like it. The chapters point to the parts of it that show each idea.

## Contents

| | Chapter | What you learn |
|---|---|---|
| 1 | [How it fits together](docs/01-how-it-fits.md) | The PC build, the mod loader, plugins, the script's tick, what a mod can and cannot do |
| 2 | [Setting up](docs/02-setting-up.md) | The build tools, building, where the mod goes, loading again without a restart, logs, a copy of your saves |
| 3 | [Your first mod](docs/03-first-mod.md) | A line on the screen, and a button that does something |
| 4 | [Talking to the game](docs/04-talking-to-the-game.md) | Calling the game's functions, finding the right one, handles, waiting for things to load, the tick budget, cleaning up, seven small recipes |
| 5 | [A menu and settings](docs/05-a-menu-and-settings.md) | Your own menu, keys and buttons that people can change, a settings file read while playing, a log, living with other mods |
| 6 | [Turning the player into something](docs/06-turning-the-player.md) | How Dragon Mode moves the player, a small flight model, a camera of your own, handing back control, saving meanwhile |
| 7 | [Your own creature or object](docs/07-your-own-creature.md) | A model with a licence that allows it, cleaning it in Blender, bones, clips, detail steps, textures, packing |
| 8 | [Drawing it yourself](docs/08-drawing-it-yourself.md) | Adding your own draws to the game's picture, shadows, glow, putting every state back, testing safely, lessons learned |
| 9 | [Weather and the look of the world](docs/09-weather-and-look.md) | Time, weather and screen looks, and what a snow mod does, in general terms |
| 10 | [Not breaking other people's games](docs/10-not-breaking-other-peoples-games.md) | Version checks, guarded reads, staying off, threads, two mods on one hook, reloads, performance, a test list |
| 11 | [Publishing](docs/11-publishing.md) | Licences, credits, packing, install text, versions, bug reports, what never to include |
| 12 | [Ideas for mods](docs/12-ideas-for-mods.md) | From easy to hard, each with the chapters it needs and a first step |

## Examples

Each folder under [examples](examples) is one small, complete mod with its own `build.bat` and `README.md`.

| Folder | What it does |
|---|---|
| [01-hello](examples/01-hello) | A line of text at the top of the screen |
| [02-button](examples/02-button) | F9, or LB and D-pad left on a controller, fills up your health |
| [03-spawn](examples/03-spawn) | F7 remembers the car you sit in and puts a copy of it in front of you; the mod removes its cars again |
| [04-weather](examples/04-weather) | F11 moves the clock on; Shift + F11 changes the weather |
| [05-camera](examples/05-camera) | Page Up switches to a camera of your own that follows you, and back |
| [06-menu](examples/06-menu) | Home, or LB and D-pad up, opens a small menu of your own |
| [07-settings](examples/07-settings) | A line on the screen set by a settings file that is read again while you play |
| [08-fly](examples/08-fly) | Page Down, or both sticks pressed in, lets the player fly with a small flight model |
| [09-template](examples/09-template) | A clean start for your own mod: menu, settings, log, version check |

[examples/common](examples/common) holds the small headers that all examples share. [examples/tests](examples/tests) tests the parts of them that are only arithmetic and text, without the game.

Each example uses its own keys, so you can load several at once. Your PC build may use some of them too, often F7, F9 or F11: then both things happen. To change a key, change `kKey` at the top of the example's `.cpp` file. 06-menu and 09-template both use Home: load one of them at a time.

## Your first mod in 20 minutes

This is the short version. Chapters 2 and 3 have every step and what to do when one fails.

1. Make a copy of your saves.
2. Install "Build Tools for Visual Studio 2022" from Microsoft, with "Desktop development with C++".
3. Download this guide and unpack it, for example to `C:\modding-guide`.
4. Open "x64 Native Tools Command Prompt for VS 2022" from the Start menu.
5. Type:

   ```bat
   cd /d C:\modding-guide\examples\01-hello
   build.bat
   ```

   It ends with `Built build\Hello.asi`.
6. Copy `build\Hello.asi` into your `mods` folder, the folder that holds `ViceHook.dll`.
7. Start the game. A line at the top left says `Hello from my first mod.`
8. Open `hello.cpp` in Notepad, change the text, build again, copy the file again and press Insert in the game. Your new text shows.

## What you need

- The game running on Windows through a PC build that loads ViceHook. If you already use a mod menu, you most likely have it.
- [ViceHook](https://github.com/0x000NULL/vicehook), the mod loader. It is not part of this guide.
- The free Visual Studio Build Tools (chapter 2).

Tested on Windows 11 with an NVIDIA card and ViceHook 0.3.2: all nine examples were built, loaded and used with the keyboard, and they did what their README says. One exception: in the first run of `05-camera` the game took its own camera back when the player walked. The example now watches for that. In the second run its camera stayed on while walking and in a car, but the game did not try to take it back, so that part of the code has not been seen at work. Not tested: controllers, other graphics cards, and the parts that only newer ViceHook versions have.

The loader functions the examples use were compared with ViceHook's public SDK, version 0.34.0. Older versions may not have all of them. The examples import only the basic ones; the others, for example the clean-up when you press Insert, they look up while the game runs, do without them when they are missing, and say so in `ViceHook.log` or on the screen.

## Licence

The text and the examples are under the MIT License: see [LICENSE](LICENSE). The names and ids of the game functions in `examples/common/natives.h` come from a community database under CC BY 4.0: see [CREDITS.md](CREDITS.md).

How to help: [CONTRIBUTING.md](CONTRIBUTING.md).
