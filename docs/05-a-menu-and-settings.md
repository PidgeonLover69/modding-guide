# 5. A menu and settings

A mod with more than one or two keys needs a menu, and players want to choose their own keys and numbers. This chapter builds both: a small menu drawn with ViceHook's boxes and text, and a settings file that the mod reads again while the game runs. It ends with what to do so that your mod gets along with other mods.

The examples [06-menu](../examples/06-menu), [07-settings](../examples/07-settings), [09-template](../examples/09-template) and [10-places](../examples/10-places) belong to this chapter. The shared parts are in `examples/common`: `menu_model.h`, `menu.h`, `keys.h`, `input.h`, `ini.h`, `settings.h`, `settings_file.h` and `files.h`.

## Keys, held and pressed

Chapter 3 noted a key press in the keyboard handler and acted on it in the script. A menu needs more: is a key held now, was it pressed in this tick, are two controller buttons held together. `examples/common/input.h` keeps that for you:

```cpp
// A part: how every example from 03 on reads keys and buttons.
// In DllMain:   keyboardHandlerRegister(input::onKey);   (and Unregister when unloaded)
// In each tick:
input::frame();                                  // first: takes in what happened since the last tick
if (input::pressed(keys::kHome)) { /* ... */ }   // Home went down in this tick
if (input::down(keys::kShift)) { /* ... */ }     // Shift is held
if (input::comboPressed(keys::kLB | keys::kDpadUp)) { /* ... */ }  // both held, and just now
```

- `input::onKey` is the keyboard handler. It only writes down which keys are held and how often each went down.
- `input::frame()` turns that into "pressed in this tick", and reads the controller. A tap shorter than one frame still counts.
- `input::padPressed(keys::kA)` is true in the tick in which one button went down.
- The controller is read only while the game window is in front (`pad.h` checks). ViceHook passes controller buttons on also while the game is only visible behind another window, and a player in another program should not open your menu by accident.

Why not ask Windows with `GetAsyncKeyState`? Because of other mods. While a menu keeps the keyboard from the game, the loader makes Windows' key functions answer "no key pressed" for those keys, to the whole game and so to every plugin too (ViceHook's documentation says so for `GetAsyncKeyState`). ViceHook's keyboard handler still gets the keys. The same goes the other way: while your menu holds the keys, a mod that asks Windows sees nothing. Dragon Mode's `src/game.cpp` reads all keys through the handler for this reason.

## A small menu of your own

`examples/06-menu/mymenu.cpp` is a whole menu in about 100 lines, most of them its rows. The menu itself is shared, so that your own mods can use it.

### The rows

A menu is a list of rows (`menu_model.h`):

| Kind | What it is | Left, right | Enter or A |
|---|---|---|---|
| `Action` | Does something | nothing | uses it |
| `Toggle` | On or off | switches | switches |
| `Number` | A whole number from `lo` to `hi`, in steps of `step` | down, up; stops at the ends | nothing |
| `Choice` | One of a few names | the one before, the next; goes round | the next |

06-menu's rows:

```cpp
// A part: the rows of examples/06-menu/mymenu.cpp.
enum { kHeal, kSafe, kHour, kWeather, kClose, kRowCount };
const char* const kWeatherRow[] = {"The game's", "Sunny", "Fog"};

menu::Row g_rows[kRowCount] = {
    // label               kind                  value lo  hi step names
    {"Fill up health",   menu::Kind::Action, 0,    0,  1,  1,  nullptr},
    {"Nothing hurts me", menu::Kind::Toggle, 0,    0,  1,  1,  nullptr},
    {"Hour",             menu::Kind::Number, 12,   0,  23, 1,  nullptr},
    {"Weather",          menu::Kind::Choice, 0,    0,  2,  1,  kWeatherRow},
    {"Close",            menu::Kind::Action, 0,    0,  1,  1,  nullptr},
};
menu::Menu g_menu("My menu", g_rows, kRowCount);
```

The `enum` gives each row a name, so that the code below says `kHour` and not `2`. `kRowCount` counts them by itself.

### The tick

In each tick, the script calls the menu and acts on what it answers:

```cpp
// A part: the loop of examples/06-menu/mymenu.cpp, shortened.
input::frame();
const menu::Answer a = g_menu.tick(g_module);   // opens, closes, moves, changes
if (a.event == menu::Event::Used || a.event == menu::Event::Changed) act(a.row);
g_menu.draw();                                  // every tick, or it is gone
scriptWait(0);
```

`act(row)` in 06-menu is a `switch` with one `case` per row. For `kHour` it calls `CLOCK::SET_CLOCK_TIME` with the row's new value, for `kSafe` `ENTITY::SET_ENTITY_INVINCIBLE`. To add a row: add a name to the `enum`, a line to `g_rows`, and a `case` to `act`.

What `menu.h` does for you in `tick`:

- **Opening.** `openKey` or the combination `openPad` opens and closes it. 06-menu sets Home and LB + D-pad up.
- **Moving.** The arrow keys or the D-pad move and change. Held, they repeat: one step at once, then after 0.4 seconds one every 0.1 seconds. ViceHook's handler sends no repeats of its own, so `menu::Repeat` makes them.
- **Keeping the keys from the game.** While the menu is open, the game gets none of the keyboard, nor the D-pad, A and B (next section).
- **Closing cleanly.** After Backspace or B closes the menu, the game does not see that key until it is let go. Otherwise the game would get the second half of the press, and B would do its own work in the game.

`draw()` draws a dark box at the left of the screen, a title bar and one line per row, with the value at the right. The numbers for place and size are at the top of `draw()` in `menu.h`; change them there.

### Keeping keys and buttons from the game

Two ViceHook functions keep input from the game. Both last one frame, so the menu calls them in every frame it is open:

- `blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV)` keeps every key, and the D-pad, A and B, from the game.
- `inputOwnerPush(module, name, block)` makes the menu the **owner** of the input until `inputOwnerPop`. ViceHook then keeps `block` from the game by itself, and another plugin that also uses an owner gets no keys while yours is on top. So two menus that are open at once do not both react to the same arrow key. ViceHook has it since 0.21.0, and takes a plugin's owners away by itself when the plugin is unloaded. `menu.h` looks it up at run time through `newer.h` and uses `blockGameInput` when it is missing.

A plugin that never uses an owner keeps getting its keys while your menu is open. Its hotkeys still work. That is ViceHook's rule, and it is why a key you choose for your mod should be one that other mods rarely use.

Other controller buttons, like the triggers or the sticks, are kept from the game with `holdGamePad` (since ViceHook 0.31.0). `examples/08-fly` looks it up at run time and says in `ViceHook.log` when it is missing.

## Keys and buttons that players can change

Every key is taken by somebody. Function keys are used by PC builds, overlays and other mods; ViceHook's own documentation has a list. So let players choose, and choose a sensible key for them at first.

`examples/common/keys.h` gives keys and buttons names for a settings file:

- **Keys**: `F1` to `F12`, `A` to `Z`, `0` to `9`, `Home`, `End`, `Page Up`, `Page Down`, `Pause`, `Num 0` to `Num 9` and a few more, or `none`. `keys::keyFromName("page up")` gives the key's code; upper and lower case and spaces do not count.
- **Controller combinations**: two or more of `LB`, `RB`, `LS`, `RS`, `View`, `Menu`, `D-pad up`, `D-pad down`, `D-pad left`, `D-pad right`, `A`, `B`, `X`, `Y` with `+` between them, like `LB + D-pad up`. `keys::padFromName` reads them.

Some choices get in the way of playing. `keys::keyProblem` and `keys::padProblem` say why, and `settings.h` then keeps the normal key:

- Insert loads all plugins again. Escape opens the game's pause menu.
- The arrow keys, Enter and Backspace move around in menus. W, A, S, D, Space, Shift and Ctrl are needed for walking and driving.
- One controller button alone is needed for playing: a combination needs two. Menu opens the pause menu.

What these lists do not know: which buttons the game itself uses for what, and which keys the player's other mods use. Two more things Dragon Mode learned about controller buttons:

- **LB opens the game's weapon wheel while it is held.** A quick LB and D-pad is fine; a slow one may flash the wheel up. Dragon Mode keeps the wheel back for a moment while LB is held, with a game function that needs the game's own control names, which this guide does not list.
- **View opens the game's map at once, and then every script stands still**, yours too. So a combination with View can never be finished by a script. Dragon Mode works around it, and only one mod should do that at a time; better leave View out.

We made this mistake with our own mods: a new one took the menu key of an older one, and its controller buttons started something in another. Dragon Mode uses End and Delete, Snowfall uses Page Down. Write down the keys of all your mods in one place, and test them together.

## Things on the screen

A meter, a warning, a small map, a message: whatever your mod shows while playing, somebody will not want it.

- **One switch for everything, and one for each thing.** The mod must work just as well with all of them off.
- **Let players change place and size.** Another mod may already sit in your corner.
- **Hide them when the game shows its own things**: in the pause menu, and while the phone is out. Ours lay over the pause menu and the phone at first.
- **Start with little.** Only show at first what the player needs. The rest waits in the menu.

## A settings file read while playing

`examples/07-settings` keeps its settings in `mods\SettingsDemo\SettingsDemo.ini`. The first time it runs, it writes the file with a line of explanation above each setting:

```text
; SettingsDemo. Save this file and the change counts within a second, also while you play.
; A line that cannot be used keeps its normal value. Delete this file to start over.

; 1 shows the line, 0 hides it.
show_line = 1

; The text of the line, up to 119 letters.
text = Hello from the settings file. Change me in SettingsDemo.ini.

; Where the line starts, from 0 (left edge) to 0.95.
x = 0.02
```

(A part: the start of the file. The mod writes the rest the same way.)

### Describing the settings once

The mod lists its settings once, in a table (`settings.h`): the name in the file, the type, the variable it goes into, the range, and the explanation.

```cpp
// A part: two lines of the table in examples/07-settings/settingsdemo.cpp.
{"show_line", settings::Type::Flag, &v->showLine, 0, 1, 0, "1 shows the line, 0 hides it."},
{"size", settings::Type::Number, &v->size, 0.012f, 0.06f, 0, "Height of the letters, 0.012 to 0.06. ..."},
```

From that table, `settings::write` makes a fresh file with every explanation, and `settings::read` takes a file apart into the variables. The types are `Flag` (1 or 0, also yes, no, on, off), `Number` (kept between the range), `Text`, `Colour` (RRGGBBAA, as in chapter 3), `Key` and `Pad` (names from `keys.h`).

### Reading it again while the game runs

Once a second, 07-settings calls its `look`:

```cpp
// A part: look() in examples/07-settings/settingsdemo.cpp.
Values fresh;                       // a fresh set, with the normal values in it
settings::Item items[kItems];
describe(&fresh, items);            // the table, pointing at the fresh set
if (!settings::look(g_file, items, kItems)) return;   // nothing changed since the last look
g_now = fresh;                      // only now the mod uses the new values
```

`settings::look` (in `settings_file.h`) asks Windows when the file was last saved. Only when that changed does it read the file and fill in every line it can use. Only then the fresh set replaces the one the mod uses, so a half-read file never shows. When there is no file, it writes a fresh one with the normal values.

Once a second is often enough for a player, and asking Windows for a date costs almost nothing. Do not read the whole file in every tick.

### Lines that cannot be used

A player will write `size = big`, misspell a name, or delete a line. None of that may stop the mod:

- A line that cannot be used keeps its setting's normal value.
- A number outside the range is moved to the nearest end.
- The mod says so **once**, on the screen, naming the line and what it does instead: `SettingsDemo.ini, line 17 (size = big): cannot be used, size stays 0.022`. Its own log lists the first 10 such lines.
- The menu stays reachable: when both the menu key and the menu buttons are `none`, 09-template uses Home anyway.

### Writing it

`files::writeAll` writes the file beside its place first (`SettingsDemo.ini.new`) and then puts it in place in one step. A crash of the game never leaves half a file behind. Dragon Mode does the same in its `src/settings.cpp`.

### A file the mod writes itself

Settings are written by the player. Some mods also need to remember things themselves: places, a best time, a list of cars. `examples/10-places` keeps its places in `mods\Places\places.txt`, one line each:

```text
Place 1 = 120.50, -340.25, 21.00, 1.5708
```

It uses the same tools: `ini.h` takes the lines apart, `files::writeAll` writes the whole file safely, and `files::savedAt` tells when to read it again, so the player can rename or delete a place in Notepad while the game runs. The text part is in `places.h`, without any Windows code, and `examples/tests` tests it. Write such a file only when something changed, not in every tick.

When the menu changes a setting, 09-template writes the whole file again from its table, so the change is kept for the next start. That keeps every explanation, but loses notes a player wrote into the file. Dragon Mode instead changes only the lines whose values changed and leaves everything else as the player wrote it; read its `settings::save()` if you want that.

## A log of your own

`ViceHook.log` is shared by every mod. One line when your mod starts, with its version, and one when it stays off, belong there (`logLine`). Everything else belongs in a log of your own, in your own folder:

```cpp
// A part: files.h, set up in DllMain, used from the script.
files::setUp(module, L"SettingsDemo");               // in DllMain: the folder mods\SettingsDemo
files::log("read SettingsDemo.ini: %d lines could not be used", bad);   // a line with the time
```

`files::log` starts the file anew when the game starts. After Insert the new copy of the plugin goes on in the same file, with a line `---- loaded again (Insert) ----`, so what happened before the reload is still there. It stops at 1 MB and lets Notepad open it while the game runs. Call `files::shutDown()` when the plugin is unloaded, so that the next copy can open the file. Write what helps you with a bug report: versions, what the mod decided and why, numbers you measured. Never write the player's Windows user name or folders into it: people post their logs in public.

## Living with other mods

Players run several mods at once. Your mod is a guest in their game.

- **Your own folder, your own file names.** Everything in `mods\YourMod\`. Never write into ViceHook's files or another mod's folder.
- **Your own keys, changeable.** Choose keys that other mods rarely use, and let players change them. Since ViceHook 0.20.0, `inputClaim` says that your mod uses a key, and ViceHook's own menu shows all claims on its "Keys in use" page. It takes the key from nobody.
- **An owner for your menu.** `menu.h` does that when ViceHook has `inputOwnerPush`, so that two open menus do not fight over the arrow keys.
- **Put back what you change, also on a reload.** If two mods both set the weather, the last one wins. A mod that sets it once and lets go when it is done does less harm than one that sets it in every frame.
- **Say what you need, and stay off without it.** Chapter 10 shows how.
- **More:** [Living beside other mods](beside-other-mods.md) has the faults that real mods had there, and how they were cured.

## Try this

1. In `06-menu`, add a row `Midnight` of kind `Action` that calls `CLOCK::SET_CLOCK_TIME(0, 0, 0, FALSE)`. You need a name in the `enum` before `kRowCount`, a line in `g_rows` at the same place, and a `case` in `act`.
2. Change `openKey` in 06-menu to `keys::kEnd`. Build, press Insert, open the menu with End.
3. In `07-settings`, change the colour in the file to `FF000080`: half see-through red. Then write `colour = red` and save. What does the screen say?
4. Open `SettingsDemo.log` while the game runs, change the file twice, and look at the new lines.
5. Run the tests in `examples/tests` (its README says how). Change the repeat time in `menu_model.h` from 0.4 to 0.3 and run them again: one test fails, and says which.

## When it does not work

- **The menu does not open.** Another mod may take the key: try another one. With a controller, check `ViceHook.log` for `no getPadState`: then your ViceHook is older than 0.6.0, and only the keyboard works. Otherwise hold LB first, then press D-pad up, with the game window in front.
- **The menu opens, but the arrow keys also move something in the game.** Something reads the keys past ViceHook. A mod that asks Windows directly still gets them, and so does a program outside the game. Close the other mods one by one to find it. If nothing changes, write down your PC build and ViceHook version and report it.
- **Two menus react to the same key.** One of them does not use an input owner, or your ViceHook is older than 0.21.0 and has no `inputOwnerPush`.
- **My key does nothing while another mod's menu is open.** That mod is the owner of the input. Close its menu.
- **Changes in the settings file do nothing.** Is it the file in `mods\YourMod\`? Did you save it? Notepad's "Save as" may add `.txt`: check the file name with "File name extensions" on in Explorer. The mod reads it about once a second.
- **The screen says a line cannot be used, and I do not see why.** Look at the mod's log: it names the line and the reason. A key name must be one of those in `keys.h`; a colour must have exactly 8 hexadecimal digits.
- **The settings file is empty or gone.** Delete it: the mod writes a fresh one with the normal values.
- **Nothing at all happens.** [When nothing happens](nothing-happens.md) goes through every check in order.
