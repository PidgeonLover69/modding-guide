# From an idea to a finished mod

All the steps on one page, each with where to read more. Do them in this order. Each step ends with something you can try in the game.

1. **Write the idea in two sentences.** What the player does, and what they see. Then write the list of what your mod changes in the game: that list is your clean-up later ([chapter 12](12-ideas-for-mods.md), "Your own idea").
2. **Check that natives can do it.** Search ViceHook's natives page for the words of your idea, and try the natives in ViceHook's console. If it needs a model or a weather the game does not have, it is a project of months ([chapters 7 to 9](07-your-own-creature.md)). Cut the idea down until natives can do a first version.
3. **Copy the template.** Copy `examples/09-template` to a folder of your own, rename it, and build it once unchanged ([its README](../examples/09-template/README.md)). Load it: the clock shows, the menu opens.
4. **Do one thing on one key.** Put the smallest part of your idea into the template's tick, on a key. Look for a recipe that is close ([Recipes at a glance](recipes.md)). Add the natives you need to `natives.h` and to `kNatives` ([chapter 3](03-first-mod.md), "Finding another native").
5. **Put it back.** Everything your step changed in the game goes back in the unload handler, and into a note for an older ViceHook ([chapter 4](04-talking-to-the-game.md), "Cleaning up"). Press Insert while it is busy: nothing may stay behind.
6. **Hand back in every case.** Player dead, screen black, another character, a car, Insert: your mod lets go each time ([chapter 6](06-turning-the-player.md), "Giving back control").
7. **Grow it, one step at a time.** After each step, build, try it, press Insert. Move what is only arithmetic into a header without game functions, and test it in `examples/tests`.
8. **Let players choose.** Keys and numbers go into the settings file and the menu ([chapter 5](05-a-menu-and-settings.md)).
9. **Check before you act.** The natives you need, the ViceHook functions you look up, and the game version if you touch its memory ([chapter 10](10-not-breaking-other-peoples-games.md)).
10. **Test beside other mods.** Load it with Dragon Mode and a mod menu, and press Insert five times ([Living beside other mods](beside-other-mods.md)).
11. **Go through the test list** of [chapter 10](10-not-breaking-other-peoples-games.md#a-test-list-before-every-release) with the build you will publish.
12. **Publish.** Licence, credits, a zip made by a script, an install text, a version and a changelog ([chapter 11](11-publishing.md)).

When something does not work on the way: [When nothing happens](nothing-happens.md).
