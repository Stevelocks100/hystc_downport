

# Checkpoint 2
- Object Type Models ✅
- Main Game Model ❌
  - Object Behaviour Functions ❌
    - Player ✅
    - Cat ❌
    - CopyCat ❌
    - Terminal ✅
    - DisposalBin ❌
    - Noise Traps ❌
    - Stamina Bar ✅
  - Event Handler functions ❌
    - Asynchronous ✅
    - Synchronous ❌
    - Conditional ❌
  - Test Driver ❌
- Raster Graphics library ✅
  - test driver ✅
- Renderer module ❌
  - test driver ❌
  - Sprites
    - Cat (anim)
    - Player (anim, directions)
    - Copycat (idle, moving, directions)
    - Floor (likely blank)
    - Noisetraps (2)
    - Wall
    - Door
    - Terminal
    - Disposal Bin



for later:
MAKEFILE consists of a buncha things like $(CC) -g -c (file).c
which compiles into .o files presumably

## Raster visual showcase

`src/render/tests.c` displays 13 static showcase pages. It opens directly to
screen drawing, with no automated checks, comparisons, reports or startup menu.
The separate game-model renderer is still unfinished.

From Gulam, in `D:\hystc`, use 640x400 monochrome mode and run:

```
make test
rasttest.tos
```

`make` also builds the showcase by default. The executable contains only
`tests.c` and the required `raster.c` implementation.

Any key advances to the next page; Escape exits. The showcase uses `Physbase`,
the TOS font table, and TOS keyboard calls, and restores the original screen
contents when finished.

The pages display pixels, lines, filled/cleared regions, squares, triangles,
8/16/32-bit bitmaps at different alignments, clipping, text, and flashlight masks.
Coordinates remain `(row, col)` and rectangle dimensions are `(height, width)`.
