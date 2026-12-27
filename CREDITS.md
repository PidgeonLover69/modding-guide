# Credits

## Authors

- PidgeonLover
- Claude

Copyright (c) 2026 PidgeonLover. The text and the examples are under the MIT License (see [LICENSE](LICENSE)), except for the part named under "Game function names and ids" below.

## Tools and sources

The guide uses or points to the following. None of them is included in this repository unless it says so. Apart from PidgeonLover's own mods, the people named had no part in writing this guide.

### ViceHook, the mod loader

https://github.com/0x000NULL/vicehook, MIT License, Copyright (c) 2026 Ethan Aldrich.

Not included. The headers in `examples/common` were written for this guide. `loader.h`, `loader.def`, `newer.h`, `types.h` and `pad.h` declare functions that ViceHook exports, with the same names, argument types, value layouts and constants as ViceHook's SDK, so that the examples can link against ViceHook or look its functions up. `call.h` packs arguments into cells the same way as ViceHook's `nativecaller.h`. `hash.h` is the same well-known hash as the one in ViceHook's documentation. The arguments the examples pass to some natives, the camera kind name `DEFAULT_SCRIPTED_CAMERA` and the two weather names `sunny` and `fog` are taken from ViceHook's own code and cookbook. The facts about ViceHook in the chapters, and the versions in which its functions first came, come from its public source and documentation (version 0.35.0).

### Game function names and ids

The names, ids and argument types of the game functions in `examples/common/natives.h` come from the native database by modpapi and contributors, licensed under Creative Commons Attribution 4.0 (CC BY 4.0), https://creativecommons.org/licenses/by/4.0/. Changed: a few entries picked and turned into C++ calls. We took them from ViceHook's `natives.h`, which is made from that database.

### Dragon Mode

https://github.com/PidgeonLover69/dragon-mode, GNU General Public License 3.0, Copyright (c) 2026 PidgeonLover.

The main example of the guide. The chapters describe how it works and point to its files. The page "Living beside other mods" tells in our own words what its changelog says was fixed. No code from it is in the examples: they were written anew for this guide, the flight model of `examples/08-fly` too. The way `examples/05-camera` takes the picture back from the game follows Dragon Mode's. Some arguments the examples pass to natives are the ones Dragon Mode passes, and the chapters say so where they are used.

### Snowfall

https://github.com/PidgeonLover69/snowfall-mod, GNU General Public License 3.0, Copyright (c) 2026 PidgeonLover.

A snow mod, described in chapter 9 in general terms. Nothing from it is in this repository. The page "Living beside other mods" tells in our own words what its changelog says was fixed.

### Tools named in the chapters

Not included. Each is under its own licence:

- Blender, https://www.blender.org/ (chapter 7).
- DirectXTex and its `texconv`, https://github.com/microsoft/DirectXTex, MIT License, Copyright (c) Microsoft Corporation (chapter 7).

### Microsoft Build Tools for Visual Studio

https://visualstudio.microsoft.com/downloads/, under Microsoft's own licence terms.

Used to build the examples. Not included.

## Nothing from the game

This repository holds no code, files, pictures or data taken from the game.
