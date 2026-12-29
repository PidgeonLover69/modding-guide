# 8. Drawing it yourself

A mod can put its own 3D model into the game's picture: behind walls, in the right light, with shadows. [Dragon Mode](https://github.com/PidgeonLover69/dragon-mode) does it. This chapter explains how it works, what goes wrong, and which files to start from.

## How hard is it, honestly?

This is the hardest chapter of the guide. The drawing part of Dragon Mode, `src/render`, is about 1,800 lines of C++ and 220 lines of shader code. A mistake here does not show an error message. It shows a black picture, or it stops the graphics card, and then the game ends.

Do these first, because they may be all you need:

- **Things the game already has.** Cars, people, objects and effects are drawn by the game when you create them with natives (chapter 4). You need none of this.
- **Flat pictures and text.** ViceHook draws them (chapter 5).

Go on if you want a shape that the game does not have, and if you know a little Direct3D 12 already, or want to learn it. Microsoft's "HelloTriangle" sample for Direct3D 12 is a good test: if you can change it and explain what each part does, you are ready.

You do not have to write everything. Dragon Mode is under the GPL 3.0: you may take its code, if your mod is then under the GPL 3.0 too, with its source open (chapter 11).

## The words

| Word | Meaning |
|---|---|
| Direct3D 12 | The part of Windows through which a program talks to the graphics card |
| Device | The object that stands for the graphics card. It makes all the others |
| Command list | A list of orders for the card: "use this", "draw that". It is written first and carried out later |
| Pipeline state | A finished drawing program for the card, with its settings |
| Root signature, descriptor heap | How a drawing program finds its data and its textures |
| Render target | A picture that is drawn into |
| Depth | A picture that holds, for each pixel, how far away it is. It decides what is in front |
| Shader | A small program that runs on the card, for each corner or each pixel |

## Step 1: Watch the calls

Your draw has to go into the game's own command lists, at the right place. So you need to see what is written into them.

Direct3D objects have a **function table**: a row of addresses, one for each function of the object. Swap one address for your own function, and you are called first. You note what you see, and call the function that stood there before. No code is changed. This is called a **hook**.

```cpp
// A part, not a whole file.
struct Table { void** at; void* before[160]; };   // a table and what stood in it
Table g_tables[8];
std::atomic<int> g_count{0};

const Table* known(void* object) {
    void** const table = *static_cast<void***>(object);      // the first thing in the object: where its table is
    for (int i = 0, n = g_count.load(); i < n; ++i) if (g_tables[i].at == table) return &g_tables[i];
    return nullptr;
}

// Puts `mine` into one entry, once for each table. Hold a lock around it: lists are made on several threads.
bool takeOnce(void* object, int slot, void* mine, int entries) {
    if (known(object)) return true;                          // never a second time, whoever stands there now
    const int n = g_count.load();
    if (n == 8 || entries > 160) return false;
    void** const table = *static_cast<void***>(object);
    DWORD old = 0;
    if (!VirtualProtect(table + slot, sizeof(void*), PAGE_READWRITE, &old)) return false;
    g_tables[n].at = table;
    memcpy(g_tables[n].before, table, entries * sizeof(void*));
    g_count.store(n + 1);                                    // first remember, then swap
    InterlockedExchangePointer(table + slot, mine);
    VirtualProtect(table + slot, sizeof(void*), old, &old);
    return true;
}
```

Your function then finds the old one with `known(list)->before[slot]`. Dragon Mode does the same in [`slots.h`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/render/slots.h) and [`slots.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/render/slots.cpp).

To meet the first object, the device, Dragon Mode swaps the address of `D3D12CreateDevice` in the program's import table (the place where a program keeps the addresses of functions from other DLLs). From the device it learns about each new command list and each new target.

Two surprises that took many tries to find:

- **With NVIDIA's driver, each open command list has a function table of its own.** Only closed lists share one. If you hook the shared one, you hear nothing while the game draws. Dragon Mode takes the table of each list when the list is started again (`Reset`), and only while a dragon is there. Windows' software renderer has only the shared table, so a test with it does not show this.
- **You can miss the call that makes the device.** Another mod that loads slowly is enough. But Windows gives the same device to everyone who asks for the same card in the same program. So ask again: `lookForDevice` in `host.cpp`.

## Step 2: Find the moment in the frame

A frame is not drawn in one go. In this game it goes roughly like this:

1. Shadow maps: the world as the sun or a lamp sees it, only depth.
2. Surfaces: what each pixel is made of. Colour, roughness, direction, no light yet.
3. Light, sky, glass, smoke.
4. Upscaling, sharpening, the menus and texts.

Your model belongs into step 2, and its shadow into step 1. Then the game itself lights it, puts fog over it and scales it up. If you draw later, at the end, you have to do all of that yourself.

How do you know which step it is? By the targets that are set on the list. Dragon Mode knows the surface step by six render targets and one depth picture, and checks their formats. A sun shadow map has no render target, and a depth picture four times as high as wide. A lamp's is square, 128 to 1024 pixels. If anything else is set, it draws nothing. The function is `keyOf` in [`host.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/render/host.cpp).

There are two sides to watch. The game writes lists of its own, and the PC build makes Direct3D 12 lists from them. Dragon Mode reads the game's side in [`gameside.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/render/gameside.cpp), because the camera is easy to find there. It draws on the Direct3D side in `host.cpp`. The two can run at different times. So the first leaves a **marker** in the list: a call that sets the blend factor to agreed values, and right after it one that sets the old values again. The second meets the marker at exactly the right place, and draws there.

## Step 3: The camera

To draw at the right place you need the camera of this very draw: where it is, how it looks, and the same for the last frame. The game keeps it in a block of memory that its own draws use. Read it from there. Do not build your own from the natives: the picture is shifted by a part of a pixel in every frame, and you would be off by that.

Three lessons, each from a real fault:

- **Search only in the right table, and never past its end.** A draw points to a table of blocks. The camera is the first block of its size in one certain table. Version 1.0.0 looked in another table first, and also behind the end. There lie leftovers of earlier frames and of other cameras, and they look just as good. The result was a second dragon at a wrong place, several times a second in flight, and flickering light by day.
- **The counter in the camera block is not a frame number.** It counts the small shifts of the picture, and starts over. At first Dragon Mode took it for a frame number, and left the dragon out of about 4 of 100 pictures. Now it compares the whole block.
- **One order for each frame.** Several lists can ask for the same camera. Pose your model once for it, or the parts will not fit together.
- **A slow frame is still one frame.** We once told frames apart by time: a gap of a few milliseconds meant a new one. When the game needed longer for one frame while the camera moved, it was counted as two. Then our drawing was laid twice, or counted as missing. Compare the camera itself, and use time only as a last help.

Any of this memory can vanish while you read it. Read it guarded, as in [`guarded.h`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/guarded.h) (chapter 10).

## Step 4: Fill all targets

In the surface step your shader must write everything the game's surfaces write. In [`dragon.hlsl`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/render/dragon.hlsl), `surface_pixel` fills these:

- **Colour, direction (normal), reflection, roughness**, packed the way the game packs them. One wrong number here gives black, glowing or mirror-like skin.
- **Depth.** Near is 1 and far is 0, so the test is "greater or equal", not "less". In the shadow maps it is the other way round.
- **Motion vectors**: for each pixel, where this point was in the last frame: old place minus new place, in pixels. Upscalers and frame generation need them. Without them your model leaves trails. You need the pose and the camera of the last frame for it, so keep both. When the model jumps to a new place, use the new pose for both.
- **Glow.** Light that a surface gives off by itself goes into a target of its own, and a mark in the colour target says that it is there. The game then makes the shine around it. It does not light the street: for that, Dragon Mode calls the native `DRAW_LIGHT_WITH_RANGE`.

## Step 5: Shadows

A shadow is the same model drawn again, from where the light is, with depth only.

- **Sun:** a pipeline state without a pixel shader. A small push away from the light (depth bias, here 24, and 2 for the slope) keeps the model from throwing shadow stripes on itself.
- **Lamps:** the depth in these maps is the distance to the lamp, so a small pixel shader writes it.
- Use a coarser model for shadows. Nobody sees the difference, and there are several maps in each frame.

Ray traced shadows are another thing. They do not know the dragon, and this guide has no way to add it.

## Step 6: Put everything back

The game's next draw expects the list as the game left it. Whatever you set, set it back: descriptor heaps, root signature with all its arguments, pipeline state, the kind of triangles, the index buffer, the stencil number. If you change the heaps, set the arguments for compute work again too. `paint` and `setBack` in `host.cpp` show the order.

You can only put back what you know. So follow the list from its start and note each setting. If you did not see the start, or something happens that you cannot follow, do not draw into that list.

Two rules about descriptor heaps, from a fault that could crash the graphics driver (cured in Dragon Mode 1.0.5):

- **A table belongs to its heap.** When the game changes the heap, forget every table you noted before. Never put back a table of another heap: the card would read from a wrong place.
- **A list you did not hear from its beginning is not yours.** If your mod was switched off while the list was open, leave that list alone until it begins anew.

Make the slow things ahead of time, on a thread of your own: loading the model, and above all the pipeline states. The driver can take ten seconds or more for them while the game runs.

## Drawing over the finished picture

Some things do not belong into the surfaces: rain near the camera, mist, a glow. You draw them late, over the picture. Three things we learned there:

- **Plain grey does not stay grey.** The game tints its picture, and your layer does not get the same tint as the world. Our plain grey came out blue-green. Take your colour from the picture around it, for example from the sky just above, and make it lighter or darker.
- **Ask for sky, not for distance.** Far buildings and the sky are both "far". Read the depth and paint only where nothing stands, if it belongs behind the town.
- **Build your test scenes with the game's own measures.** Ours had clouds almost three times as high as they hang in the game. Everything looked right in the test and was hardly to be seen in the game. Read the real numbers once in the game and put them into the test.

- **Do not draw before the game has put its light in.** The same picture passes by several times in one frame, and the early ones are nearly black. If you draw into such a one, your thing is black too. Worse: later your own check says "already there", and it stays black. So look at the brightness of the picture first, and check afterwards that your thing is not only there, but lit.
- **Do not count on a sky.** With the camera under water the game draws none. A check that waits for the sky then waits for good, and light that you take from the sky is gone. Have a second source, for example the average of the whole picture.
- **The depth picture has two halves**, depth and stencil, and the game can switch them separately. Note the state of each half by itself. We got it wrong twice: once we took the state from the wrong place, Direct3D refused the whole list and the game ended; once we mixed up the halves, and our drawing stayed away for 2,590 frames.
- **The game can make a second picture that nobody sees.** It comes just before the real one and looks the same to a hook. We drew into it as well, our light was measured from it, came out hundreds of times too bright, and everything was plain white for eight seconds. Find out which picture ends up on the screen, and leave the other one alone. And never keep a measured value for good: one wrong reading must be able to heal by itself.
- **Do not cover up what you cannot tell apart.** We tried to paint over some old foam on the sand by taking the colour of the spot beside it. On our empty test beach it was perfect. In the game it copied cars and towels across the sand. We took it out again. Put many small objects into your test scene.

## Never miss a frame

A thing that is missing in one single frame looks far worse than it sounds: the picture flashes, and whatever grows or moves seems to jump. We looked for that fault in the shapes, in the light and in the clock first. The real cause was simple: in every frame, one part of the mod said "nothing to draw" before another part said "draw this". So the drawing was switched off and on again all the time.

- **Say it once in each frame.** Gather everything first, then give the drawing one finished order. Never "empty" first and the real thing after it.
- **Do not switch off at once.** If something comes and goes, like a short light, let the drawing go on for a few seconds after it. Starting again costs you frames.
- **Count.** Let the drawing count the frames in which it should have drawn and did not, and how often it had to start again. Write both numbers into your log, also in the build you publish. Both should be 0. Leave out frames that cannot show your thing, for example when the camera looks at a wall, or the number says nothing.
- **Do not trust screenshots for this.** A screenshot hardly ever hits the one bad frame. Film at the full frame rate and compare each frame with the one before: a single odd frame differs from both its neighbours, while the neighbours are alike.
- **A check only finds what you taught it.** Ours counted missing frames and said "all good" while the thing was there, but black. Count that too, let a small script look for black stretches in the film, and look at the film yourself.
- **After a camera cut, ask every place again at once.** The place in the frame that worked for the last view may not exist in the new one. Waiting a dozen frames until you notice is a dozen frames without your thing. In the same way, "it was there one frame ago" is no proof that it is there now: look at this frame's own depth.
- **Try the view straight down from high up.** Without sky in the picture our code learned nothing from its own search and began again in every frame. The picture was right, but it cost three times as much.
- **Your recorder may not see everything.** When several programs hook the way to the screen, the one that hooked last comes first. Our own recorder took its picture before our rain was drawn, and the films showed no rain. Compare a film with a screenshot once.

## Test without the graphics card first

**WARP** is Windows' own renderer in software. It is slow, but it cannot hang your card. The **debug layer** is a part of Direct3D that checks every call and says in words what is wrong. You get it with the Windows feature "Graphics Tools". Use both together. `must` is a small function of your own that prints the text and stops when a call failed:

```cpp
// A part, not a whole file: the first and the last lines of a test program.
ComPtr<ID3D12Debug1> debug;                       // the debug layer: before the device
must(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)), "debug layer (install Graphics Tools)");
debug->EnableDebugLayer();
debug->SetEnableGPUBasedValidation(TRUE);         // also checks what the shaders do

ComPtr<IDXGIFactory4> factory;
ComPtr<IDXGIAdapter> warp;
ComPtr<ID3D12Device> device;
must(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)), "factory");
must(factory->EnumWarpAdapter(IID_PPV_ARGS(&warp)), "WARP");
must(D3D12CreateDevice(warp.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device)), "device");

// ... make a list, set what the game would set, draw your model, draw again as the game would, run it ...

ComPtr<ID3D12InfoQueue> said;
must(device.As(&said), "messages");
int bad = 0;
for (UINT64 i = 0; i < said->GetNumStoredMessages(); ++i) {
    SIZE_T size = 0;
    said->GetMessage(i, nullptr, &size);
    std::vector<char> room(size);
    D3D12_MESSAGE* const m = reinterpret_cast<D3D12_MESSAGE*>(room.data());
    if (SUCCEEDED(said->GetMessage(i, m, &size)) && m->Severity <= D3D12_MESSAGE_SEVERITY_WARNING) printf("%s\n", m->pDescription), ++bad;
}
printf("%d messages\n", bad);
```

The goal is 0 messages. Dragon Mode's test, [`tests/list_test.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/tests/list_test.cpp), builds a small imitation of the game. It also compares the pixels that "the game" draws after the dragon with a run without it: not one may differ. Run such a test after every change, and start the game only when it is clean.

What WARP cannot show: the tables of a real driver, other mods, and speed.

Test each thing you draw **alone** as well. Our tests always had two things in the picture at once. When one stood there by itself in the game, a size was left at zero, and all light and every check came from the single pixel in the top left corner. Depending on what was in that corner, it looked right, turned black or was drawn four times over. It took us hours to find, and the test for it is a few lines.

And go **close**. From the usual distance our surface looked right in every test. With the camera three metres away it looked like folded plastic: too few triangles, no fine structure, one round blob of sunlight. No automatic check complained. Look at everything you draw from three metres, from thirty and from three hundred.

## Two mods that draw

People will use your mod next to others. If two mods hook the same table, this can happen: mod A puts itself into the table. B comes and notes A as "what was there before". Then A sees that its function is gone, puts itself in again, and notes B. Now A calls B, and B calls A, in a circle, until the program ends. We have seen that crash.

The rule: **take each table once. Never take it again while another mod's function stands there.** That is the first line of `takeOnce`. It is fine that the other mod now stands in front: it still calls you. Only when the driver has filled a table anew, so that the driver's own function stands there again, may you take it again.

A circle can also do harm more quietly. A mod that meets its own calls again takes its own settings for the game's, and puts back the wrong ones. Dragon Mode up to version 1.0.3 and Snowfall up to 1.0.1 did not follow the rule everywhere, and the two could lead each other in a circle. Dragon Mode 1.0.4 and Snowfall 1.0.2 changed how they put themselves between the game and the driver: now each leaves the other in its place. If you read an older copy of their source, do not copy that part. [Living beside other mods](beside-other-mods.md) has more such faults and their cures.

## Where to start in Dragon Mode

| File | What it does | Take it? |
|---|---|---|
| `src/render/slots.h`, `slots.cpp` | Swaps entries of function tables | Yes, first |
| `src/render/host.h`, `host.cpp` | The Direct3D side: follows lists, draws, puts back | Yes, the heart of it. 860 lines |
| `src/render/gameside.h`, `gameside.cpp` | The game's side: finds the camera, leaves the marker | Yes, but it fits one version of the game only |
| `src/render/dragon.hlsl` | The shaders | Yes. Change the look, keep the packing |
| `src/render/model.h`, `model.cpp` | Reads the model file ([chapter 7](07-your-own-creature.md)) | If you use the same file format |
| `src/render/pose.h`, `pose.cpp` | Places the bones | Only for things that move |
| `src/drawing.cpp` | Starts it all, and says in one sentence why it stays off | Yes, as a pattern |
| `tests/list_test.cpp` | The test with WARP | Yes, and early |

A good order: build Dragon Mode unchanged and run its test. Then put your own model in place of the dragon, still in the test. Then the game. Only then change how it draws.

## Try this

1. Install "Graphics Tools" in Windows (Settings, optional features) and run Microsoft's triangle sample with the debug layer on. Forget one resource barrier on purpose, and read what it says.
2. Put the hook from step 1 into that sample and start it with `-warp`. `DrawInstanced` is entry 12 of a command list's table. Count its calls in each frame.
3. Build Dragon Mode with `build.bat`, then run `tests\run.bat`. The test wants the model file as `assets\dragon.drg`. It is not in the repository: take it from the release zip.

## When it does not work

- **Your function is never called.** You hooked the shared table, and the driver uses one for each list. Or the device was made before your mod was loaded.
- **The model is there, but in the wrong place, or it jumps.** You use the wrong camera block, or one of an old frame.
- **It leaves trails or gets blurry when it moves.** The motion vectors are wrong or empty.
- **It flashes, or it grows in jumps.** It is missing in single frames. Read "Never miss a frame".
- **It is there in the test and hardly to be seen in the game.** Your test scene has other sizes, heights or brightness than the game.
- **It is black, or shines like metal.** The packing of a target is wrong. Write one fixed value into one target at a time.
- **Other things in the game flicker or vanish.** You did not put everything back. The test above finds this.
- **The picture stands still, then the game ends.** The card got an order it could not finish. Go back to WARP and the debug layer. Do not try again and again on the card.
- **It works, but not beside another mod.** Read "Two mods that draw". Test with each mod loaded first.
