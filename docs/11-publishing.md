# 11. Publishing

Your mod works, and others should have it. This chapter is about everything around the code: the licence, the credits, the zip, the install text, version numbers, bug reports, and the list of things that must never be in what you publish.

## Choosing a licence

A licence says what others may do with your code. Without one, they may do almost nothing with it, not even fix a bug and share the fix. Put a file `LICENSE` with the whole text in the root of your repository and of your zip.

| Licence | In short | Choose it when |
|---|---|---|
| MIT | Anyone may use, change and share it, also in closed mods, as long as your copyright line and the licence stay with it | You want people to learn from it and build on it freely. This guide's examples are MIT |
| GPL 3.0 | Anyone may use, change and share it, but whoever shares a changed version must share its source under the GPL too | You want every mod built on yours to stay open. Dragon Mode is GPL 3.0 |

**What you took decides part of it for you.**

- **Code under the GPL** (Dragon Mode's, for example) makes your whole mod GPL. You must publish your source with every release.
- **Code under MIT or BSD** may go into a mod under any licence, but its notice must go along. Some ask for that notice also in the documentation of a binary release, not only in the source: BSD 2-clause does, for example MinHook, a common hooking library.
- **The native names and ids** in `natives.h` come from a database under CC BY 4.0. Keep the credit, and put it where players see it (your `CREDITS.md`, also inside the zip), not only in a comment in `natives.h`.
- **Models, textures and sounds** keep their own licences (chapter 7). A CC BY model needs its credit; a CC BY-SA model must stay CC BY-SA; an ND model cannot be used at all.

Your mod can have one licence for its code and others for its assets. Say so at the top of your `CREDITS.md`, as Dragon Mode does: "Dragon Mode as a whole is under the GNU General Public License, version 3. The model is under its own licence, named below."

## Credits

`CREDITS.md` names everyone whose work is in your mod. For each item:

- **Who**: the author or project, as they want to be named.
- **What**: the model, the code, the sound, the native list.
- **Where from**: a link to the page you took it from.
- **The licence**, with a link to its text.
- **What you changed**, in one sentence. CC licences ask for it.

Also say what your mod uses but does not include, such as ViceHook, so that players know they need it. Look at this guide's [CREDITS.md](../CREDITS.md) and at Dragon Mode's for two ways to write it.

## Packing

Players want one zip that they unpack into their mods folder. A layout that works:

```text
YourMod-Windows-v1.0.0.zip
  YourMod.asi              the plugin
  YourMod\                 its folder; the mod writes its settings and log here
    licenses\
      LICENSE.txt          your licence
      CREDITS.txt          your credits
      (the licence files of what you took, as they ask)
  INSTALL.txt              the install text
```

- **File names without spaces**, the same in the zip, the README and the mod's messages.
- **Only what the player needs.** No `build` folder, no `.obj` or `.lib` files, no `.pdb` files (they hold the folder names of your PC), no source unless your licence asks for it in the zip.
- **Make the zip with a script**, not by hand, so every release has the same layout. Dragon Mode's `pack.ps1` is one way: it copies the files into a folder, zips it and writes the zip's SHA-256 checksum beside it.
- **A checksum** (`YourMod-Windows-v1.0.0.zip.sha256`) lets players check that their download is whole and is yours. Windows' `certutil -hashfile file SHA256` shows the checksum of a file.

## Install text

Write it for a player who has never installed a mod. It should have:

1. **What you need**: the PC build with ViceHook, the oldest ViceHook version, the game version your mod knows (its build stamp), anything else.
2. **Install**: close the game; unpack the zip; copy `YourMod.asi` and the folder `YourMod` into the mods folder, next to `ViceHook.dll`; start the game; what you see first, and which key does what.
3. **Remove**: close the game, delete `YourMod.asi` and the folder `YourMod`. Say whether anything else was changed (it should not be).
4. **When it does not work**: the messages your mod shows, and what each means. Where the log files are.

Dragon Mode's `INSTALL.md` is a complete example, with a table of messages.

## Versions

- **Give every release a version**, like `1.0.0`. Raise the last number for fixes, the middle one for new things, the first one when settings files or keys change in a way players must know about.
- **Keep a changelog** (`CHANGELOG.md`): for each version, a few lines of what changed, in the player's words.
- **Name the game version** your mod was made for. For a mod that only calls natives, say which version you tested; for one that reads the game's memory, say that it works on that version only, and stays off on others.
- **Write the version into your log** at every start (09-template does), so a bug report tells you which one the player has.
- **Tell ViceHook what you need.** Since 0.21.0, ViceHook reads a file `YourMod.manifest.ini` beside `YourMod.asi`:

  ```ini
  [plugin]
  min_vicehook = 0.2.0
  ```

  Set `min_vicehook` to the oldest version you know your mod loads on, not higher: functions you look up at run time do not count. A player whose ViceHook is too old then gets a plain message instead of a plugin that silently does not load. A ViceHook older than 0.21.0 does not read the file at all. With `version`, `github` and `asset` the manifest also lets ViceHook tell players about a newer release of your mod. ViceHook's [plugin page](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/asi-mods.md) lists all keys.

## Bug reports

Make it easy to send a good one. In your README, ask for:

- `ViceHook.log` and your mod's own log, from the run where it went wrong (ViceHook starts a new log at every start, so copy it before starting the game again);
- the ViceHook version (the first line of `ViceHook.log`), the PC build and its version, the game's build stamp (your log has it);
- the graphics card and its driver version, for a mod that draws;
- the other mods in the mods folder;
- what they did, what they expected, and what happened instead.

ViceHook can also put all of that into one zip: type `bundle` in its console. Its [bug report page](https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/report-a-bug.md) says more, also this: `ViceHook.log` has folder paths in it that can show the player's Windows user name, and the zip from `bundle` replaces it. Tell your players that before they post a log in public. On GitHub, an issue template with these questions saves you asking them each time.

## What never to include

Not in the zip, not in the repository, not in a comment, not in a commit message:

- **Anything from the game**: its program code or bytes of it (keep checksums, chapter 10), its models, textures, sounds, music, texts, lists copied from its files, pictures of its files. Not the game itself or parts of it, and no way to get them.
- **Ways around the game's protection or its shop**: nothing that unlocks paid content, nothing that gets around copy protection or anti-cheat software.
- **Anything for online play.** Mods made with this guide are for offline single player.
- **Other people's mods or ViceHook itself.** Link to them instead. ViceHook's licence would allow it, but players should get it from its own release page, in its newest version.
- **Code from projects that were taken down**, or links to them.
- **Your private things**: your real name if you do not want it known, your e-mail, your Windows user name and folder paths (they hide in logs, `.pdb` files and build output), keys and passwords of any service.
- **Work notes and internal names**: a work log, notes from testing, names of private builds or test runs. Dragon Mode's review found its work log full of them; it stays out of the public repository and the zip.
- **Assets whose licence does not allow it** (chapter 7).

Before you publish, search the whole folder and its git history for your user name and for words from this list. A search that finds nothing is worth the five minutes.

## Try this

1. Write a `CREDITS.md` for `examples/08-fly` as if you published it: what in it is yours, what is from the guide (MIT), what is under CC BY.
2. Make a zip of `08-fly` with the layout above, by hand. Then write the steps down as a script.
3. Write an `INSTALL.txt` for it, and give it to a friend who has never installed a mod. Watch where they get stuck.
4. Make the SHA-256 checksum of your zip with `certutil -hashfile`.

## When it does not work

- **Players say "it does nothing".** Ask for `ViceHook.log`. Most often the `.asi` is in a folder inside the mods folder, or their ViceHook is older than your mod needs (a manifest helps).
- **Players get "Windows error 127".** Your plugin imports a ViceHook function their version does not have. Look it up at run time instead (`newer.h`), or say the version in the manifest. [examples/common](../examples/common/README.md#which-vicehook-you-need) says which function came with which version.
- **Players get "Windows error 126".** Your plugin needs a DLL they do not have. Build with `/MT`, as the examples' `build.bat` does, so that the C++ runtime is inside your plugin.
- **A virus scanner warns about the zip.** New, unsigned DLLs are often flagged. Publish the source, the build command and the checksum, so that anyone can check what is inside.
- **Someone copied your mod without credit.** Your licence says what they must do. Ask them politely first.
