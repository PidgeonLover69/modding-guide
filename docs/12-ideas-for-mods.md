# 12. Ideas for mods, from easy to hard

You know how the parts fit now. This chapter is a list of ideas to start from, sorted from a few lines to a big project. Each one says which chapters it needs and gives you the first step to take. Start with an easy one even if you want to make a dragon: every hard mod is many easy parts.

Natives named here are in ViceHook's list. Those that are not yet in `examples/common/natives.h` are marked; add them as chapter 3 shows ("Finding another native"), and try them in ViceHook's console first.

For any idea, a good start is a copy of `examples/09-template`: it already has a menu, a settings file, a log and the checks.

## Easy: an evening

**A speedometer.** The speed of the car you drive, in km/h, at the bottom right.
Chapters 3, 4.
First step: add `ENTITY::GET_ENTITY_SPEED` (not yet in `natives.h`, `corroborated`, it answers metres per second) and draw `speed * 3.6` in the box of `01-hello`, for the vehicle from `PED::GET_VEHICLE_PED_IS_USING`.

**A compass and the time.** The direction you face (N, NE, E, ...) and the game's clock at the top of the screen.
Chapters 3, 4.
First step: start from `04-weather`'s line, and turn `ENTITY::GET_ENTITY_HEADING` (radians, 0 is north, growing to the left) into one of eight names.

**Slow motion on a key.** Everything at half speed while a key is held.
Chapters 3, 4.
First step: add `MISC::SET_TIME_SCALE` (not yet in `natives.h`, `corroborated`; ViceHook's cookbook passes 1.0 for normal speed). Set 0.5 while the key is held, 1.0 when it is let go, and 1.0 in the unload handler.

**Saved places.** Places you can save and go back to, kept in a file between game sessions.
Chapters 4, 5.
First step: `examples/10-places` does it already. Give it a menu from `09-template` that lists the places by name.

**Quick buttons.** The things you set often, one press each: full health, noon, clear weather.
Chapters 3, 5.
First step: add rows to `06-menu`; every row is one `case` in `act`.

## Medium: a weekend

**A garage.** Remember the cars you like, by their model key, and make any of them from a menu.
Chapters 4, 5.
First step: join `03-spawn` and `07-settings`: when 03-spawn remembers a model, write its key into the settings file as text; at the start, read the list back into a `Choice` row of a menu.

**Your own seasons.** The weather changes by itself on a plan you write in a file: fog in the morning, sun at noon.
Chapters 4, 5, 9.
First step: in `04-weather`, read `CLOCK::GET_CLOCK_HOURS` once a second and set the weather when the hour changes. Remember to give the game its weather back.

**A pet or an escort.** Something you made that follows you around: a car, later a person.
Chapters 4, 6.
First step: `examples/11-follow` makes a copy of your car that follows you. Change how close it comes in `steer.h`, or make two that drive side by side.

**A drone camera.** Leave the player standing and fly a camera freely around them.
Chapters 4, 5, 6.
First step: drive `05-camera`'s camera with `08-fly`'s flight model: use the model's position and heading for `SET_CAM_COORD` and `SET_CAM_ROT`, and never move the player.

**Super jump and glide.** Jump much higher, and sink slowly back like a glider.
Chapters 4, 6.
First step: add `PED::IS_PED_JUMPING` (not yet in `natives.h`, `corroborated`). When it turns TRUE, give the player an upward speed with `ENTITY::SET_ENTITY_VELOCITY`. Then try `fly::step` with `hover = false` for the glide.

**A race against the clock.** Save a start and a finish, then race from one to the other with a timer on the screen and your best time in a file.
Chapters 3, 4, 5.
First step: take the places file of `examples/10-places` for the start and the finish, draw a timer with `GetTickCount64`, and check each tick how far the player is from the finish.

**A crowd director.** People around you run, or stand still, or follow you, on a key.
Chapters 4, 5.
First step: recipe 4 of chapter 4. Look in ViceHook's list under `TASK` for other jobs to give people, and test each in the console.

## Hard: weeks

**A flying car.** The car you drive takes off and flies like the player in `08-fly`.
Chapters 4, 6, 10.
First step: in `08-fly`, move the vehicle from `PED::GET_VEHICLE_PED_IS_USING` instead of the player. Then find out what the car's own physics do against your model, and which settings of the car you must hold and give back.

**A full mod menu** with pages, profiles and a key for every row.
Chapters 5, 10.
First step: give `menu::Row` a page number and let an `Action` row open another page. Then read how ViceHook's own menu lets mods add pages (`menuPageAdd` in its documentation) before you build a second menu that players have to learn.

**Become something that uses the game's own objects.** A statue that walks, a moving lamp post: one of the game's objects moved with the player, no drawing of your own.
Chapters 4, 6, 10.
First step: make an object with ViceHook's `spawnObject` (chapter 4, "Making things"), move it to the player's place in every tick, and hide the player as Dragon Mode does with `ENTITY::SET_ENTITY_VISIBLE` (not yet in `natives.h`, `corroborated`).

## Very hard: months, with Direct3D 12

**Your own creature**, like Dragon Mode's dragon: your own model, with bones, clips, shadows and the game's light on it.
Chapters 6, 7, 8, 10, 11.
First step: get Dragon Mode's `tests\run.bat` running on WARP, then read `src/render/` from `slots.h` to `host.cpp`. Make your model in Blender meanwhile (chapter 7).

**Weather of your own**: snow, sand storms, rain the game does not have.
Chapters 8, 9, 10.
First step: chapter 9, then find out which of the game's passes your weather belongs in. Expect most of the work to be finding that out.

**An effect over the whole picture**: an outline around people, a look of your own.
Chapters 8, 10.
First step: ViceHook's `timecycleSet` first (chapter 9): one of the game's own looks may already be close. Only when none is, start with chapter 8.

## Your own idea

For an idea that is not in the list, ask three questions:

1. **Can natives do it?** Search ViceHook's natives page for the words of your idea. If a few natives do it, it is an easy or medium mod.
2. **Does it need something the game does not have?** A model, a sound, a weather. A sound of your own is easy (recipe 7). A model or a weather is chapter 7 and 8.
3. **What must it give back?** Write that list first. It is the unload handler and the "handing back" of chapter 6.

Then make the smallest version that does one thing, and grow it.

## Try this

1. Pick one easy idea and build it today.
2. Pick one medium idea, and write down its first three steps and which examples you would join.
3. For an idea of your own, answer the three questions above in writing.

## When it does not work

- **I do not know where to start.** Copy `09-template`, make it show one line of text that has to do with your idea, and go on from there. [From an idea to a finished mod](idea-to-mod.md) has every step.
- **A native from this list does nothing.** It is `corroborated`: its name may not fit what it does in this game. Try it in ViceHook's console with different values, and look for others with similar names.
- **My idea is too big.** Cut it until the first version can be done in an evening. A dragon started as a player that moves through the air.
- **Someone already made it.** Then make it differently, or help them: the CONTRIBUTING file of their repository says how.
