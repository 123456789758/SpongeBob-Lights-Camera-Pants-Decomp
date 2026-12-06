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
| **Dolphin SDK** | 100% | 100% | 730 / 730 | 81 / 81 | 100% |
| **All** | **4.53%** | **4.53%** | **730 / 11940** | **81 / 168** | **9.00%** |

- **Fuzzy:** how close the compiled code is to the original overall, instruction by instruction.
- **Matched:** code in functions that compile to exactly the original's instructions.
- **Linked:** files that match completely and are linked into `main.dol` from source.

The game code is not split into files yet, so it has no numbers of its own; it counts towards
**All**.

`ninja` prints these numbers at the end of every build; `build/GQQE78/report.json` has them per
file and per function.

### Libraries

| Library | Source | Derived from | Status |
|---|---|---|---|
| Dolphin SDK (2004, revision 0x2301) | Nintendo, built with MWCC GC/1.2.5n | the [dolsdk2004](https://github.com/doldecomp/dolsdk2004) decomp ([see below](#dolphin-sdk)) | all 81 files matching |
| MSL C, PowerPC EABI runtime, MetroTRK 2.6 | Metrowerks | – | not started |
| RenderWare Graphics | Criterion Software | – | not started |
| HVQM4 1.5 video decoder | Hudson Soft | – | not started |

#### Dolphin SDK

The SDK files are [dolsdk2004](https://github.com/doldecomp/dolsdk2004)'s, built with its
compiler flags and `SDK_REVISION` 1 (the May 2004 build). The game links a subset of the SDK:
ai, ar, ax, base, card, db, dsp, dvd, exi, gx, mix, mtx, os, pad, si and vi. The few changes
for this game's build are marked in the source:

- [`gx/GXInit.c`](src/dolphin/gx/GXInit.c): the GX library's build time (in its version
  string) is 30 seconds later than dolsdk2004's; the code is the same.
- [`gx/GXFifo.c`](src/dolphin/gx/GXFifo.c): `CPUFifo` and `GPFifo` are still file-local
  (`static`), as in the earlier SDKs.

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
