# Engine source code

The PS2 program, in C, with one VU1 microprogram in assembly. It uses only [PS2SDK](https://github.com/ps2dev/ps2sdk). There is no GTA IV code or game file here: the engine reads the data that the builder converts from your own copy.

[TECHNICAL.md](../TECHNICAL.md) explains how it works: drawing, map chunks, streaming and memory.

## Folders

| Folder | Contents |
|---|---|
| `src/core` | Main loop, shared types (`engine.h`) and test scenes (`bench*`) |
| `src/platform` | DMA and VIF1, disc and folder reading, controller, watchdog |
| `src/graphics` | Renderer, VU1 program, textures in video memory, camera |
| `src/world` | Map chunks, streaming, collision, distant city |
| `src/character` | Models, animation, player movement, ragdoll |
| `src/gameplay` | Cars, people, police, weapons, missions, HUD, menus, phone, interiors |
| `src/audio` | Sound effects, radio and speech |

## Compile

You need Windows and the [PS2DEV](https://github.com/ps2dev/ps2dev) toolchain.

```powershell
engine\build.ps1 -Ps2dev "C:\ps2dev"
```

The result goes to `engine\out`. Add `-Tests` to include the test scenes. To use your build in the ISO, copy `LIBERTY.ELF` over the one in this folder and run the builder.

## Porting to another system

- `src/platform` and `src/graphics` are tied to the PS2, and so is the VU0 code (inline assembly) in other folders. Those parts must be rewritten.
- Game rules, vehicle physics, ragdoll, streets and mission scripts are mostly plain C.
- The converted files are made for the PS2: small textures with 16 colours and geometry packed for the VU1. The Python tools in `converter` show every format.

Many names and comments are in Portuguese.
