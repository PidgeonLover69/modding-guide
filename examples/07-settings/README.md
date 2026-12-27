# 07-settings: a settings file read while you play

A line of text on the screen whose text, place, size and colour come from a settings file, `mods\SettingsDemo\SettingsDemo.ini`. The mod writes that file with an explanation on each line the first time it runs. Change it in Notepad and save it while the game runs: within a second the line changes.

The same file names a key and a controller combination that show a message, so you can try out how players choose their own buttons.

A line that cannot be used keeps its normal value. The mod says so once on the screen, and lists the lines in its own log, `mods\SettingsDemo\SettingsDemo.log`.

The parts are in `examples/common`: `ini.h` and `settings.h` take the file apart, `settings_file.h` reads it again when it was saved, `files.h` reads and writes it on the disk and keeps the log. The text parts are tested in `examples/tests`.

Explained in [chapter 5](../../docs/05-a-menu-and-settings.md).

## Build

Double-click `build.bat`, or type in a command window:

```bat
cd /d C:\modding-guide\examples\07-settings
build.bat
```

Result: `build\SettingsDemo.asi`. Or build and copy in one go with `build.bat "C:\path\to\your\mods"`, or by dropping the mods folder on `build.bat`.

## Install

Copy `build\SettingsDemo.asi` into your mods folder, next to `ViceHook.dll`. Start the game, or press Insert if it already runs.

## What you should see

- At the top left, white: `Hello from the settings file. Change me in SettingsDemo.ini.`
- A new folder `mods\SettingsDemo` with `SettingsDemo.ini` and `SettingsDemo.log` in it.
- Open `SettingsDemo.ini` in Notepad, change `text` and `colour = FFD080FF`, save: within a second the line shows your text in gold.
- Change `size = 0.04`, save: bigger letters. `size = 5`: the size stops at 0.06, and a message names the line.
- Write `size = big`, save: a message `SettingsDemo.ini, line ... cannot be used, size stays 0.022`, and the line keeps its size.
- Press Pause (the normal `key`), or press both sticks in (the normal `pad`): `SettingsDemo: you pressed the key or the buttons from the file`.
- Change `key = Insert`, save: a message that Insert loads all plugins again, and Pause stays the key.
- Delete the file while the game runs: within a second it is there again, with the normal values.
- Insert: `SettingsDemo.log` goes on with a line `---- loaded again (Insert) ----` and a new start line.

## Remove

Delete `SettingsDemo.asi` and the folder `SettingsDemo` from the mods folder, and press Insert or restart the game.
