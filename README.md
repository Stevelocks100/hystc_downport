# This is an Atari downport of a game called ["Have you seen this cat?"](https://store.steampowered.com/app/3878840/Have_You_Seen_This_Cat/) on Steam.

# Compiling:

| Command | What it do |
| --- | --- |
| make | Builds the game |
| make game | Alternative for bulding the game |
| make all | Builds the game and the tests |
| make test | Builds all the tests; All tests go to the "tests" folder |
| make raster | Builds the raster tests |
| make render | Builds the renderer tests |
| make model | Builds the model tests |
| make input | Builds the input tests |
| make sound | Builds all the sound related tests |
| make effects | Builds the effects tests |
| make music | Builds the music tests |
| make psg | Builds the PSG tests |
| make menu | Builds the menu tests (MAY NOT BE FUNCTIONAL AFTER REMOVING SYSTEM CALLS) (but at the same time, just launch the game to view the menu lol) |
| make timing | Builds the timing tests |
| make path | Builds the pathfinding tests |

## **For anyone outside the university seeing this:**

This was made for an Atari ST emulator called "Steem", with a very specific C compiler used.
Meaning I'm not sure much to anybody who didn't get Steem from D2L would be able to compile this. The TOS files are provided regardless within the repository.

# Checkpoint 5
- VBL ISR ✅
- IKBD ISR ✅
- Mouse driven splash screen ✅
# Checkpoint 4
- Music ✅
- SFX ✅
- Sound Test Drivers ✅
- Splash Screen with Main Menu ✅
# Checkpoint 3
- Input Module ✅
- Main Game Module ✅
- Double Buffering ✅
# Checkpoint 2
- Main Game Model ✅
- Object Type Models ✅
  - Player ✅
  - Cat ✅
  - CopyCat ✅
  - Terminal ✅
  - DisposalBin ✅
  - Stamina Bar ✅
- Object Behaviour Functions ✅
  - Player ✅
  - Cat ✅
  - CopyCat ✅
  - Terminal ✅
  - DisposalBin ✅
  - Stamina Bar ✅
- Event Handler functions ✅
  - Asynchronous ✅
  - Synchronous ✅
  - Conditional ✅
  - Test Driver ✅
- Raster Graphics library ✅
  - Test Driver ✅
- Renderer module ✅
  - Test Driver ✅
  - Sprites ✅
    - Cat (directions) ✅
    - Player (directions) ✅
    - Copycat (directions) ✅
    - Floor (blank i guess) ✅
    - Noisetraps ✅
    - Wall ✅
    - Door (both halves, open/closed) ✅
    - Terminal ✅
    - Disposal Bin ✅
    - Elevator Wall ✅
    - 3x3 dotted box beside the elevator ✅
