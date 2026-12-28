# Project Liberty: how it works inside

This document explains the engine: how a frame is drawn, how the city is cut into chunks, where the data sits on the disc, how it is read, and what fills the memory. For what the project is and how to build it, see the [README](README.md).

**Where the numbers come from.** Sizes, disc positions and formats were measured on one build (r80, December 2026) and read from its source code. Your ISO may differ by a few sectors. Times were measured in PCSX2, which does not reproduce the timing of the VU1, the GS or a real disc drive, so they are a guide and not a promise for the console. Estimates are marked as such.

**Contents:** [The machine](#1-the-machine-and-the-budget) · [One frame](#2-one-frame) · [Video memory](#3-video-memory-4-mb) · [Geometry](#4-geometry-and-the-vu1) · [Light and effects](#5-light-and-effects) · [The city](#6-how-the-city-is-divided) · [The disc](#7-the-disc) · [Streaming](#8-streaming-from-disc-to-screen) · [Read errors](#9-when-the-disc-fails) · [Main memory](#10-main-memory-32-mb) · [Collision, sound, interiors](#11-collision-sound-and-interiors) · [Limits](#12-known-technical-limits)

## 1. The machine and the budget

| Part | What it has | What it does here |
|---|---|---|
| EE (main CPU, 294.9 MHz) | 32 MB RAM | Game logic, streaming, decompression, culling, command lists |
| VU1 (vector unit) | 16 KB data, 16 KB code | Transforms and lights every vertex |
| GS (graphics chip) | 4 MB video memory | Draws the triangles |
| IOP (I/O CPU) | 2 MB RAM | Disc, controllers, memory card, sound |
| DVD drive | about 1 MB/s assumed in our tests | Everything the city needs, plus the radio |

The converted city is about **4 GB when decompressed** (detailed, simplified and collision versions). The console can keep a few megabytes of it at a time. Almost every decision below comes from that.

The engine is C, compiled with the open-source PS2SDK, plus one VU1 microprogram in assembly. The executable is 3.2 MB on disc with its symbols.

## 2. One frame

```
game logic  →  streaming (what to read, what to drop)  →  build draw list  →  wait for vblank
                                                              │
                              VU1 and GS draw the PREVIOUS list at the same time
```

- There are two command lists of 256 KB each. The EE fills one while the graphics side draws the other.
- **In the city the target is a fixed 30 fps**: one image every two vertical blanks (33 ms).
- When a frame is slightly late, it is shown at once instead of waiting for the next blank. That can cause a brief tear near the top of the screen, but avoids falling to 20 fps for a miss of 1 ms. At most 12 frames in a row may do this.
- The engine measures the time each frame took and lowers the detail of distant people and cars in five steps when it is running out.
- Time left over at the end of a frame is not wasted: it goes to decompressing the city.

**Draw order:** sky, sun and clouds → large separate pieces (tunnels, facades) → city chunks → rough distant city → trees and planes → glass → people and vehicles → puddles and rain → screen effects → HUD.

## 3. Video memory (4 MB)

The GS addresses memory in 16,384 blocks of 256 bytes. The layout in the city is fixed:

| Blocks | Size | Contents |
|---|---:|---|
| 0–1791 | 448 KB | Image A, 512×448, 16-bit colour |
| 1792–3583 | 448 KB | Image B, 512×448, 16-bit colour |
| 3584–7167 | 896 KB | Depth buffer, 24-bit |
| 7168–16255 | 2,272 KB | Textures and palettes |
| 16256–16383 | 32 KB | Small 128×112 buffer for glow and antialiasing |

- 16-bit colour halves the size of the images. A 4×4 dither pattern hides most of the colour banding.
- Textures use **4 bits per pixel**: 16 colours, chosen per texture, stored in a 32-bit palette. A 128×128 texture takes 8 KB, plus its small palette.
- There are no mipmaps, so distant textures shimmer.
- Textures are shared and counted. One stays in video memory while at least one loaded chunk uses it. Free space is found by first fit.
- Above 90 % occupation, the engine loads new detail more slowly instead of dropping textures that are on screen.

## 4. Geometry and the VU1

A chunk's mesh is a set of *parts*, one per texture. Each part is split into *batches* of up to **78 vertices (26 triangles)**, the unit the VU1 receives.

| Per vertex | Format |
|---|---|
| Position | 3 × 16-bit, relative to the chunk: 1/512 m horizontally, 1/64 or 1/128 m vertically |
| Texture coordinates | 2 × 16-bit |
| Colour by day | 16-bit |
| Colour by night | 16-bit, a separate set |

The mesh is stored exactly as the hardware reads it. DMA sends it **straight from the loaded chunk to the VU1**; the EE never copies or converts vertices.

- **Culling:** whole chunks are tested against the view first, then each batch.
- **Clipping:** only batches that touch the near plane or leave the GS drawing area are clipped, on the EE. The rest never costs the EE any vertex work.
- **VU1 program:** one batch is processed while the next arrives. The main loop is pipelined in three stages and takes **12 cycles per vertex**: transform, perspective-correct texture coordinates, colour and fog.
- Cars have their own entry points in the program, for paint and light, and for dented bodywork. Moving cars from the EE to the VU1 cut their cost from 10–13.6 ms to about 1.5–3 ms per frame (emulator).

### Changing level of detail

When a detailed version replaces a simplified one, it appears through a **4×4 dot pattern** over 16 frames instead of popping in at once. That is the grid of dots you can see on buildings while driving. It needs no transparency sorting and no second image.

## 5. Light and effects

- **Night** light from lamps and windows is baked by the converter into the night colours.
- **Day** light is computed on the console. When a chunk arrives, the engine applies the sun's direction and the shadow of nearby buildings to its day colours, using a height map of the whole city (684 × 516 cells of 8 m). It costs 1–2 ms per frame while chunks arrive, and a chunk is shown only after it is lit.
- **Fog** is per vertex and hides the end of the loaded city.
- After the scene come the tone of the hour, glow around lights, optional antialiasing and optional frame blending. All of them reuse the 32 KB buffer or the previous image.
- The black-and-white death screen swaps palettes. No image is processed.

## 6. How the city is divided

| Unit | Size | Count |
|---|---|---:|
| **Chunk** | 32 × 32 m | 17,528 (inside a 171 × 128 grid) |
| **Neighbourhood** | 4 × 4 chunks, 128 × 128 m | 1,098 |
| **Map textures** | shared by the whole city | 21,893 |

Each chunk exists in several forms, stored separately so that each can be read alone:

| Form | Used for | Compressed, whole city | Average | Largest |
|---|---|---:|---:|---:|
| Detail | Close range | 1,454 MB | 83 KB | 1.97 MB |
| View | Simplified, medium range | 498 MB | 28 KB | 684 KB |
| Ground | Collision only, never drawn | 150 MB | 8.6 KB | 211 KB |
| Texture pack | One per neighbourhood, for its detail | 85.6 MB | 78 KB | 375 KB |

Everything is compressed with LZ4, unit by unit. LZ4 was chosen for how fast it opens, not for how small it gets. If a unit does not shrink, it is stored as it is.

Two more layers fill the gaps:

- **Rough city.** A very simple model of all of Liberty City (2.4 MB) stays in memory. It is drawn only where nothing better is loaded, so the horizon is not empty.
- **Separate pieces.** 399 large objects, such as tunnels, facades and storefronts, do not belong to one chunk. The biggest has 3.7 MB, and pieces above 800 KB are loaded only from 25 m or closer.

### Distances

| Draw distance setting | Fog starts | Fog ends |
|---|---:|---:|
| Near (default from disc) | 22 m | 95 m |
| Normal | 70 m | 145 m |
| Far | 75 m | 215 m |
| Off | 400 m | 900 m |

"Off" does not mean the detailed city is loaded to 900 m. It means you can see where it ends. Detail normally starts to be shown at about 34–65 m, depending on the setting, and stays until about 20–26 m beyond that. Collision is kept within 62 m of the player.

## 7. The disc

The image is about 4.2 GB: 2,048,864 sectors of 2,048 bytes, with an ISO 9660 file system and a UDF bridge. It has very few files, in this order:

| First sector | File | Size | Contents |
|---:|---|---:|---|
| 16 | *descriptors* | | ISO 9660 and UDF |
| 261 | *root directory* | | |
| 294 | `SYSTEM.CNF` | 57 B | Tells the console what to run |
| 295 | `LCRD_000.01` | 3.2 MB | The engine |
| 1,867 | `AUDSRV.IRX` | 19 KB | Sound driver for the IOP |
| 1,877 | `DADOS.PAK` | 1,900 MB | Everything except the map: radio, speech, people, cars, rooms, cutscenes |
| 929,688 | `MZ.IDX` | 1.8 MB | Index of the map |
| 930,588 | `EXTRA.DAT` | 101.5 MB | The 399 separate pieces |
| 980,160 | `MZ0.DAT` | 1,998.8 MB | The map, first part |
| 1,956,160 | `MZ1.DAT` | 189.5 MB | The map, second part |

Sizes in this table use millions of bytes. The map is split because no file may pass 2 GB; the engine treats both parts as one.

### DADOS.PAK

A single file with 324 files inside. It exists because the disc driver used by OPL cannot reliably find files beyond the first sector of the directory.

- The first 5 sectors (10 KB) are the index: number of files, a signature, checksums, and 24 bytes per file: 16 for the name, then its sector and its size. There is room for 365 files.
- The radio takes 1,465 MB of it. Speech, live shows and cutscenes follow, at 3 to 43 MB each.

### The map files

`MZ.IDX` stays in memory for the whole game, so finding any chunk needs no disc access:

- a 32-byte header with the totals and the grid;
- 64 bytes per chunk: grid position, bounding box, sizes, and where its detail and view are;
- 12 bytes for each of the 53,682 units: position on disc, type, compressed size, and the chunk it belongs to.

**The order on disc matters as much as the format.** Neighbourhoods follow a Hilbert curve, a path that visits a map while keeping neighbours close to each other. So two places that are close in the city are usually close on the disc, and the laser travels less. Inside each neighbourhood:

```
[ 16 views ][ ground ][ texture pack ][ 16 details ]
  └── what is needed first ──┘          └── what can wait ──┘
```

One read can bring a whole run of this, which costs a single seek.

## 8. Streaming: from disc to screen

### Step 1: predict

The engine extends the player's path up to 2.5 seconds ahead. It follows the turn being made, not only a straight line.

### Step 2: choose

Every missing unit near that path gets a score in seconds: how soon it will be needed. Roughly in this order:

1. ground under the coming path, so the car never drives onto nothing;
2. the chunk the player is in and its neighbours;
3. holes visible on screen;
4. detail, requested up to 110 m ahead;
5. simplified city further away.

Above about 40 km/h the simplified city ahead passes in front of distant detail. It is better to see a plain building than none.

Between requests with similar scores, the one **closest to where the laser stopped** wins, and going backwards counts double. It is the same idea as an elevator, which does not cross the building for each call.

### Step 3: read

- The chosen unit is joined by its neighbours on disc: up to 64 units or 768 KB in one read. Small gaps, up to 48 KB, are read through, because that is faster than seeking.
- Reading is asynchronous, in slices of 128–256 KB adjusted to the speed of the drive. The game never waits for the city while you play, except when the ground itself is missing.
- Speech and sound effects go first. Then come the map, and people and cars. Music has a long buffer and gives way to the map.

### Step 4: decompress

While one group is being read, another is being opened. LZ4 runs in slices of 12–16 KB, inside the time left in each frame (between 1.5 and 12 ms) and while the EE waits for the GS. A big chunk can take several frames, but does not stop the game.

### Step 5: show

Textures go to video memory, daylight is applied, and the chunk fades in with the dot pattern. Detail also needs its neighbourhood's texture pack, so the pack is always requested first.

### Step 6: make room

When memory is short, units leave in this order: views hidden under a loaded detail, views off screen, then detail behind the player or away from the path. **Nothing within 36 m of the player is removed.** Loaded detail is kept to about 130 m when it fits, so turning around does not read everything again.

Memory also gets fragmented. When there is enough space in total but not in one piece, the engine moves loaded chunks together, at most 1 MB at a time.

### How well it works

With disc speed limited to 1 MB/s in the emulator, on fixed routes of 990 m at 65 km/h:

- no frame stalled waiting for the disc in the four routes of build r69;
- between 4 % and 21 % of the visible chunks had nothing loaded yet, depending on the route (r78);
- about 41 % of the chunks within 50 m were still in their simplified version (r69).

So pop-in is normal at speed. The simplified and rough versions exist to make it less visible.

## 9. When the disc fails

Real drives, USB sticks and network shares make mistakes, and OPL's driver may report only the last part of a failed read. So the engine does not trust it:

- Every map unit has a **checksum**, tested after the read and before use. The index of `DADOS.PAK` has its own.
- After an error, the same area is read again in slices of 8 sectors, several times, with a limit of 12 seconds.
- A unit that keeps failing is set aside for 30 seconds, and the game goes on with its simpler version.
- At start-up, 16 chunks spread over the disc are tested, to detect an incomplete or badly copied ISO.
- A watchdog shows a diagnostic screen if the game makes no progress for 12 seconds.

## 10. Main memory (32 MB)

The program and its fixed buffers end at about 5.65 MB. That leaves roughly **26.5 MB**, minus the stack, for everything else.

| Inside the program | Size |
|---|---:|
| Code | 1.26 MB |
| Constants and initial data | 0.16 MB |
| Fixed buffers | 3.18 MB |
| *of which: the two command lists* | *512 KB* |

Files that stay loaded all the time, by their size on disc:

| Data | Size |
|---|---:|
| Rough model of the whole city | 2,379 KB |
| Map index | 1,799 KB |
| Fences and railings (collision) | 543 KB |
| Sound effects | 516 KB |
| Road network for traffic | 481 KB |
| Street gratings and manholes (collision) | 416 KB |
| Height map for sunlight | 345 KB |
| HUD and map icons | 170 KB |
| Collision index | 137 KB |
| Trees | 122 KB |
| Weapons | 122 KB |
| Map checksums | 106 KB |
| Read buffer | 768 KB |
| Work buffer for decompression | 257 KB |

Animations, the people and vehicles around you, and the player take most of what is left. Animations are stored with reduced precision, which cut them from about 8 MB to about 4 MB (estimate noted in the source code, not measured again).

**The city gets the rest.** The budget is not a fixed number. About once per second the engine checks how much memory is really free, keeps 768 KB in reserve (up to 1 MB more if a large facade is coming), and gives what remains to the map, between **2 and 13 MB**. In practice we measured about 8 MB (r58). Normally up to 40 % of it goes to simplified views, and up to 65 % when driving fast.

8 MB is about 1/500 of the decompressed city.

## 11. Collision, sound and interiors

**Collision** does not use the visible mesh. Each chunk has its ground, walls and objects in a simpler form, and fences come from a separate file with a precision of 12.5 cm. This is why ground can be loaded before the street is drawn.

**Sound** is mixed on both processors: short effects play as compressed samples on the sound chip, while radio, speech and engines are mixed by the EE and sent as a stream. Radio stations are read from the disc in small pieces, between the reads for the city.

**Interiors** replace the city. When you walk in, the city leaves memory and the room is read: 2.5 to 4.6 MB each. Its textures pass through a window of only 256 KB on the way to video memory, and its mesh is split into small blocks, so that it fits even when memory is fragmented. When you leave, the city around the door is read again. That is the loading screen.

**Cutscenes** stream body and face animation from the disc while playing.

## 12. Known technical limits

- **Disc speed is the bottleneck**, before the CPU or the GS. Driving fast in a straight line through dense areas asks for more than the drive delivers.
- 16 colours per texture and no mipmaps: gradients show bands and distant surfaces shimmer.
- Fog and light are per vertex, so they look uneven on large triangles.
- At chunk borders, a detailed and a simplified neighbour do not always meet perfectly. Small gaps can be seen.
- The emulator does not measure VU1 and GS time. Only a real console shows whether a heavy scene holds 30 fps.

## 13. Conclusion

In general, this was a very interesting project to work on with Claude Code. Even though I wasn't writing the code myself, I ended up learning a lot about the PlayStation 2's hardware architecture and the engineering techniques used to overcome the console's limitations.

I spent time researching how Rockstar Games handled data streaming, memory management, level-of-detail (LOD) systems, and rendering in the original GTA trilogy. I also learned about the challenges of streaming assets directly from the DVD, organizing data on the disc to minimize seek times, managing the PS2's limited 32 MB of RAM, and dynamically loading and unloading models as the player moves through the world.

Understanding these techniques was particularly important for this project. Recreating Liberty City on the PS2 was not just a matter of reducing the original game's 3D models and texture resolutions. The new engine also needs to manage memory, disk bandwidth, asset loading, and rendering efficiently enough to keep the world explorable without constantly interrupting gameplay (Despite of how limited the game still is).
