# Words

Every word the guide uses that you may not know, in one line each. The chapter where it first comes up explains it more.

## Mods and the game

| Word | Meaning |
|---|---|
| PC build | The program that runs the game on Windows. You start the game with it |
| ViceHook, the loader | The mod loader, `ViceHook.dll`. It loads the plugins and gives them what they need |
| Mods folder | The folder that holds `ViceHook.dll`. ViceHook loads every `.asi` file in it, not in folders inside it |
| Plugin, `.asi` | A mod in C++: a Windows DLL with the ending `.asi` |
| DLL | A library of program code that another program loads |
| Script | The function of a plugin that runs beside the game's scripts, once per frame |
| Tick | One pass of the script's loop, usually once per frame |
| Frame | One picture of the game. At 60 frames a second, one frame is 16.7 milliseconds |
| `scriptWait` | Gives the frame back to the game. Every pass of the loop must call it |
| Native | A function of the game, called by its 64-bit id |
| Id | The number the game knows a native by |
| Handle | A value that stands for one person, car or object in the world. You keep it and give it back to natives |
| Entity | Anything in the world with a place: a ped, a vehicle or an object |
| Ped | A person in the game, the player too |
| Model key | The 64-bit number that names a kind of car, person or object |
| Hash, `joaat` | A 32-bit number made from a name, like the name of a weather |
| Radians | How the game measures angles: a full turn is 6.283 (2 times pi), not 360 |
| Heading | The way something faces, in radians. 0 is north, and it grows to the left |
| Keyboard handler | Your function that ViceHook calls when a key goes down or up. Only take note there; act in your script |
| Virtual-key code | Windows' number for a key, like `VK_F9`. For letters and digits it is the character, like `'K'` |
| Unload handler | Your function that ViceHook calls just before Insert unloads the plugin. Put back what you changed there |
| Insert, reload | Insert unloads every plugin and loads them again while the game runs |
| Note | A named text in the game's environment that outlives a plugin (`note.h`). The next copy reads it after Insert |
| Input owner | A menu that holds the keys while it is open, so another menu does not react to them |
| Build stamp | A number that tells which version of the game's program runs (`getGameVersion`) |
| Hook | Your function put in front of another one, so that you are called first |
| `ViceHook.log` | ViceHook's log in the mods folder, new at every start. The first file to read when something is wrong |

## Building

| Word | Meaning |
|---|---|
| Compiler | Turns your C++ text into machine code. Microsoft's is `cl` |
| Linker | Puts the pieces together into one file, the `.asi` |
| Build | Compiling and linking together. `build.bat` does it |
| Build tools | Microsoft's free compiler and linker, "Build Tools for Visual Studio" |
| Import library, `.lib` | A list the linker needs to connect your plugin to `ViceHook.dll`. `build.bat` makes it from `loader.def` |
| Header, `.h` | A file of C++ that other files include with `#include` |
| Compile error | The compiler did not understand a line. The first error in the list is the one to fix |
| Warning | The compiler understood it, but it looks like a mistake. The examples build without any |
| Command window | The black window where you type commands. `cmd` in the Start menu |

## C++ in the examples

| Word | Meaning |
|---|---|
| Variable | A named place that holds a value, like `int health = 100;` |
| `int`, `float`, `bool` | A whole number, a number with a point, true or false |
| `uint32_t`, `uint64_t` | Whole numbers that are never below zero, 32 or 64 bits wide |
| `const` | This value does not change after it is set |
| Function | A named piece of code that you call, like `fillHealth()` |
| `struct` | Several values kept together under one name, like `Vector3` with `x`, `y` and `z` |
| `namespace` | A family name for functions, like `ENTITY::` in `ENTITY::GET_ENTITY_HEALTH` |
| `enum` | A list of names for numbers, like the rows of a menu |
| Array | Several values of one kind in a row: `Vehicle g_cars[10];` |
| Pointer, `*`, `&` | The address of a value. `&x` is the address of `x`; a function that gets it can change `x` |
| `nullptr` | A pointer to nothing |
| `if`, `for`, `switch` | Do something only when; do something again and again; pick one of several cases |
| `snprintf`, `%d`, `%.1f` | Writes numbers into text: `%d` a whole number, `%.1f` a number with one digit after the point |
| Hexadecimal, `0x` | Numbers written with sixteen digits, 0 to 9 and A to F. `0xFF` is 255 |
| `DllMain` | The function Windows calls when it loads or unloads a DLL |
| Comment, `//` | Text for people. The compiler skips it |
