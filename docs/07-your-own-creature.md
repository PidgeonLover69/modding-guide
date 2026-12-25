# 7. Your own creature or object

In this chapter you get a 3D model ready for a mod: you find one that you may use, clean it, give it bones and movements, make coarser versions for the distance, and pack everything into one file. The numbers of the dragon in [Dragon Mode](https://github.com/PidgeonLover69/dragon-mode) show what a big, detailed creature needs.

Read this first: ViceHook cannot show a model of your own as a thing in the world. The packed file is only useful with drawing code, like that in [chapter 8](08-drawing-it-yourself.md). If a car, person or object of the game is enough for your idea, use that (chapter 4) and skip this chapter.

You need [Blender](https://www.blender.org), a free 3D program, and some practice in it. If you have never used it, do a beginner's course first. The script below was tested with Blender 4.5.

## A model that you may use

A model on the internet belongs to the person who made it. The **licence** says what you may do.

| Licence | May you use it in a public mod? |
|---|---|
| CC0 | Yes. Naming the author is still nice |
| CC BY | Yes, also changed. You must name the author, link the model and the licence, and say that you changed it |
| CC BY-NC | Only when nobody earns money with it. Donations are a grey area: better take another |
| CC BY-ND | No. "ND" means that you may not pass on a changed version, and you have to change it |
| "Personal use", or nothing said | No. Ask the author |

- Never use a model taken from another game or a film, whatever the page says. The uploader cannot give you that right.
- Save the page with the licence on the day you download it, and note the link.

The dragon began as ["fire dragon"](https://sketchfab.com/3d-models/fire-dragon-cf745691e2734c94b7f416232c3d6955) by chengzijieczj, under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Dragon Mode names it in the readme and in [`CREDITS.md`](https://github.com/PidgeonLover69/dragon-mode/blob/main/CREDITS.md), and says what was changed: the mesh, the bones, the movements, the textures. Do it the same way. Write the credit on the day you take the model, not on the day you publish.

## Cleaning

A **mesh** is the skin of a model, made of triangles. Downloaded ones are often made for a still picture. In Blender:

1. **Size and direction.** One Blender unit is one metre. The model stands on the ground, looks along +y, and its middle is at 0, 0, 0. The dragon is 11.6 metres long in its file; the mod makes it bigger or smaller while it runs.
2. **Apply the scale and rotation** (Ctrl+A, "All Transforms"), or it will be the wrong size later.
3. **Merge points that lie on each other** (edit mode, M, "By Distance"). Else the skin tears when it bends.
4. **Make all triangles look outward** (edit mode, select all, Shift+N).
5. **Delete what nobody sees**: inner walls, loose crumbs.
6. **Few materials.** Each one is a draw of its own. The dragon has four: body, wings, head with mouth, eyes.

## Bones and weights

Bones move the skin. Each corner of the mesh (a **vertex**) hangs on some bones, and a **weight** says how much on each. Keep to these limits, which the script below and Dragon Mode share:

- At most four bones for each vertex. The weights together are 1.
- At most 256 bones, so that a bone's number fits in one byte. The dragon has 77.

Fewer bones are easier. A bird needs about 20. Things that never bend, like a flying carpet or a machine, need one.

Put the joints into the middle of the limbs. Then bend every joint as far as it will go in the game, and look at the skin. This is the slow part of the work, and the one that people see.

## Clips

A **clip** is one movement: a walk, a wing beat. In Blender it is called an action. Make them at 30 frames per second.

- A clip that repeats must end as it began: the last frame is the same as the first.
- Leave the model in place while it walks. The mod moves it (chapter 6).
- Start with three: standing, moving, and one for the thing it can do.
- Press the shield button beside each action in Blender ("fake user"). Without it Blender forgets, on saving, every action that is not in use.

The dragon has 27 clips, about 80 seconds together. The mod mixes up to six at the same time, for example gliding and leaning. Some clips are only laid on top of others, like the open mouth of the fire. The head is turned by code, not by a clip, so that it can look where you aim. You find that in [`src/render/pose.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/render/pose.cpp).

## Coarser models for the distance

A dragon that is 300 metres away covers few pixels. Drawing 200,000 triangles there is wasted, and it flickers. So a model has **detail steps**, also called LODs. The dragon's:

| Step | Triangles | Used until, for a dragon of 15 metres |
|---|---|---|
| 0 | 224,733 | about 45 metres |
| 1 | 90,000 | about 120 metres |
| 2 | 29,999 | about 340 metres |
| 3 | 8,000 | any distance |

The mod compares the distance with the size: it changes at 6, 16 and 45 times the radius of a ball around the dragon. Shadows never use step 0.

These numbers are high, because there is only one dragon and the camera is always close to it. For something smaller, 20,000 triangles in step 0 are plenty.

To make a step in Blender: copy the mesh, add the modifier "Decimate", set its ratio, for example 0.4, and place it above the Armature modifier. Name the copies `lod0`, `lod1` and so on.

## Textures

A **texture** is a picture laid on the skin. The dragon uses up to four for each material: colour, normal (small bumps), one with shade, roughness and metal together, and glow. That makes 15 in all: eleven of 4096 by 4096 pixels, and four of 1024 for the eyes.

Graphics cards read packed textures directly. The two kinds the dragon uses take one byte for each pixel:

- **BC7** for colour, glow and the mixed one.
- **BC5** for the bumps. It keeps two numbers, and the shader works out the third.

One texture of 4096 with all its smaller versions (**mip levels**, for the distance) takes 21 MB that way. Not packed it would be 85 MB. One of 2048 takes a quarter of that, and is enough for most things. Nearly all of the dragon's file is textures: 240 of 256 MB.

Microsoft's free tool `texconv` makes them:

```bat
texconv -f BC7_UNORM_SRGB -y colour.png
texconv -f BC7_UNORM -y mixed.png
texconv -f BC5_UNORM -y normal.png
```

Only pictures that are colours for the eye get `_SRGB`. The result is a `.dds` file. The sides should be powers of two: 1024, 2048, 4096.

## Packing

You could load a common format like glTF in the mod. But then the mod has to understand all of it. It is easier to write exactly what your drawing code needs. This script is a whole file. It writes the detail steps, the bones and all clips:

```python
# pack.py: writes a model with bones and clips from Blender into one small file.
# blender -b my.blend --python pack.py -- my.pack
import bpy, struct, sys

rig = next(o for o in bpy.data.objects if o.type == "ARMATURE")
steps = sorted((o for o in bpy.data.objects if o.type == "MESH" and o.name.startswith("lod")), key=lambda o: o.name)
bones = [b.name for b in rig.data.bones]          # a parent always comes before its children
assert steps and len(bones) <= 256, "no mesh named lod0, or more than 256 bones"

rig.data.pose_position = "REST"                    # the shape as it was modelled
bpy.context.view_layer.update()
vertices, indices, draws = bytearray(), [], []
for o in steps:
    mesh = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    mesh.calc_loop_triangles()
    uv, known, first = mesh.uv_layers.active.data, {}, len(indices)
    base = len(vertices) // 40
    turn = o.matrix_world.to_3x3().inverted().transposed()
    for tri in mesh.loop_triangles:
        for loop in tri.loops:
            v = mesh.vertices[mesh.loops[loop].vertex_index]
            p, n = o.matrix_world @ v.co, (turn @ mesh.corner_normals[loop].vector).normalized()
            named = [(g.weight, bones.index(o.vertex_groups[g.group].name)) for g in v.groups if o.vertex_groups[g.group].name in bones]
            best = (sorted(named, reverse=True) + [(0.0, 0)] * 4)[:4]          # the four strongest bones
            total = sum(w for w, _ in best)
            assert total > 0, "a vertex without a bone in " + o.name
            w = [round(255 * x / total) for x, _ in best]
            w[0] += 255 - sum(w)                   # together exactly 255
            one = struct.pack("<8f8B", *p, *n, uv[loop].uv.x, 1 - uv[loop].uv.y, *(b for _, b in best), *w)
            if one not in known:
                known[one] = base + len(known)
                vertices += one
            indices.append(known[one])
    draws.append((first, len(indices) - first))

rig.data.pose_position = "POSE"
clips, poses, scene = [], bytearray(), bpy.context.scene
rig.animation_data_create()
for action in bpy.data.actions:
    rig.animation_data.action = action
    start, end = (int(x) for x in action.frame_range)
    clips.append((action.name.encode()[:31], end - start + 1))
    for frame in range(start, end + 1):
        scene.frame_set(frame)
        for name in bones:                         # from the modelled place to the place in this frame
            m = rig.matrix_world @ rig.pose.bones[name].matrix @ rig.data.bones[name].matrix_local.inverted() @ rig.matrix_world.inverted()
            poses += struct.pack("<12f", *m[0], *m[1], *m[2])

with open(sys.argv[sys.argv.index("--") + 1], "wb") as f:
    f.write(struct.pack("<4s6I", b"MOD1", len(bones), len(vertices) // 40, len(indices), len(draws), len(clips), len(poses) // 48))
    for d in draws: f.write(struct.pack("<2I", *d))
    for c in clips: f.write(struct.pack("<32sI", *c))
    f.write(vertices + struct.pack("<%dI" % len(indices), *indices) + poses)
print("packed:", len(bones), "bones,", [n // 3 for _, n in draws], "triangles,", [(c.decode(), n) for c, n in clips])
```

Save your Blender file, then run it from a command prompt:

```bat
"C:\Program Files\Blender Foundation\Blender 4.5\blender.exe" -b my.blend --python pack.py -- my.pack
```

The last lines name the bones, triangles and clips. What is in the file, in this order:

1. The letters `MOD1` and six numbers: bones, vertices, indices, detail steps, clips, poses.
2. For each detail step: the first index and how many.
3. For each clip: its name in 32 bytes, and its number of frames.
4. The vertices, 40 bytes each: place, normal, texture place, four bones, four weights.
5. The indices: three for each triangle.
6. The poses: for each frame of each clip, twelve numbers for each bone. They move a point from the modelled place to its place in that frame. So the shader only has to mix four of them by the weights.

The script does not pack the textures. Keep them beside it as `.dds` files. It also takes the whole mesh as one material.

Dragon Mode's file, `dragon.drg`, has everything in one: a list of parts at the start (bones, vertices, indices, draws, materials, textures, clips, poses), then the parts. Its vertices are 36 bytes, because the directions are packed. Its poses are stored relative to the parent bone, so that clips can be mixed well. The program that writes it is not in the repository, but [`src/render/model.cpp`](https://github.com/PidgeonLover69/dragon-mode/blob/main/src/render/model.cpp) reads it and shows each part.

### Check the file when you load it

A download can be cut off. If your mod trusts such a file, the game crashes, or the graphics card stops. So check every number before you use it, as `model.cpp` does:

- the letters at the start, and the size of the file,
- each index is smaller than the number of vertices,
- each bone number is smaller than the number of bones,
- each clip lies inside the poses.

If a check fails, stay off and say it in one sentence.

## Try this

1. Take the cube that Blender starts with. Name it `lod0`, add an armature with one bone, and give the cube to the bone (Ctrl+P, "With Automatic Weights"). Pack it. How big is the file?
2. Add an action that turns the bone, with the shield on. Pack again: the last line now names it.
3. Make a `lod1` with "Decimate" at 0.3, and compare the numbers of triangles.
4. Search for a model under CC BY, and write its credit in one sentence: name, author, link, licence, what you would change.

## When it does not work

- **`no mesh named lod0`.** The name in Blender's list at the top right counts, with small letters.
- **`a vertex without a bone`.** A part of the mesh hangs on no bone. In weight paint mode it is all blue. Use "Assign Automatic from Bones", or give it to the nearest bone.
- **A clip is missing.** Its shield was off when the file was saved.
- **The model lies on its side, or is tiny.** The scale and rotation were not applied, or it was changed after the bones were added.
- **Seams show, or light looks wrong on some triangles.** Triangles look inward, or points were not merged.
- **The wing or the elbow collapses when it bends.** The weights are wrong at the joint. Add a row of triangles there, and spread the weights over them.
- **The texture is upside down.** Blender counts from the bottom, Direct3D from the top. The script turns it; do not turn it again in the shader.
