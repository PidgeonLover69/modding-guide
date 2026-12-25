# 2. Setting up

In this chapter you install the tools, build the first example, put it into the game, and load it again without a restart. At the end you know where to look when something goes wrong.

You need about 30 minutes, most of it for the download.

## Step 1: Make a copy of your saves

Do this first, before you load any mod you are working on. The game saves by itself, also while mods run. A mod with a fault can leave things in a save that you do not want.

1. Find your save folder. Where it is depends on your PC build. Recent ViceHook versions copy your saves by themselves when the game starts; older versions may not. Then `ViceHook.log` has a line with `save backup:` that names the save folder.
2. Copy the whole save folder to a place outside the game's folders, for example `Documents\save-copy`.

ViceHook's own copies go to `%LOCALAPPDATA%\ViceHook\save-backups`, the last 10 starts. They are on the same disk as your saves, so keep a copy of your own too.

## Step 2: Install the build tools

The examples are written in C++. To turn C++ into a plugin you need a **compiler** (it turns your text into machine code) and a **linker** (it puts the pieces together into one file). Microsoft gives both away for free as the "Build Tools for Visual Studio".

1. Open https://visualstudio.microsoft.com/downloads/ in your browser.
2. Further down the page, under "Tools for Visual Studio", download "Build Tools for Visual Studio 2022". A newer version works too.
3. Run the file you downloaded. The Visual Studio Installer opens.
4. Tick **Desktop development with C++**.
5. On the right side, under "Installation details", check that these two are ticked: an item that starts with **MSVC** and ends with **x64/x86 build tools**, and an item that starts with **Windows 11 SDK** (or Windows 10 SDK). They are ticked by default.
6. Press **Install**. It downloads several gigabytes. Wait until it says it is done.

You do not need the full Visual Studio. If you already have Visual Studio 2022 with "Desktop development with C++", you can skip this step.

## Step 3: Get the guide

1. On the guide's GitHub page, press **Code**, then **Download ZIP**.
2. Unpack the zip to a short path without spaces, for example `C:\modding-guide`. The steps below use that path.

If you use git, `git clone` the repository there instead.

The folders:

```text
C:\modding-guide
  docs\            the chapters
  examples\
    common\        headers that all examples share
    01-hello\      one example per folder, each with build.bat and README.md
    02-button\
```

## Step 4: Open the tools' command window

1. Open the Start menu and type `x64 Native`.
2. Start **x64 Native Tools Command Prompt for VS 2022** (or the one for your version). A black window opens. In it, the compiler is ready to use.
3. Type `cl` and press Enter.

You should see a line like this, with your own version number:

```text
Microsoft (R) C/C++ Optimizing Compiler Version 19.xx.xxxxx for x64
```

The examples' `build.bat` also finds the tools by itself in a normal command window. The x64 Native Tools window is the sure way.

## Step 5: Build the first example

In the same window, type:

```bat
cd /d C:\modding-guide\examples\01-hello
build.bat
```

The last line should be:

```text
Built build\Hello.asi
```

`build.bat` does two things. Both lines are in the file, so you can read them:

1. `lib` makes `build\ViceHook.lib` from `examples\common\loader.def`. That file lists the functions of `ViceHook.dll` that the examples use. The linker needs this list to connect your plugin to ViceHook. You do not need ViceHook's own SDK for this.
2. `cl` compiles `hello.cpp` and links it into `build\Hello.asi`.

## Step 6: Put it into the game

1. Find your mods folder: the folder that holds `ViceHook.dll`. Where it is depends on your PC build. ViceHook's [install page](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/install.md) lists it for each one.
2. Copy `build\Hello.asi` into that folder.
3. Start the game.

After the game has loaded, you see a dark box at the top left with the text `Hello from my first mod. It has run for N s.`, and the number counts up. A short message in the corner says `Hello: the mod is loaded`.

`build.bat` can do the copy for you. Give it the mods folder, in quotes:

```bat
build.bat "D:\Games\MyPCBuild\mods"
```

Use your own path. It builds, checks that `ViceHook.dll` is in that folder, and copies the plugin there.

## Step 7: Load it again without a restart

You do not need to restart the game after each change.

1. Change something in your plugin and build it again.
2. Copy the new `.asi` over the old one in the mods folder. This works while the game runs, because ViceHook runs a copy of each plugin.
3. In the game, press **Insert**.

ViceHook unloads every plugin, not only yours, and loads all of them again. A message says `Plugins reloaded: N unloaded, M loaded`. If Insert is already used by something else, the key can be changed with `reload_key` under `[keys]` in `ViceHook.ini`, in the mods folder. The `ready:` line in `ViceHook.log` names the key in use.

What to know about a reload:

- **It does not undo what your plugin did in the game.** A car it spawned stays. A setting it changed stays changed. Chapter 4 shows how to clean up.
- **Your plugin's variables start from zero.**
- **A plugin can end up loaded twice.** If a plugin keeps itself in memory (Dragon Mode does, because other code still points into it), or if the game is inside one of its hooks at the moment of the reload, the old copy stays and the new copy loads beside it. Then two copies run. Dragon Mode handles this in `DllMain` (`src/plugin.cpp`): a later copy finds the first one through a named piece of shared memory and runs the first copy's script, so that only one dragon exists. The examples in this guide keep nothing in memory, so this does not happen to them.

## Step 8: Read the logs

`ViceHook.log` in the mods folder is the first file to open when something is wrong.

- ViceHook starts a new one every time the game starts. Copy it before you start the game again if you need it.
- You can open it with Notepad while the game runs.
- Your plugin can write into it with `logLine`. The first example writes `Hello: started. Game build ..., ViceHook ...`.

Lines that tell you a plugin did not load (from ViceHook's documentation):

| The log says | Why |
|---|---|
| `did not load (Windows error 126)` | A DLL that the plugin needs is not there |
| `did not load (Windows error 127): it needs ...` | The plugin imports ViceHook functions that your ViceHook does not have; older versions may not have every function. A plugin can look such functions up at run time instead (chapter 3) |
| `did not load (Windows error 193)` | It is a 32-bit file, or not a DLL |
| `did not load (Windows error 1114)` | Its own `DllMain` failed |

A bigger mod keeps a log of its own, in its own folder. Dragon Mode writes `mods\DragonMode\DragonMode.log`. Chapter 5 shows how.

## Try this

1. Build `examples\01-hello` and load it, as above.
2. Open `ViceHook.log` and find the line `Hello: started.` What game build and ViceHook version does it name?
3. Open `examples\01-hello\hello.cpp` in Notepad. Change `Hello from my first mod.` to your own text. Save.
4. Build again with `build.bat "your mods folder"`, then press Insert in the game. Your text shows, and the seconds start again from 0.

## When it does not work

- **`cl` is not recognized.** You are in a normal command window and the tools are not installed, or not for 64 bit. Use "x64 Native Tools Command Prompt for VS 2022". If it is not in the Start menu, go back to step 2.
- **`build.bat` says "The Visual Studio C++ tools were not found".** Same cause. Open the Visual Studio Installer, press **Modify** on the Build Tools, and tick "Desktop development with C++".
- **`fatal error C1083: Cannot open include file: 'windows.h'`.** The Windows SDK is missing. In the Visual Studio Installer, press **Modify** and tick a "Windows 11 SDK" item on the right.
- **A window opens and closes at once.** You double-clicked `build.bat`. Run it from the command window instead, so that you can read what it says.
- **`LINK : fatal error LNK1104: cannot open file 'build\Hello.asi'`.** Something holds the file open. Close the program that has it open, or delete the `build` folder and build again.
- **"Could not copy it there".** The game may hold the file. This should not happen with a recent ViceHook, which loads a copy. Close the game, copy, and start it again.
- **Nothing shows in the game.** Check that `Hello.asi` is in the same folder as `ViceHook.dll`, not in a folder inside it. Then look in `ViceHook.log` for a line with `Hello.asi`.
- **The log says `no .asi plugins in ...`.** The folder it names is the real mods folder. Copy the plugin there.
- **Insert does nothing.** Another program may take the key, or it was moved. The `ready:` line in `ViceHook.log` names the key. ViceHook's console also has a `reload` command.
