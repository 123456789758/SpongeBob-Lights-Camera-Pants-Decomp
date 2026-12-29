# SpongeBob SquarePants: Lights, Camera, Pants!

A matching decompilation of *SpongeBob SquarePants: Lights, Camera, Pants!* (GameCube, 2005).
Everything except the RenderWare library is decompiled.

This repository does **not** contain any game assets or assembly. You need your own copy of the
game to build it.

Supported versions:

- `GQQE78`: USA

The build produces a byte-identical `main.dol` (on this branch, with `--original`: see
[This branch](#this-branch)). The game and its libraries were compiled with
Metrowerks CodeWarrior (MWCC).

## This branch

This branch, `bugfixes+qol`, adds bug fixes and quality-of-life features to the game. Each is behind a
switch (an `#if` in the source), and the switches are set in `changes` in
[`configure.py`](configure.py): 1 turns one on, 0 keeps the original code.

| Switch | Default | What it does |
|---|---|---|
| `FIX_BUGS` | on | Fixes the original game's bugs, which are marked `//! @bug` in the source (all but a few) |
| `AVOID_UB` | on | Uses safe versions of code with undefined behavior |
| `FLOOR_IT_SPIN_FIX` | on | In Floor It, cars spin when they bump into each other, by where they touch (the original barely turns them) |
| `FLOOR_IT_CAMERA_FIX` | off | In Floor It, the camera looks as high above the car as the level asks, which puts the car lower on the screen, behind the lap counter |
| `FASTER_LOADING` | on | Shortens loading: what was read from the disc is kept in unused sound memory and read back from there, and the game no longer sleeps between checks while it waits. The next part of the Mermaid Man and Barnacle Boy movie is loaded while the current one plays |
| `QUICK_MENU_SCROLLING` | on | Holding a direction moves through the menus faster |
| `ALPHABETICAL_MINIGAMES` | on | Sorts the minigames in the audition selector by title |
| `HALF_LENGTH_MINIGAMES` | on | Halves the minigames' time limits, and the points and scores needed for roles and medals |
| `EASIER_ORDER_UP` | on | In Order Up, one press makes the food, and Y takes it back off the tray |
| `UNLOCK_EVERYTHING` | off | Unlocks the minigames, awards, pictures and figures (they stay unlocked in a save made with it on) |
| `E3_DEMO_MODE` | off | Goes from the title straight to character select, as at a trade show |
| `JIG_TEST_DANCE` | off | Jig on the Brig plays the developers' animation test (the match never ends) |
| `SCRIPT_MESSAGES_ON_SCREEN` | off | Shows the scripts' last 12 messages on the screen |
| `SCRIPT_MESSAGES_TO_LOG` | off | Sends the scripts' messages and errors to Dolphin's log |
| `ON_SCREEN_DEBUG_TEXT` | off | Brings back the scripts' `DebugText` function, which the game has emptied |

`python configure.py --original` turns all of them off and builds the original, byte-identical
`main.dol`. With any switch on, the checksum isn't checked. The progress below is the original
build's.

## Progress

| | Code (fuzzy) | Code (matched) | Functions matched | Files linked | Data matched |
|---|---:|---:|---:|---:|---:|
| **Game code** (engine and game) | 100% | 100% | 8870 / 8870 | 415 / 415 | 100% |
| **SDK** (Dolphin SDK, MSL C, runtime, MetroTRK) | 100% | 100% | 1117 / 1117 | 194 / 194 | 100% |
| **Third-party libraries** (HVQM4, GameMonkey) | 100% | 100% | 451 / 451 | 28 / 28 | 100% |
| **RenderWare** | 0% | 0% | 0 / 1501 | 0 / 166 | 0% |
| **All** | **86.00%** | **86.00%** | **10438 / 11939** | **637 / 803** | **98.87%** |
| **All (excluding RenderWare)** | **100%** | **100%** | **10438 / 10438** | **637 / 637** | **100%** |

- **Fuzzy:** how close the compiled code is to the original overall, instruction by instruction.
- **Matched:** code in functions that compile to exactly the original's instructions.
- **Linked:** files that match completely and are linked into `main.dol` from source.

Every function of the game, the engine, the SDK and the libraries matches, and so does their data.
They are all linked from source. RenderWare is outside the scope of this project: it's split into its
files, but linked from the original objects ([see below](#renderware)).

The game code is THQ Studio Australia's engine ([`src/engine`](src/engine), 1983 functions) and the
game built on it ([`src/game`](src/game), 6887). All of it is written out in C++, except one text
drawing function (`DrawTextToFrameBuffer`) that was hand-written assembly in the original.

Only some of the original names are known. The real ones are those the game itself spells (in its scripts,
strings and error messages); the others are made up. The comment at the top of each file says whether
the file's name is real and which names in it are, and a `// real (...)` tag marks a real name where
it's declared. What isn't understood yet keeps a name made from its address or offset (`fn_<address>`,
`unk<offset>`).

Some of the original code has undefined behavior, such as values read before they're set. Where fixing
it would change the compiled code, the safe version is behind `#if AVOID_UB`. It's on by default on
this branch.

`ninja` prints these numbers at the end of every build; `build/GQQE78/report.json` has them per
file and per function.

### Engine and game folders

The files are sorted into folders by what they do. The engine's are `animation`, `camera`,
`cutscenes`, `files`, `input`, `math`, `memory`, `objects` (with the objects' `parts`), `physics`,
`rendering`, `scripts`, `sound`, `system`, `text`, `util` and `world`. The game's are `animation`,
`camera`, `effects`, `menus`, `minigames`, `movies`, `objects`, `players`, `rendering`, `system`,
`ui` (with its `widgets`) and `util`.

The minigames are sorted by the place they're set in. The places are the game's own: story mode has
eight locations with three minigames each. The other minigames have no location in the game's data,
so they're under `bonus` and `tiebreakers`. Inside, each minigame has its own folder, such as
`jail/rubblerabble`. Every minigame file also starts with the name of its minigame.

| Folder in [`src/game/minigames`](src/game/minigames) | Minigames (their number in the game's files, and their folder) |
|---|---|
| `krustykrab` | Flippin' Out (1, `flippinout`), Order Up (18, `orderup`), The Bouncers (43, `thebouncers`) |
| `goolagoon` | Inflatable Pants (5, `inflatablepants`), Surf Resc-Goo (26, `surfrescgoo`), Weight & Sea (35, `weightandsea`) |
| `boatingschool` | Goo-ladiators (27, `gooladiators`), Floor It (28, `floorit`), Pedal of Honor (32, `pedalofhonor`) |
| `sandstadium` | Rock Bottom (13, `rockbottom`), Jig on the Brig (33, `jigonthebrig`), Beats Me (36, `beatsme`) |
| `chumbucket` | Machine Meltdown (2, `machinemeltdown`), Charge! (4, `charge`), Surface Tension (17, `surfacetension`) |
| `jellyfishfields` | The Tide Piper (15, `thetidepiper`), Jellyfish Jamboree (19, `jellyfishjamboree`), Jellyfish Swish (44, `jellyfishswish`) |
| `jail` | Breakin' Out (12, `breakinout`), Rubble Rabble (42, `rubblerabble`), Seahorse Stampede (45, `seahorsestampede`) |
| `downtown` | Rope Burn (6, `ropeburn`), Flingin' & Swingin' (10, `flinginandswingin`), Blistering Barnacles (11, `blisteringbarnacles`) |
| `bonus` (unlocked by finishing story mode) | Mother of Pearl (3, `motherofpearl`), Tethered & Weathered (8, `tetheredandweathered`), Loot Scootin' (46, `lootscootin`), Hook, Line & Cheddar (97, `hooklineandcheddar`) |
| `tiebreakers` | Two Up (98, `twoup`), Rock, Paper, Scissors (99, `rockpaperscissors`) |

### Libraries

| Library | Source | Derived from | Status |
|---|---|---|---|
| Dolphin SDK (2004, revision 0x2301) | Nintendo, built with MWCC GC/1.2.5n | the [dolsdk2004](https://github.com/doldecomp/dolsdk2004) decomp ([see below](#dolphin-sdk)) | all 88 files matching |
| MSL C, PowerPC EABI runtime, MetroTRK 2.6 | Metrowerks, built with MWCC GC/2.7 | the [Twilight Princess](https://github.com/zeldaret/tp) decomp, with the parts it lacks (or has in another version) from the [Pikmin 2](https://github.com/projectPiki/pikmin2), [n100f](https://github.com/mitsevox/n100f) and [Mario Kart GP 2](https://github.com/naari3/mkgp2-decomp) decomps | all files matching |
| HVQM4 1.5 video decoder | Hudson Soft, built with MWCC GC/1.2.5 | the [LEGO Star Wars](https://github.com/ellierocks767/lsw1-decomp) decomp's (CC0), itself from the [Mortal Kombat: Deadly Alliance](https://github.com/ShulkMaster/mk-da) decomp's (CC0) | matching |
| GameMonkey Script (about 1.1) | Auran (MIT licence), built with MWCC GC/2.7 | the official 1.0 and 1.21 releases from [gmscript.com](https://www.gmscript.com/gamemonkey/downloads/) ([see below](#gamemonkey-script)) | all files matching |
| RenderWare Graphics | Criterion Software, prebuilt, MWCC GC/2.5 | split like the Heavy Iron decomps ([see below](#renderware)) | 166 files split, none decompiled |

#### Dolphin SDK

The SDK files are [dolsdk2004](https://github.com/doldecomp/dolsdk2004)'s, built with its
compiler flags and `SDK_REVISION` 1 (the May 2004 build). The game links a subset of the SDK:
ai, amcstubs, ar, ax, base, card, db, dsp, dvd, exi, gx, mix, mtx, OdemuExi2, odenotstub, os,
pad, si and vi. OdemuExi2's `DebuggerDriver.c`, which dolsdk2004 doesn't have, is the Samurai Jack:
The Shadow of Aku decomp's. The few changes
for this game's build are marked in the source:

- [`gx/GXInit.c`](src/dolphin/gx/GXInit.c): the GX library's build time (in its version
  string) is 30 seconds later than dolsdk2004's; the code is the same.
- [`gx/GXFifo.c`](src/dolphin/gx/GXFifo.c): `CPUFifo` and `GPFifo` are still file-local
  (`static`), as in the earlier SDKs.

#### GameMonkey Script

The game's GameMonkey is a version between the official 1.0 and 1.21 releases (no 1.1 release was
published). [`src/GameMonkey`](src/GameMonkey) is the 1.21 release taken back to the game's
version, with the game's configuration (`gmConfig.h`) and THQ Studio Australia's own changes, for
example `gmVector3`'s `Add`, `Sub` and `Mul` methods and number parameters that accept integers.
Every change from the release is marked `// SBLCP:`.

#### RenderWare

The game links Criterion's prebuilt RenderWare Graphics libraries. They are the same build as
those in the decomps of Heavy Iron's
[Rise of the Underminer](https://github.com/seilc/rotu),
[The Incredibles](https://github.com/seilc/incredibles) and
[Ratatouille](https://github.com/seilc/rat), so they are set up the same way: one library per
RenderWare library (`rwcore`, `rpworld`, `rpskinmatfx`, ...), with the files in Criterion's
`rwsdk/` layout and no source. Unlike those decomps, RenderWare isn't counted as SDK code: it has
its own row in the progress table.

The files were found by matching the game's functions, in order and by size, with those decomps'
symbols (and [Battle for Bikini Bottom](https://github.com/bfbbdecomp/bfbb)'s, for `bafsys.c`). Their
functions and data are named as they are there.

The game also has RenderWare code that isn't in those games' symbols, such as the 2D toolkit (`rt2d`), the
standard particles (`rpprtstd`) and UV animation (`rpuvanim`). It was split and named the same way
from other games' debug symbols: [Piglet's Big Game](https://github.com/tgsm/pbg), the
[GTA San Andreas Android](https://github.com/Almamu/gtasa-android-matching) debug info and
[PS2 prototype symbol tables](https://github.com/HAB3X/ps2-decomp-library). Some RenderWare type
names in `src/` are from the [Ratatouille prototype's debug info](https://github.com/seilc/hidwarfs).
Files and libraries that none of these name are called `unk_<address>`, and functions they don't name
keep their `fn_<address>` names.

## Dependencies

The compilers (Metrowerks CodeWarrior),
[decomp-toolkit](https://github.com/encounter/decomp-toolkit) and
[objdiff](https://github.com/encounter/objdiff) are downloaded automatically by the build. You only
need Python and ninja.

### Windows

Use native tooling; WSL or msys2 are **not** required. (Under WSL, [objdiff](#diffing) gets no
file system notifications, so it can't rebuild automatically.)

- Install [Python](https://www.python.org/downloads/) and add it to `%PATH%`.
- Install [ninja](https://github.com/ninja-build/ninja/releases) and add it to `%PATH%`, or run
  `pip install ninja`.

### macOS and Linux

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages)
  (`brew install ninja` on macOS).

[wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, is downloaded
and used automatically to run the compilers.

## Building

1. Clone the repository.
2. Copy your game's disc image to `orig/GQQE78`. Supported formats: ISO (GCM), RVZ, WIA, WBFS,
   CISO, NFS, GCZ, TGC. After the first build, the image can be deleted to save space.
3. Configure and build:

   ```sh
   python configure.py
   ninja
   ```

A successful `--original` build ends with `build/GQQE78/main.dol: OK`.

## Diffing

After the first build, an `objdiff.json` exists in the project root. Download the latest release of
[objdiff](https://github.com/encounter/objdiff) and set `Project directory` in its project settings;
the configuration loads automatically.

Select an object in the left sidebar to diff it. Changes to source files, headers, `configure.py`,
`splits.txt` or `symbols.txt` rebuild automatically.

![](assets/objdiff.png)

## Notes for contributors

- **Data diffing:** objdiff pairs data by symbol name, so a unit's string and constant literals
  (`@123`, ...) are named in `symbols.txt` as the compiler names them.
- **Dead stripping:** the linker removed the functions and data nothing referred to, so the DOL
  has only part of each object. `splits.txt` gives each unit the range its kept symbols span.
- **Editor support:** `python configure.py` writes `compile_commands.json` for clangd, with the
  flags that let clang read CodeWarrior code
  ([`include/clangd/mwcc_compat.h`](include/clangd/mwcc_compat.h)). The SDK's whole-function
  `asm` blocks can't be parsed by clang, so [`.clangd`](.clangd) hides its diagnostics there.

### Ghidra

To analyze the game in [Ghidra](https://github.com/NationalSecurityAgency/ghidra), import
`main.dol` into a project (e.g. with the GameCubeLoader extension) and close the project. Then copy
the decomp's function bounds, names, data types, source files and SDK prototypes into it:

```sh
python tools/ghidra/sync.py --ghidra <ghidra install dir> path/to/Project.gpr
```

Add `--analyze` on a freshly imported program. Run it again whenever `symbols.txt` gains names;
edits made in Ghidra are kept.

To read Ghidra's decompilation of a file next to its assembly, export it (the project is opened
read-only and must not be open in Ghidra):

```sh
python tools/ghidra/decompile.py --ghidra <ghidra install dir> path/to/Project.gpr dolphin/os/OS.c
```

The C is written to `build/ghidra/decomp/<unit>.c`. Address ranges (`802C726C-802C7300`) work too.

## References

- [decomp-toolkit](https://github.com/encounter/decomp-toolkit) and the
  [dtk-template](https://github.com/encounter/dtk-template) this project is based on
- [objdiff](https://github.com/encounter/objdiff), the diffing tool
- [mweppc](https://github.com/doldecomp/mweppc), a reconstruction of the CodeWarrior PowerPC
  compiler, for working out how a function was compiled
- [Discord: GC/Wii Decompilation](https://discord.gg/hKx3FJJgrV)
