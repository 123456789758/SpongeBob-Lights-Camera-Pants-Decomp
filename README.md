# SpongeBob SquarePants: Lights, Camera, Pants!

A work-in-progress decompilation of *SpongeBob SquarePants: Lights, Camera, Pants!* (GameCube,
2005).

This repository does **not** contain any game assets or assembly. You need your own copy of the
game to build it.

Supported versions:

- `GQQE78`: USA

The build produces a byte-identical `main.dol`. The game and its libraries were compiled with
Metrowerks CodeWarrior (MWCC).

## Progress

| | Code (fuzzy) | Code (matched) | Functions matched | Files linked | Data matched |
|---|---:|---:|---:|---:|---:|
| **Game code** | – | – | – | – | – |
| **SDK** (Dolphin SDK, MSL C, runtime, MetroTRK) | 100% | 100% | 1117 / 1117 | 191 / 191 | 99.93% |
| **Third-party libraries** (HVQM4, GameMonkey) | 99.99% | 99.83% | 450 / 451 | 26 / 27 | 90.48% |
| **RenderWare** | 0% | 0% | 0 / 1006 | 0 / 116 | 0% |
| **All** | **11.35%** | **11.35%** | **1567 / 11941** | **217 / 447** | **15.78%** |

- **Fuzzy:** how close the compiled code is to the original overall, instruction by instruction.
- **Matched:** code in functions that compile to exactly the original's instructions.
- **Linked:** files that match completely and are linked into `main.dol` from source.

The game code is not split into files yet, so it has no numbers of its own; it counts towards
**All**. RenderWare is split into its files but not decompiled yet ([see below](#renderware)).

`ninja` prints these numbers at the end of every build; `build/GQQE78/report.json` has them per
file and per function.

### Libraries

| Library | Source | Derived from | Status |
|---|---|---|---|
| Dolphin SDK (2004, revision 0x2301) | Nintendo, built with MWCC GC/1.2.5n | the [dolsdk2004](https://github.com/doldecomp/dolsdk2004) decomp ([see below](#dolphin-sdk)) | all 88 files matching |
| MSL C, PowerPC EABI runtime, MetroTRK 2.6 | Metrowerks, built with MWCC GC/2.7 | the [Twilight Princess](https://github.com/zeldaret/tp) decomp, with the parts it lacks (or has in another version) from the [Pikmin 2](https://github.com/projectPiki/pikmin2), [n100f](https://github.com/mitsevox/n100f) and [Mario Kart GP 2](https://github.com/naari3/mkgp2-decomp) decomps | all files matching |
| HVQM4 1.5 video decoder | Hudson Soft, built with MWCC GC/1.2.5 | the [LEGO Star Wars](https://github.com/ellierocks767/lsw1-decomp) decomp's (CC0), itself from the [Mortal Kombat: Deadly Alliance](https://github.com/ShulkMaster/mk-da) decomp's (CC0) | matching |
| GameMonkey Script (about 1.1) | Auran (MIT licence), built with MWCC GC/2.7 | the official 1.0 and 1.21 releases from [gmscript.com](https://www.gmscript.com/gamemonkey/downloads/) ([see below](#gamemonkey-script)) | all files matching except `gmMathLib.cpp`, where one function (`gmfAbs`) reloads a pointer the compiler keeps in a register |
| RenderWare Graphics | Criterion Software, prebuilt, MWCC GC/2.5 | split like the Heavy Iron decomps ([see below](#renderware)) | 116 files split, none decompiled |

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
functions and data are named as they are there. About 500 functions in 13 address ranges match
none of those games and are not split yet. They include plugins those games don't use: the game
has `rpuvanim.c`'s source-control ID string, for example.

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

A successful build ends with `build/GQQE78/main.dol: OK`.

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
