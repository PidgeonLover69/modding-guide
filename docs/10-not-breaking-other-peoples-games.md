# 10. Not breaking other people's games

Your mod will run on PCs you have never seen: other versions of the game, other PC builds, other graphics cards, other mods beside it. This chapter is about the habits that keep it from breaking those games: check before you act, stay off when something does not match, share hooks politely, survive a reload, stay fast. It ends with a test list to go through before every release.

`examples/09-template` has the checks of this chapter built in.

## Version checks

There are three things whose version matters, and each has its own check.

**ViceHook.** `getHookVersion()` gives its version as `0xMMmmpp` (chapter 3). If you check it at all, use it only as a low floor, never to refuse newer ones:

```cpp
// A part: from examples/09-template/mymod.cpp.
const uint32_t kOldestHook = 0x000200;  // 0.2.0, kept low on purpose
if (getHookVersion() < kOldestHook) g_off = "this ViceHook is too old";
```

For a single function, do not guess from the version: a version number does not tell you which functions a ViceHook has. Look the function up by name at run time (`newer.h`), use it only when it is there, and say so when it is missing. ViceHook may also answer `getHookFeature("name")` (older versions may not have it): 1 when the function works in this game, 0 when this ViceHook has it but it cannot work here, -1 when it does not have it.

**The game's functions.** `nativeExists(id)` is TRUE when this version of the game has that native. Check every native your mod needs once, from your script, when it starts. 09-template keeps the ids in a list, `kNatives`, and stays off when one is missing.

**The game's own code and memory.** A mod that only calls natives and ViceHook's functions needs no more: natives are found by their id on every version. A mod that reads or writes the game's memory, or calls into its code, needs much more, because every version moves everything:

1. **The build stamp** (`getGameVersion()`) must be one you know. 09-template has a list for that, `kBuilds`, empty by default.
2. **The bytes at every place you use** must be the ones you expect. A store version, a hotfix or a launcher can change code and keep the stamp. Dragon Mode's review found a place where Dragon Mode trusted the stamp alone; it now checks the code too.
3. **Keep checksums, not bytes.** Your source is public, and the game's code must not be in it (chapter 11). Keep a checksum of the first bytes at each place instead, work out the same checksum in the running game, and compare the two numbers. Dragon Mode and Snowfall both use FNV-1a with 64 bits:

```cpp
// A part: is the code at `place` the code this mod was made for? `expected` is the checksum you
// worked out once from the version you know. memRead never crashes on a bad address.
bool sameCode(const uint8_t* place, size_t bytes, uint64_t expected) {
    typedef BOOL (*MemRead)(const void* address, void* out, size_t size);
    const MemRead read = newer::find<MemRead>("memRead");
    uint8_t copy[64];
    if (!read || bytes > sizeof copy || !read(place, copy, bytes)) return false;
    uint64_t sum = 0xCBF29CE484222325ull;  // FNV-1a, 64 bits
    for (size_t i = 0; i < bytes; ++i) sum = (sum ^ copy[i]) * 0x100000001B3ull;
    return sum == expected;
}
```

`getGameBase()` gives the address where the game's program starts in memory; places are counted from there. How to find places in the game's code is beyond this guide.

## Guarded reads

Memory you did not make can go away: an object the game freed, a pointer that pointed somewhere else in this version. Reading it crashes the game, not your mod.

- **Use ViceHook's `memRead`** (older versions may not have it: look it up at run time, as above). It copies the bytes and answers FALSE, with nothing read, when any of them is not readable. It never crashes. `memWrite` is its partner for writing; it writes only into memory that is writable as it is, never into code.
- **If you guard reads yourself**, ask Windows first with `VirtualQuery` whether the memory is there and readable, and leave alone any page marked as a guard page. If you also catch faults (`__try` and `__except` in MSVC), catch only access violations. A filter that catches everything also eats the guard-page signal of another thread's stack, and that thread dies later for no visible reason. Dragon Mode's review found exactly that; its `src/guarded.h` now does it right.
- **Check what you read.** A position should be a finite number of a sensible size; a count should be small. Dragon Mode's camera reader refuses a block with numbers that are not finite or are huge.

## Staying off when something does not match

When a check fails, your mod must do nothing at all, and say so once:

- **Check first, act later.** Do every check before your mod hooks, writes or changes anything. An earlier version of Dragon Mode and Snowfall hooked graphics calls first and checked the version afterwards, so they ran their hooks on versions they then called unknown. That was fixed: the check comes first.
- **Say it once, plainly.** One message on the screen, one line in `ViceHook.log`, the details in your own log: "MyMod stays off: this version of the game lacks a function the mod needs". Not a message in every frame.
- **Then stay off.** 09-template's script waits in a loop and calls nothing of the game any more:

```cpp
// A part: from examples/09-template/mymod.cpp.
scriptWait(3000);                // the answers of the checks are only right once the game runs
check();                         // sets g_off, says why once
while (g_off) scriptWait(1000);  // stays off: no more game calls
```

- **Off means off for hooks too.** A mod that stays off must not leave hooks or table entries behind that still run on every call.

## Threads

- **Natives only on the script thread.** Your script, a keyboard handler between ticks, an unload handler. Anywhere else ViceHook refuses the call, the answer is zero, and the log says so once.
- **Your own thread for slow work.** Loading a big file or making graphics programs can take seconds. Do that on a thread of your own (Dragon Mode loads its model on one), and let the script pick up the result. That thread may not call natives.
- **Stop your threads before the plugin is unloaded.** A thread that still runs when the DLL is gone crashes the game. Stop it in `DLL_PROCESS_DETACH`, or in an unload handler when your plugin may stay in memory (lesson 4 in chapter 8).
- **Hooks run on the game's threads, several at once.** Keep them short. Share data with atomics or short locks. Never wait in a hook.

## Two mods on one hook

Many players run several mods that hook the same things. Behave like a guest:

- **Keep what was there, and call it.** When you put your function in front of something, keep the function that stood there before, which may be another mod's, and call it. Never call "the real one" past it. Dragon Mode's review found both mods calling Windows' `d3d12.dll` directly instead of the function that held the place before, which cut out the other mod, or an overlay installed as `d3d12.dll`. Both were fixed.
- **Watch for circles.** Two mods that each kept the other's function call each other forever. A flag per thread ("I am already inside") breaks the circle (lesson 5 in chapter 8).
- **Use ViceHook's hooks where you can.** `hookInstall` (older versions may not have it) puts your function in front of a function of the game and gives you a way to call the function as it was. ViceHook takes it out for you before a reload, and refuses a second hook on the same function through `hookInstall`, so two plugins cannot end up in a circle there. Its `expected` bytes check would put the game's bytes into your source; check your checksum yourself first, as above, and pass none.
- **Read the controller only while the game is in front.** Dragon Mode's review found both mods opening their menus from a controller while another program was in front. `examples/common/input.h` checks that.

## Loading again with Insert

A reload (chapter 2) unloads every plugin and loads them again.

- **A simple plugin** only needs an unload handler that puts back what it changed (chapter 4). Every example from 03 on that changes the game has one. For a ViceHook without unload handlers they also leave a note for their next copy (`examples/common/note.h`, chapter 6).
- **A plugin with hooks of its own, or with entries in other objects' tables,** may stay in memory after a reload: the game can still be inside one of its functions, and recent ViceHook versions keep such a plugin's old copy. Then the new copy loads beside it, and two copies run. Dragon Mode pins itself in memory on purpose and lets the second copy run the first copy's script (chapter 8, lesson 4). Decide early which way your mod goes.
- **Test it.** Press Insert five times in a row, with your mod busy each time: one menu, one creature, one camera, no faults in the log.

## Performance

- **Measure** your tick and your hooks, as in chapter 4. ViceHook names a plugin that takes more than 5 ms of a frame.
- **With your mod off, cost nothing.** A hook that runs while the mod is off should do no more than one quick check and call on. Dragon Mode's review found its hooks, when off, doing one atomic load and a short search of at most 8 entries.
- **Limit every search.** A search that runs per draw must have an upper bound, and must not run again for what it already looked at. Dragon Mode limits its own to 24 tries per change of pictures; the review found Snowfall searching on every draw and asked for the same.
- **Spread work over frames,** and keep big lists from one frame to the next instead of asking the game again in every tick.

## A test list before every release

Go through this list with the build you will publish, not with the one before it. Write down what you saw.

**Building**

- [ ] It builds from a fresh copy of the source with the command in your README, with no warnings.
- [ ] Every test you have passes (like `examples/tests`).

**Loading**

- [ ] It loads with the oldest ViceHook you name and with the newest. `ViceHook.log` shows your start line and no fault.
- [ ] On a game version you do not support (or with a check made to fail on purpose), it says once that it stays off, and does nothing else.
- [ ] Without its own folder or settings file, it makes them with normal values.

**Using it**

- [ ] Every key and button does what the README says, and nothing in the game at the same time.
- [ ] Every menu row works, also at the ends of its range.
- [ ] A settings file with broken lines: the mod keeps the normal values and names the line once.
- [ ] The player dies, falls into water, gets into a car, the screen fades to black, a mission starts: the mod hands back cleanly each time.
- [ ] With another window in front, keys and the controller do nothing.

**Leaving**

- [ ] Insert five times while the mod is busy: everything comes back, one copy, no faults.
- [ ] The game closes normally with the mod busy.
- [ ] Nothing your mod made or changed is left after Insert: cars, player settings, camera, weather.
- [ ] No save was made while the mod had the player.

**Beside others**

- [ ] Together with Dragon Mode, a mod menu and any other mod you can get: no key clashes you did not expect, both menus work, Insert brings all back.
- [ ] If your mod draws: on WARP with the debug layer, zero messages; then on an NVIDIA and an AMD card if you can get them.

**Cost**

- [ ] Your tick takes far less than 1 ms. Your log says how much.

## Try this

1. In `examples/09-template`, add the made-up id `0x0000000000000001ull` to `kNatives`, build and load. Read the message and `MyMod.log`. Take it out again.
2. Set `kOldestHook` to `0x630000` (version 99.0.0). What happens? Set it back.
3. Load `09-template` and `06-menu` together, and open both menus. Which one gets the arrow keys? Close one and try again.
4. Go through the test list with `examples/08-fly`.

## When it does not work

- **My mod says it stays off, and I do not know why.** Its own log says which check failed. With 09-template: `MyMod.log`, the line after the start line.
- **It runs for me and crashes for others.** Ask for their `ViceHook.log`, their game version (`getGameVersion` in your log) and their other mods. A different build stamp, or a mod that hooks the same thing, are the usual causes.
- **The game hangs when two mods are loaded.** Two mods call each other in a circle, or one waits for a lock the other holds. Load them one at a time to find out.
- **The game crashes on Insert.** A thread of yours still runs, or the game still calls into your old copy. See "Loading again with Insert".
- **Frames drop with my mod.** Measure your tick and your hooks. A search without a limit, or a hook that works while the mod is off, are the usual causes.
