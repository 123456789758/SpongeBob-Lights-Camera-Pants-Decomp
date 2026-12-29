#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import re
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GQQE78",  # 0
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--original",
    action="store_true",
    help="turn off all of this branch's changes and build the original main.dol",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

# This branch's changes to the game: 1 turns one on, 0 keeps the original code (`#if <name>` in the source).
# With all of them off, or with --original, main.dol is byte-identical to the original.
changes = {
    # Fixes for the original game's bugs (marked with "//! @bug" in the source)
    "FIX_BUGS": 1,
    # Safe versions of code with undefined behavior
    "AVOID_UB": 1,
    # Bug fixes that change how Floor It plays (not part of FIX_BUGS)
    "FLOOR_IT_SPIN_FIX": 1,    # cars spin when they bump into each other, by where they touch
    "FLOOR_IT_CAMERA_FIX": 0,  # the camera looks as high above the car as the level asks (the car is lower on the screen)
    # Quality of life
    "FASTER_LOADING": 1,          # keeps files it has read in unused sound memory, doesn't oversleep, loads the movie ahead
    "QUICK_MENU_SCROLLING": 1,    # holding a direction moves through the menus faster
    "ALPHABETICAL_MINIGAMES": 1,  # sorts the audition selector by title
    "HALF_LENGTH_MINIGAMES": 1,   # halves the minigames' time limits and what roles and medals need
    "EASIER_ORDER_UP": 1,         # one press makes the food, and Y takes it back off the tray
    # Extras
    "UNLOCK_EVERYTHING": 0,          # minigames, awards, pictures and figures (stays in the save once saved)
    "E3_DEMO_MODE": 0,               # from the title straight to character select, as at a trade show
    "JIG_TEST_DANCE": 0,             # Jig on the Brig plays the developers' animation test
    "SCRIPT_MESSAGES_ON_SCREEN": 0,  # shows the scripts' last 12 messages
    "SCRIPT_MESSAGES_TO_LOG": 0,     # sends the scripts' messages and errors to Dolphin's log
    "ON_SCREEN_DEBUG_TEXT": 0,       # brings back the scripts' emptied DebugText function
}
if args.original:
    changes = dict.fromkeys(changes, 0)
if any(changes.values()):
    args.non_matching = True

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.9.0"
config.objdiff_tag = "v3.8.3"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# clangd (the editor's code analysis, compile_commands.json): the template translates MWCC flags
# only, so every unit also gets CodeWarrior's __declspec, its intrinsics (include/clangd/) and the
# Dolphin SDK's recursive private include directory ("-ir src/dolphin").
# CodeWarrior also allows passing the address of a temporary (f(&T(x))), an error in clang by default.
config.extra_clang_flags = [
    "-fdeclspec",
    "-Wno-address-of-temporary",
    "-include",
    "include/clangd/mwcc_compat.h",
    *(f"-I{p.as_posix()}" for p in [Path("src/dolphin"), *sorted(Path("src/dolphin").rglob("*"))] if p.is_dir()),
]

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
    *(f"-D{name}={value}" for name, value in changes.items()),
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Metrowerks library flags: the CodeWarrior runtime, MSL C and MetroTRK are built against MSL's
# own C headers (DOLPHIN_MSL_LIBC keeps the SDK's types.h from pulling in include/libc)
cflags_msl = [
    *cflags_base,
    "-i src",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C++/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/Runtime/Inc",
    "-i src/PowerPC_EABI_Support/MetroTRK",
    "-i src/PowerPC_EABI_Support",
    "-i include/dolphin",  # for types.h includes
    "-D__GEKKO__",
    "-DDOLPHIN_MSL_LIBC",
]

cflags_runtime = [
    *cflags_msl,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-common off",
    "-char signed",
    "-func_align 4",
    "-DMSL_USE_INLINES=1",
    "-inline deferred,auto",
]

cflags_trk = [
    *cflags_msl,
    "-use_lmw_stmw on",
    "-rostr",
    "-gccinc",
    "-common off",
    "-inline deferred,auto",
    "-char signed",
    "-sdata 0",
    "-sdata2 0",
]

# GameMonkey Script flags: the engine's script VM (Auran's MIT-licensed GameMonkey, an early-2004
# version between the 1.0 and 1.21 releases), built against MSL's C headers
cflags_gamemonkey = [
    *cflags_msl,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-char unsigned",
    "-DMSL_USE_INLINES=1",
    '-pragma "cpp_extensions on"',  # the game's gmVector3 keeps 1.21's anonymous struct union
    "-sym on",  # the game built GameMonkey with debug info: weak functions go in their own sections, linked last
    "-i src/GameMonkey/gm",
    "-i src/GameMonkey/binds",
    "-i src/GameMonkey/platform/gc",
]

# THQ Studio Australia's engine and the game code built on it: GameMonkey's flags (built for the same
# game with GC/2.7), which the matching files confirm.
cflags_engine = [
    *cflags_msl,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-char unsigned",
    "-DMSL_USE_INLINES=1",
    "-sym on",
    # the engine binds itself to GameMonkey
    "-i src/GameMonkey/gm",
    "-i src/GameMonkey/binds",
    "-i src/GameMonkey/platform/gc",
]

# RenderWare flags (Criterion's RenderWare Graphics, prebuilt). Its units are split but have no
# source, so nothing is compiled with these: decomp.me scratches get them. They are the Heavy Iron
# decomps' flags for the same RenderWare build, with one recursive include for all of its folders.
cflags_rwcore = [
    *cflags_base,
    "-sym on",
    "-DDOLPHIN",
    "-DRW_USE_SPF",
    "-DRWNOVECMULTFUNCS",
    "-gccinc",
    "-ir src/rwsdk",
]

# Dolphin SDK flags: Nintendo's prebuilt libraries (April 2004 SDK; the OS library is the
# May 21 2004 patch, SDK_REVISION 1), as built by doldecomp/dolsdk2004.
cflags_dolphin = [
    "-nodefaults",
    "-proc gekko",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-enum int",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    "-char unsigned",
    "-maxerrors 1",
    "-nosyspath",
    "-i include",
    "-i include/libc",
    f"-i build/{config.version}/include",
    "-ir src/dolphin",  # private headers (__os.h, __gx.h, ...)
    "-D__GEKKO__",
    "-DSDK_REVISION=1",
    "-DRELEASE",
]
if args.warn == "all":
    cflags_dolphin.append("-W all")
elif args.warn == "off":
    cflags_dolphin.append("-W off")
elif args.warn == "error":
    cflags_dolphin.append("-W error")
# dvd, mtx and CARDOpen were built with signed chars
cflags_dolphin_signed = [*cflags_dolphin, "-char signed"]
# EXIBios was built at a lower optimization level (the flag is replaced, not appended:
# mwcc combines a later -O3,p with an earlier -O4,p)
cflags_dolphin_O3 = ["-O3,p" if flag == "-O4,p" else flag for flag in cflags_dolphin]

config.linker_version = "GC/2.7"


# Helper function for Dolphin libraries
def DolphinLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_dolphin,
        "progress_category": "sdk",
        "objects": objects,
    }


# Helper function for RenderWare libraries
def RenderWareLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/2.5",
        "cflags": cflags_rwcore,
        "progress_category": "rw",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    DolphinLib(
        "ax",
        [
            Object(Matching, "dolphin/ax/AX.c"),
            Object(Matching, "dolphin/ax/AXAlloc.c"),
            Object(Matching, "dolphin/ax/AXAux.c"),
            Object(Matching, "dolphin/ax/AXCL.c"),
            Object(Matching, "dolphin/ax/AXOut.c"),
            Object(Matching, "dolphin/ax/AXSPB.c"),
            Object(Matching, "dolphin/ax/AXVPB.c"),
            Object(Matching, "dolphin/ax/AXComp.c"),
            Object(Matching, "dolphin/ax/DSPCode.c"),
            Object(Matching, "dolphin/ax/AXProf.c"),
        ],
    ),
    DolphinLib(
        "os",
        [
            Object(Matching, "dolphin/os/OS.c"),
            Object(Matching, "dolphin/os/OSAlarm.c"),
            Object(Matching, "dolphin/os/OSAlloc.c"),
            Object(Matching, "dolphin/os/OSArena.c"),
            Object(Matching, "dolphin/os/OSAudioSystem.c"),
            Object(Matching, "dolphin/os/OSCache.c"),
            Object(Matching, "dolphin/os/OSContext.c"),
            Object(Matching, "dolphin/os/OSError.c"),
            Object(Matching, "dolphin/os/OSExec.c"),
            Object(Matching, "dolphin/os/OSFont.c"),
            Object(Matching, "dolphin/os/OSInterrupt.c"),
            Object(Matching, "dolphin/os/OSLink.c"),
            Object(Matching, "dolphin/os/OSMemory.c"),
            Object(Matching, "dolphin/os/OSMutex.c"),
            Object(Matching, "dolphin/os/OSReboot.c"),
            Object(Matching, "dolphin/os/OSReset.c"),
            Object(Matching, "dolphin/os/OSResetSW.c"),
            Object(Matching, "dolphin/os/OSRtc.c"),
            Object(Matching, "dolphin/os/OSSync.c"),
            Object(Matching, "dolphin/os/OSThread.c"),
            Object(Matching, "dolphin/os/OSTime.c"),
            Object(Matching, "dolphin/os/__ppc_eabi_init.c"),
            Object(Matching, "dolphin/os/__start.c"),
        ],
    ),
    DolphinLib(
        "pad",
        [
            Object(Matching, "dolphin/pad/Padclamp.c"),
            Object(Matching, "dolphin/pad/Pad.c"),
        ],
    ),
    {
        "lib": "MSL_C",
        "mw_version": "GC/2.7",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/abort_exit.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/alloc.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/errno.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ansi_files.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Src/ansi_fp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/arith.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/buffer_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/char_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Src/critical_regions.gamecube.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ctype.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/locale.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/direct_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/file_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/FILE_POS.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mbstring.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem_funcs.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/misc_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/printf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/qsort.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/rand.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/scanf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/string.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/float.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/strtold.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/strtoul.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/wchar_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Src/uart_console_io_gcn.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_acos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_asin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_exp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log10.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_atan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ceil.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_copysign.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_floor.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_frexp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ldexp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_modf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_acos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_asin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_exp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log10.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_sqrt.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Src/math_ppc.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_sqrt.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/extras.c"),
        ],
    },
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": "GC/2.7",
        "cflags": cflags_runtime,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__mem.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__va_arg.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/global_destructor_chain.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/CPlusLibPPC.cp"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/NMWException.cp", extra_cflags=["-Cpp_exceptions on"]),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/ptmf.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/runtime.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__init_cpp_exceptions.cpp"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/Gecko_ExceptionPPC.cp"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/GCN_mem_alloc.c", extra_cflags=["-str reuse,nopool,readonly"]),
        ],
    },
    {
        "lib": "TRK_MINNOW_DOLPHIN",
        "mw_version": "GC/2.7",
        "cflags": cflags_trk,
        "progress_category": "sdk",
        "objects": [
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/mainloop.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/nubevent.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/nubinit.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/msg.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/msgbuf.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/serpoll.c", extra_cflags=["-sdata 8"]),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Os/dolphin/usr_put.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/dispatch.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/msghndlr.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/support.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/mutex_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/notify.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Processor/ppc/Generic/flush_cache.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/mem_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Processor/ppc/Generic/targimpl.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Processor/ppc/Export/targsupp.s"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Processor/ppc/Generic/mpc_7xx_603e.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Processor/ppc/Generic/exception.s"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Os/dolphin/dolphin_trk.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Portable/main_TRK.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Os/dolphin/dolphin_trk_glue.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Os/dolphin/targcont.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Os/dolphin/target_options.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Export/mslsupp.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/debugger/embedded/MetroTRK/Os/dolphin/UDP_Stubs.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/gamedev/cust_connection/cc/exi2/GCN/EXI2_DDH_GCN/main.c", extra_cflags=["-sdata 8"]),
            Object(Matching, "TRK_MINNOW_DOLPHIN/gamedev/cust_connection/utils/common/CircleBuffer.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/gamedev/cust_connection/cc/exi2/GCN/EXI2_GDEV_GCN/main.c", extra_cflags=["-sdata 8"]),
            Object(Matching, "TRK_MINNOW_DOLPHIN/gamedev/cust_connection/utils/common/MWTrace.c"),
            Object(Matching, "TRK_MINNOW_DOLPHIN/gamedev/cust_connection/utils/gc/MWCriticalSection_gc.c"),
        ],
    },
    DolphinLib(
        "dvd",
        [
            Object(Matching, "dolphin/dvd/dvdlow.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/dvd/dvdfs.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/dvd/dvd.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/dvd/dvdqueue.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/dvd/dvderror.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/dvd/dvdidutils.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/dvd/dvdFatal.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/dvd/fstload.c", cflags=cflags_dolphin_signed),
        ],
    ),
    DolphinLib(
        "ai",
        [
            Object(Matching, "dolphin/ai/ai.c"),
        ],
    ),
    DolphinLib(
        "amcstubs",
        [
            Object(Matching, "dolphin/amcstubs/AmcExi2Stubs.c"),
        ],
    ),
    DolphinLib(
        "ar",
        [
            Object(Matching, "dolphin/ar/ar.c"),
            Object(Matching, "dolphin/ar/arq.c"),
        ],
    ),
    DolphinLib(
        "base",
        [
            Object(Matching, "dolphin/base/PPCArch.c"),
        ],
    ),
    DolphinLib(
        "card",
        [
            Object(Matching, "dolphin/card/CARDBios.c"),
            Object(Matching, "dolphin/card/CARDUnlock.c"),
            Object(Matching, "dolphin/card/CARDRdwr.c"),
            Object(Matching, "dolphin/card/CARDBlock.c"),
            Object(Matching, "dolphin/card/CARDDir.c"),
            Object(Matching, "dolphin/card/CARDCheck.c"),
            Object(Matching, "dolphin/card/CARDNet.c"),
            Object(Matching, "dolphin/card/CARDMount.c"),
            Object(Matching, "dolphin/card/CARDFormat.c"),
            Object(Matching, "dolphin/card/CARDOpen.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/card/CARDCreate.c"),
            Object(Matching, "dolphin/card/CARDRead.c"),
            Object(Matching, "dolphin/card/CARDWrite.c"),
            Object(Matching, "dolphin/card/CARDDelete.c"),
            Object(Matching, "dolphin/card/CARDStat.c"),
        ],
    ),
    DolphinLib(
        "db",
        [
            Object(Matching, "dolphin/db/db.c"),
        ],
    ),
    DolphinLib(
        "dsp",
        [
            Object(Matching, "dolphin/dsp/dsp.c"),
            Object(Matching, "dolphin/dsp/dsp_debug.c"),
            Object(Matching, "dolphin/dsp/dsp_task.c"),
        ],
    ),
    DolphinLib(
        "exi",
        [
            Object(Matching, "dolphin/exi/EXIBios.c", cflags=cflags_dolphin_O3),
            Object(Matching, "dolphin/exi/EXIUart.c"),
        ],
    ),
    DolphinLib(
        "gx",
        [
            Object(Matching, "dolphin/gx/GXInit.c"),
            Object(Matching, "dolphin/gx/GXFifo.c"),
            Object(Matching, "dolphin/gx/GXAttr.c"),
            Object(Matching, "dolphin/gx/GXMisc.c"),
            Object(Matching, "dolphin/gx/GXGeometry.c"),
            Object(Matching, "dolphin/gx/GXFrameBuf.c"),
            Object(Matching, "dolphin/gx/GXLight.c"),
            Object(Matching, "dolphin/gx/GXTexture.c"),
            Object(Matching, "dolphin/gx/GXBump.c"),
            Object(Matching, "dolphin/gx/GXTev.c"),
            Object(Matching, "dolphin/gx/GXPixel.c"),
            Object(Matching, "dolphin/gx/GXDisplayList.c"),
            Object(Matching, "dolphin/gx/GXTransform.c"),
            Object(Matching, "dolphin/gx/GXPerf.c"),
        ],
    ),
    DolphinLib(
        "mix",
        [
            Object(Matching, "dolphin/mix/mix.c"),
        ],
    ),
    DolphinLib(
        "mtx",
        [
            Object(Matching, "dolphin/mtx/mtx.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/mtx/mtx44.c", cflags=cflags_dolphin_signed),
        ],
    ),
    DolphinLib(
        "OdemuExi2",
        [
            # Deferred inlining: the functions come out in reverse source order.
            Object(Matching, "dolphin/OdemuExi2/DebuggerDriver.c", cflags=[*cflags_dolphin, "-inline deferred"]),
        ],
    ),
    DolphinLib(
        "odenotstub",
        [
            Object(Matching, "dolphin/odenotstub/odenotstub.c"),
        ],
    ),
    DolphinLib(
        "si",
        [
            Object(Matching, "dolphin/si/SIBios.c"),
            Object(Matching, "dolphin/si/SISamplingRate.c"),
        ],
    ),
    DolphinLib(
        "vi",
        [
            Object(Matching, "dolphin/vi/vi.c"),
        ],
    ),
    # Hudson Soft's HVQM4 1.5 video decoder, a prebuilt MWCC library: from the LEGO Star Wars
    # decomp (ellierocks767/lsw1-decomp, CC0), itself from the Mortal Kombat: Deadly Alliance
    # decomp (ShulkMaster/mk-da, CC0)
    {
        "lib": "hvqm4dec",
        "mw_version": "GC/1.2.5",
        "cflags": cflags_dolphin,
        "progress_category": "lib",
        "objects": [
            Object(Matching, "hvqm4dec/hvqm4dec.c"),
        ],
    },
    # THQ Studio Australia's engine: split by tools/tu_detect.py (no file names survive in the DOL,
    # so the files are named after their first function until their real names are known)
    {
        "lib": "Engine",
        "mw_version": "GC/2.7",
        "cflags": cflags_engine,
        "progress_category": "game",
        "objects": [
            Object(Matching, "engine/memory/NewDelete.cpp"),
            Object(Matching, "engine/physics/CollisionGeometry.cpp"),
            Object(Matching, "engine/physics/OrientedBoxTests.cpp"),
            Object(Matching, "engine/physics/CollisionIndex.cpp"),
            Object(Matching, "engine/physics/CollisionObject.cpp"),
            Object(Matching, "engine/physics/CollisionBox.cpp"),
            Object(Matching, "engine/physics/CollisionBoxCast.cpp"),
            Object(Matching, "engine/physics/CollisionMesh.cpp"),
            Object(Matching, "engine/physics/MovingCollisionMesh.cpp"),
            Object(Matching, "engine/physics/StaticCollisionMesh.cpp"),
            Object(Matching, "engine/physics/CollisionSphere.cpp"),
            Object(Matching, "engine/physics/CollisionTrigger.cpp"),
            Object(Matching, "engine/physics/CollisionMeshData.cpp"),
            Object(Matching, "engine/physics/Rope.cpp"),
            Object(Matching, "engine/physics/SphereTests.cpp"),
            Object(Matching, "engine/physics/CollisionWorld.cpp"),
            Object(Matching, "engine/physics/CollisionMath.cpp"),
            Object(Matching, "engine/animation/AnimClip.cpp"),
            Object(Matching, "engine/animation/AnimBlender.cpp"),
            Object(Matching, "engine/animation/AnimControllerEntry.cpp"),
            Object(Matching, "engine/animation/AnimInstance.cpp"),
            Object(Matching, "engine/physics/ZoneCollisionWorld.cpp"),
            Object(Matching, "engine/text/FontCache.cpp"),
            Object(Matching, "engine/system/GameLoop.cpp"),
            Object(Matching, "engine/objects/FxLoader.cpp"),
            Object(Matching, "engine/objects/GameObject.cpp"),
            Object(Matching, "engine/camera/Camera.cpp"),
            Object(Matching, "engine/cutscenes/CutSceneObject.cpp"),
            Object(Matching, "engine/objects/GameObjectSlots.cpp"),
            Object(Matching, "engine/objects/EffectObject.cpp"),
            Object(Matching, "engine/objects/GameObjectHandle.cpp"),
            Object(Matching, "engine/objects/Light.cpp"),
            Object(Matching, "engine/objects/ModelObject.cpp"),
            Object(Matching, "engine/objects/ScriptedObject.cpp"),
            Object(Matching, "engine/objects/Spline.cpp"),
            Object(Matching, "engine/objects/Trigger.cpp"),
            Object(Matching, "engine/input/Gamepad.cpp"),
            Object(Matching, "engine/objects/parts/Module.cpp"),
            Object(Matching, "engine/objects/parts/IAnimate.cpp"),
            Object(Matching, "engine/objects/IHierarchy.cpp"),
            Object(Matching, "engine/objects/parts/IAware.cpp"),
            Object(Matching, "engine/objects/parts/ICollide.cpp"),
            Object(Matching, "engine/objects/parts/IMove.cpp"),
            Object(Matching, "engine/objects/parts/IMoveBiPed.cpp"),
            Object(Matching, "engine/objects/parts/IMoveFrame.cpp"),
            Object(Matching, "engine/objects/parts/IMovePhysics.cpp"),
            Object(Matching, "engine/objects/parts/IMoveSpline.cpp"),
            Object(Matching, "engine/input/InputMask.cpp"),
            Object(Matching, "engine/objects/parts/IRenderPart.cpp"),
            Object(Matching, "engine/objects/parts/IRenderAnimModel.cpp"),
            Object(Matching, "engine/objects/parts/IFx.cpp"),
            Object(Matching, "engine/objects/parts/IPfx.cpp"),
            Object(Matching, "engine/objects/parts/IScript.cpp"),
            Object(Matching, "engine/sound/SoundManager.cpp"),
            Object(Matching, "engine/objects/parts/IThinkPart.cpp"),
            Object(Matching, "engine/camera/CameraMode.cpp"),
            Object(Matching, "engine/camera/BossCameraMode.cpp"),
            Object(Matching, "engine/camera/LookAtCameraMode.cpp"),
            Object(Matching, "engine/camera/FollowCameraMode.cpp"),
            Object(Matching, "engine/camera/FreeCameraMode.cpp"),
            Object(Matching, "engine/camera/DollyCameraMode.cpp"),
            Object(Matching, "engine/camera/SplineCameraMode.cpp"),
            Object(Matching, "engine/camera/ChaseCameraMode.cpp"),
            Object(Matching, "engine/cutscenes/CutScenePlayer.cpp"),
            Object(Matching, "engine/world/World.cpp"),
            Object(Matching, "engine/world/LevelModule.cpp"),
            Object(Matching, "engine/world/ModuleList.cpp"),
            Object(Matching, "engine/world/WaypointGraph.cpp"),
            Object(Matching, "engine/world/NameTable.cpp"),
            Object(Matching, "engine/rendering/RenderSystem.cpp"),
            Object(Matching, "engine/animation/AnimLoader.cpp"),
            Object(Matching, "engine/files/ModelLoader.cpp"),
            Object(Matching, "engine/files/TextureLoader.cpp"),
            Object(Matching, "engine/files/ResourceSet.cpp"),
            Object(Matching, "engine/files/ResourceSystem.cpp"),
            Object(Matching, "engine/scripts/ScriptSystem.cpp"),
            Object(Matching, "engine/scripts/ScriptLoader.cpp"),
            Object(Matching, "engine/text/StringTable.cpp"),
            Object(Matching, "engine/text/StringTableList.cpp"),
            Object(Matching, "engine/world/Zone.cpp"),
            Object(Matching, "engine/input/PadInput.cpp"),
            Object(Matching, "engine/files/MemoryCard.cpp"),
            Object(Matching, "engine/input/GameCubePadSource.cpp"),
            Object(Matching, "engine/rendering/RenderWareStartup.cpp"),
            Object(Matching, "engine/sound/GCSoundSystem.cpp"),
            Object(Matching, "engine/math/FrustumSetup.cpp"),
            Object(Matching, "engine/math/Frustum.cpp"),
            Object(Matching, "engine/math/MatrixUtil.cpp"),
            Object(Matching, "engine/memory/EngineHeap.cpp"),
            Object(Matching, "engine/memory/BlockPool.cpp"),
            Object(Matching, "engine/memory/PoolAllocator.cpp"),
            Object(Matching, "engine/files/Archive.cpp"),
            Object(Matching, "engine/math/PlaneMath.cpp"),
            Object(Matching, "engine/math/Quaternion.cpp"),
            Object(Matching, "engine/files/CodeModule.cpp"),
            Object(Matching, "engine/files/StreamBuffer.cpp"),
            Object(Matching, "engine/files/MemoryStream.cpp"),
            Object(Matching, "engine/files/FileStream.cpp"),
            Object(Matching, "engine/files/ArchiveFile.cpp"),
            Object(Matching, "engine/util/SharedString.cpp"),
            Object(Matching, "engine/util/Clock.cpp"),
            Object(Matching, "engine/math/Vector2f.cpp"),
            Object(Matching, "engine/math/Origin.cpp"),
            Object(Matching, "engine/files/XmlReader.cpp"),
            Object(Matching, "engine/files/XmlDocument.cpp"),
            Object(Matching, "engine/system/EngineSystems.cpp"),
            Object(Matching, "engine/files/DiscFile.cpp"),
            Object(Matching, "engine/files/DiscCache.cpp"),  # only with FASTER_LOADING (link_order_callback)
            Object(Matching, "engine/system/Platform.cpp"),
            Object(Matching, "engine/text/TextRenderer.cpp"),
        ],
    },
    # The game code: split by tools/tu_detect.py like the engine, then corrected by the order of the
    # weak functions and the string pools. Files are named after their first function until their
    # real names are known
    {
        "lib": "Game",
        "mw_version": "GC/2.7",
        "cflags": cflags_engine,
        "progress_category": "game",
        "objects": [
            Object(Matching, "game/effects/FxEffect.cpp"),
            Object(Matching, "game/effects/FxMesh.cpp"),
            Object(Matching, "game/effects/FxP2P.cpp"),
            Object(Matching, "game/effects/ParticleTrail.cpp"),
            Object(Matching, "game/effects/SetParticleTrail.cpp"),
            Object(Matching, "game/animation/ScaleKeyFrames.cpp"),
            Object(Matching, "game/rendering/LightManager.cpp"),
            Object(Matching, "game/rendering/MaterialManager.cpp"),
            Object(Matching, "game/rendering/MaterialTables.cpp"),
            Object(Matching, "game/rendering/RenderWareUtil.cpp"),
            Object(Matching, "game/rendering/GamePlugins.cpp"),
            Object(Matching, "game/rendering/UVAnimKeyFrames.cpp"),
            Object(Matching, "game/system/ResetAndDisc.cpp"),
            Object(Matching, "game/movies/FMVModule.cpp"),
            Object(Matching, "game/movies/HVQM4MoviePlayer.cpp"),
            Object(Matching, "game/movies/MovieFileReader.cpp"),
            Object(Matching, "game/movies/HVQM4PlayerEx.cpp"),
            Object(Matching, "game/system/PoolHeap.cpp"),
            Object(Matching, "game/players/PlayerObject.cpp"),
            Object(Matching, "game/players/Goalie.cpp"),
            Object(Matching, "game/players/GenericPlayer.cpp"),
            Object(Matching, "game/objects/IThink_Line.cpp"),
            Object(Matching, "game/objects/HangingRope.cpp"),
            Object(Matching, "game/objects/TextObject.cpp"),
            Object(Matching, "game/objects/WindFollower.cpp"),
            Object(Matching, "game/objects/Wind.cpp"),
            Object(Matching, "game/players/IThink_Patrol.cpp"),
            Object(Matching, "game/players/IThinkPlayer.cpp"),
            Object(Matching, "game/objects/IThink_ClimbRope.cpp"),
            Object(Matching, "game/objects/RopeClimber.cpp"),
            Object(Matching, "game/system/CookieJar.cpp"),
            Object(Matching, "game/system/SBGame.cpp"),
            Object(Matching, "game/system/Inventory.cpp"),
            Object(Matching, "game/system/SBLevel.cpp"),
            Object(Matching, "game/system/SBLevelModule.cpp"),
            Object(Matching, "game/menus/MenuFSM.cpp"),
            Object(Matching, "game/menus/MemCardFSM.cpp"),
            Object(Matching, "game/system/SBGameScreen.cpp"),
            Object(Matching, "game/system/SaveStreams.cpp"),
            Object(Matching, "game/ui/SBScreenFxModule.cpp"),
            Object(Matching, "game/system/SBScriptLib.cpp"),
            Object(Matching, "game/system/SBZone.cpp"),
            Object(Matching, "game/system/GameMain.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/IThink_Jellyfish.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/Jellyfish.cpp"),
            Object(Matching, "game/objects/IMoveFly.cpp"),
            Object(Matching, "game/objects/MinigameExample.cpp"),
            Object(Matching, "game/objects/IThink_MinigameName.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/IThink_Charge_Player.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/ChargePlayer.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/TPPlayer.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/IThink_TP_Player.cpp"),
            Object(Matching, "game/minigames/downtown/blisteringbarnacles/IThink_BB_Plank.cpp"),
            Object(Matching, "game/minigames/downtown/blisteringbarnacles/BBPlank.cpp"),
            Object(Matching, "game/minigames/downtown/blisteringbarnacles/IThink_BlisteringBarnaclesPlayer.cpp"),
            Object(Matching, "game/minigames/downtown/blisteringbarnacles/BlisteringBarnaclesPlayerObject.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/IThink_Charge_Wig.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/ChargeWig.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/TWKitePlayer.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/IThink_TW_GroundPlayer.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/IThink_TW_KitePlayer.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.cpp"),
            Object(Matching, "game/system/SBGameGroup.cpp"),
            Object(Matching, "game/minigames/krustykrab/flippinout/PMBurgerManager.cpp"),
            Object(Matching, "game/minigames/krustykrab/flippinout/PMPlayer.cpp"),
            Object(Matching, "game/minigames/krustykrab/flippinout/IThink_PM_BurgerManager.cpp"),
            Object(Matching, "game/minigames/krustykrab/flippinout/IThink_PM_Player.cpp"),
            Object(Matching, "game/rendering/Viewport.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/IThink_TW_Manager.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/TWManager.cpp"),
            Object(Matching, "game/util/SplitString.cpp"),
            Object(Matching, "game/minigames/jail/rubblerabble/IThink_RR_Player.cpp"),
            Object(Matching, "game/minigames/jail/rubblerabble/RRPlayer.cpp"),
            Object(Matching, "game/rendering/ModelRender.cpp"),
            Object(Matching, "game/minigames/jail/rubblerabble/IThink_RR_Conveyer.cpp"),
            Object(Matching, "game/minigames/jail/rubblerabble/RRConveyer.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/IThink_MM_Player.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/MMPlayer.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/FSM.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/IThink_TW_WindAnim.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/TWScenery.cpp"),
            Object(Matching, "game/objects/IThink_AnimControl.cpp"),
            Object(Matching, "game/objects/AnimControlObject.cpp"),
            Object(Matching, "game/minigames/chumbucket/surfacetension/STPlayer.cpp"),
            Object(Matching, "game/minigames/chumbucket/surfacetension/IThink_ST_BubbleManager.cpp"),
            Object(Matching, "game/minigames/chumbucket/surfacetension/IThink_ST_Player.cpp"),
            Object(Matching, "game/minigames/chumbucket/surfacetension/STBubbleManager.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/FSClimbingHoldManager.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/FSPlayer.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/FSPlayerConnection.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/IThink_FS_ClimbingHold.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/IThink_FS_ClimbingHoldManager.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/IThink_FS_Player.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/IThink_FS_PlayerConnection.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/FSClimbingHold.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/IThink_GL_Manager.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/GLManager.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/GLPlayer.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/IThink_GL_Line.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/GLLine.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/IThink_GL_Player.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/IThink_MM_Machine.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/MMMachine.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/IThink_GL_Launcher.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/GLLauncher.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/IThink_FF_KitchenHand.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/FFManager.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/FFWaiter.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/FFKitchenHand.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/IThink_FF_Manager.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/IThink_FF_Waiter.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/IThink_MM_Manager.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/MMManager.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/IThink_GL_Stream.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/GLStream.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/GL_ComputerPlayer.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/IThink_FF_Customer.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/FFCustomer.cpp"),
            Object(Matching, "game/rendering/WorldRenderer.cpp"),
            Object(Matching, "game/rendering/RenderPass.cpp"),
            Object(Matching, "game/rendering/MaterialPass.cpp"),
            Object(Matching, "game/rendering/SortedPass.cpp"),
            Object(Matching, "game/rendering/PrimitivePasses.cpp"),
            Object(Matching, "game/system/LevelScreenBase.cpp"),
            Object(Matching, "game/menus/FrontEndScreen.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfish.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/JJManager.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/JJPlayer.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Extractor.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Manager.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/JJExtractor.cpp"),
            Object(Matching, "game/util/Geometry2D.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/RBWinch.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/IThink_RB_Climber.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/IThink_RB_Winch.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/RBClimber.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Whirlpool.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/JJWhirlpool.cpp"),
            Object(Matching, "game/players/IThink_GenericPlayer.cpp"),
            Object(Matching, "game/minigames/sandstadium/rockbottom/RSManager.cpp"),
            Object(Matching, "game/minigames/sandstadium/rockbottom/RSPlayer.cpp"),
            Object(Matching, "game/minigames/sandstadium/rockbottom/IThink_RS_Manager.cpp"),
            Object(Matching, "game/minigames/sandstadium/rockbottom/IThink_RS_Player.cpp"),
            Object(Matching, "game/util/MotionUtil.cpp"),
            Object(Matching, "game/util/ObjectUtil.cpp"),
            Object(Matching, "game/util/OccupantTracker.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/WSLifter.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/WSManager.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/WSPlayer.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/IThink_WS_Lifter.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/IThink_WS_Manager.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/IThink_WS_Player.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/JJBot.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/RBWincher.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/IThink_RB_Wincher.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/RBManager.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/IThink_RB_Manager.cpp"),
            Object(Matching, "game/util/Rotation.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/IPManager.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/IPPlayer.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/IP_PantsAir.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/IP_Bot.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/IThink_IP_Manager.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/IThink_IP_Player.cpp"),
            Object(Matching, "game/camera/FramingCameraMode.cpp"),
            Object(Matching, "game/rendering/PlayerShadow.cpp"),
            Object(Matching, "game/rendering/BlobShadows.cpp"),
            Object(Matching, "game/minigames/boatingschool/pedalofhonor/PHManager.cpp"),
            Object(Matching, "game/minigames/boatingschool/pedalofhonor/PHPlayer.cpp"),
            Object(Matching, "game/minigames/boatingschool/pedalofhonor/IThink_PH_Manager.cpp"),
            Object(Matching, "game/minigames/boatingschool/pedalofhonor/IThink_PH_Player.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/IP_InflateMorph.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/TBObject.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/TBObjectManager.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/TBPlayer.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/IThink_TB_Object.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/IThink_TB_ObjectManager.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/IThink_TB_Player.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/TBTeamManager.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/IThink_TB_TeamManager.cpp"),
            Object(Matching, "game/ui/DisplayLayout.cpp"),
            Object(Matching, "game/ui/DisplayLayoutLib.cpp"),
            Object(Matching, "game/ui/SBDisplayModule.cpp"),
            Object(Matching, "game/ui/SBDisplayModuleLib.cpp"),
            Object(Matching, "game/ui/widgets/Widget.cpp"),
            Object(Matching, "game/ui/widgets/WidgetLib.cpp"),
            Object(Matching, "game/ui/widgets/SliderWidget.cpp"),
            Object(Matching, "game/ui/widgets/TextWidget.cpp"),
            Object(Matching, "game/ui/widgets/TextureWidget.cpp"),
            Object(Matching, "game/ui/SBHUDisplayModule.cpp"),
            Object(Matching, "game/ui/IThinkWorldDisplay.cpp"),
            Object(Matching, "game/ui/WorldDisplay.cpp"),
            Object(Matching, "game/ui/ResourceModule.cpp"),
            Object(Matching, "game/menus/SBLoadingModule.cpp"),
            Object(Matching, "game/menus/SBInGamePauseModule.cpp"),
            Object(Matching, "game/camera/TrackCameraMode.cpp"),
            Object(Matching, "game/camera/CameraTrack.cpp"),
            Object(Matching, "game/minigames/boatingschool/floorit/FICar.cpp"),
            Object(Matching, "game/minigames/boatingschool/floorit/IThink_FI_Car.cpp"),
            Object(Matching, "game/minigames/sandstadium/beatsme/BM_ComputerPlayer.cpp"),
            Object(Matching, "game/minigames/sandstadium/beatsme/BMManager.cpp"),
            Object(Matching, "game/minigames/sandstadium/beatsme/BMPlayer.cpp"),
            Object(Matching, "game/minigames/sandstadium/beatsme/IThink_BM_Manager.cpp"),
            Object(Matching, "game/minigames/sandstadium/beatsme/IThink_BM_Player.cpp"),
            Object(Matching, "game/minigames/boatingschool/floorit/FIManager.cpp"),
            Object(Matching, "game/minigames/boatingschool/floorit/IThink_FI_Manager.cpp"),
            Object(Matching, "game/ui/widgets/ObjectWidget.cpp"),
            Object(Matching, "game/minigames/goolagoon/surfrescgoo/SRPlayer.cpp"),
            Object(Matching, "game/minigames/goolagoon/surfrescgoo/IThink_SR_Player.cpp"),
            Object(Matching, "game/ui/widgets/ToggleWidget.cpp"),
            Object(Matching, "game/minigames/goolagoon/surfrescgoo/SRManager.cpp"),
            Object(Matching, "game/minigames/goolagoon/surfrescgoo/IThink_SR_Manager.cpp"),
            Object(Matching, "game/minigames/tiebreakers/rockpaperscissors/RPSManager.cpp"),
            Object(Matching, "game/minigames/tiebreakers/rockpaperscissors/RPSPlayer.cpp"),
            Object(Matching, "game/minigames/tiebreakers/rockpaperscissors/IThinkRPSManager.cpp"),
            Object(Matching, "game/minigames/tiebreakers/rockpaperscissors/IThinkRPSPlayer.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/BO_ComputerPlayer.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/BOPoliceArm.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/BOJailfish.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/BOWatchlight.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/BOManager.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/BOPlayer.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/BOSpringpad.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/IThink_BO_PoliceArm.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/IThink_BO_Jailfish.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/IThink_BO_Watchlight.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/IThink_BO_Manager.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/IThink_BO_Player.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/IThink_BO_Springpad.cpp"),
            Object(Matching, "game/minigames/bonus/motherofpearl/MOPPlayer.cpp"),
            Object(Matching, "game/minigames/bonus/motherofpearl/IThink_MOP_Player.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishswish/YoinkManager.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishswish/YoinkPlayerObject.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishswish/IThink_Yoink_Manager.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishswish/IThink_YoinkPlayer.cpp"),
            Object(Matching, "game/minigames/bonus/motherofpearl/MOPClamu.cpp"),
            Object(Matching, "game/minigames/bonus/motherofpearl/IThink_MOP_Clamu.cpp"),
            Object(Matching, "game/minigames/sandstadium/jigonthebrig/SDManager.cpp"),
            Object(Matching, "game/minigames/sandstadium/jigonthebrig/SDPlayer.cpp"),
            Object(Matching, "game/minigames/sandstadium/jigonthebrig/IThink_SD_Manager.cpp"),
            Object(Matching, "game/minigames/sandstadium/jigonthebrig/IThink_SD_Player.cpp"),
            Object(Matching, "game/menus/SBTallyModule.cpp"),
            Object(Matching, "game/ui/OverlayLayout.cpp"),
            Object(Matching, "game/ui/widgets/SpinnerWidget.cpp"),
            Object(Matching, "game/ui/widgets/MenuTreeWidget.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/IThink_LSPlayer.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/LSPlayer.cpp"),
            Object(Matching, "game/minigames/tiebreakers/twoup/TUPlayer.cpp"),
            Object(Matching, "game/minigames/tiebreakers/twoup/IThinkTUManager.cpp"),
            Object(Matching, "game/minigames/tiebreakers/twoup/IThinkTUPlayer.cpp"),
            Object(Matching, "game/minigames/tiebreakers/twoup/TUManager.cpp"),
            Object(Matching, "game/ui/widgets/AnimatedTextureWidget.cpp"),
            Object(Matching, "game/ui/widgets/StopWidgetEffect.cpp"),
            Object(Matching, "game/ui/widgets/WidgetFadeEffect.cpp"),
            Object(Matching, "game/ui/widgets/WidgetColorEffect.cpp"),
            Object(Matching, "game/ui/widgets/WidgetMoveEffect.cpp"),
            Object(Matching, "game/ui/widgets/WidgetTurnEffect.cpp"),
            Object(Matching, "game/ui/widgets/WidgetScaleEffect.cpp"),
            Object(Matching, "game/menus/SBLevelSelectModule.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/HLCLine.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/HLCManager.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/HLCPlayer.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/IThinkHLCLine.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/IThink_HLC_Manager.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/IThinkHLCPlayer.cpp"),
            Object(Matching, "game/movies/OpeningMoviesScreen.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/LSManager.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/IThink_LS_Dutchman.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/IThink_LS_Manager.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/LSDutchman.cpp"),
            Object(Matching, "game/menus/SBCharSelectModule.cpp"),
            Object(Matching, "game/menus/SBTitleModule.cpp"),
            Object(Matching, "game/menus/SBFSMDisplayModule.cpp"),
            Object(Matching, "game/minigames/jail/seahorsestampede/SeaHorseStampedeBall.cpp"),
            Object(Matching, "game/minigames/jail/seahorsestampede/SeaHorseStampedePlayer.cpp"),
            Object(Matching, "game/minigames/jail/seahorsestampede/IThink_SeaHorseStampede_Ball.cpp"),
            Object(Matching, "game/minigames/jail/seahorsestampede/IThink_SeaHorseStampede_Player.cpp"),
            Object(Matching, "game/menus/IThink_CreditsManager.cpp"),
            Object(Matching, "game/menus/CreditsManager.cpp"),
            Object(Matching, "game/menus/IThinkBrowserManager.cpp"),
            Object(Matching, "game/menus/BrowserManager.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/LSBot.cpp"),
            Object(Matching, "game/ui/IThinkMiniMap.cpp"),
            Object(Matching, "game/ui/MiniMap.cpp"),
            Object(Matching, "game/menus/ProgressMapManager.cpp"),
            Object(Matching, "game/menus/IThink_ProgressMapManager.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/HLCPlayerPants.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/IThink_HLC_PlayerPants.cpp"),
            Object(Matching, "game/menus/BootScreen.cpp"),
            Object(Matching, "game/menus/SBBootModule.cpp"),
            Object(Matching, "game/movies/SBTrailerModule.cpp"),
            Object(Matching, "game/movies/WidgetFlashEffect.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/IThink_Charge_Turntable.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/ChargeCheckpoint.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/ChargeTurntable.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/IThink_Charge_Checkpoint.cpp"),
            Object(Matching, "game/ui/widgets/WidgetUVEffect.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/ChargeFloorTile.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/IThink_Charge_FloorTile.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/IThink_TP_KingJellyfish.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/TPKingJellyfish.cpp"),
            Object(Matching, "game/menus/FastTitleScreen.cpp"),
            Object(Matching, "game/animation/PackedKeyFrames.cpp"),
            Object(Matching, "game/animation/HalfKeyFrames.cpp"),
        ],
    },
    # GameMonkey Script (Auran, MIT): official 1.0/1.21 sources taken back to the game's version
    {
        "lib": "GameMonkey",
        "mw_version": "GC/2.7",
        "cflags": cflags_gamemonkey,
        "progress_category": "lib",
        "objects": [
            Object(Matching, "GameMonkey/gm/gmByteCodeGen.cpp"),
            Object(Matching, "GameMonkey/gm/gmCodeGen.cpp"),
            Object(Matching, "GameMonkey/gm/gmCodeTree.cpp"),
            Object(Matching, "GameMonkey/gm/gmCrc.cpp"),
            Object(Matching, "GameMonkey/gm/gmFunctionObject.cpp"),
            Object(Matching, "GameMonkey/gm/gmLibHooks.cpp"),
            Object(Matching, "GameMonkey/gm/gmLog.cpp"),
            Object(Matching, "GameMonkey/gm/gmMachine.cpp"),
            Object(Matching, "GameMonkey/gm/gmMachineLib.cpp"),
            Object(Matching, "GameMonkey/gm/gmMemChain.cpp"),
            Object(Matching, "GameMonkey/gm/gmMemFixedSet.cpp"),
            Object(Matching, "GameMonkey/gm/gmOperators.cpp"),
            Object(Matching, "GameMonkey/gm/gmParser.cpp"),
            Object(Matching, "GameMonkey/gm/gmScanner.cpp"),
            Object(Matching, "GameMonkey/gm/gmStreamBuffer.cpp"),
            Object(Matching, "GameMonkey/gm/gmStringObject.cpp"),
            Object(Matching, "GameMonkey/gm/gmTableObject.cpp"),
            Object(Matching, "GameMonkey/gm/gmThread.cpp"),
            Object(Matching, "GameMonkey/gm/gmUserObject.cpp"),
            Object(Matching, "GameMonkey/gm/gmUtil.cpp"),
            Object(Matching, "GameMonkey/gm/gmVariable.cpp"),
            Object(Matching, "GameMonkey/binds/gmCallScript.cpp"),
            Object(Matching, "GameMonkey/binds/gmHelpers.cpp"),
            Object(Matching, "GameMonkey/binds/gmMathLib.cpp"),
            Object(Matching, "GameMonkey/binds/gmStringLib.cpp"),
            Object(Matching, "GameMonkey/binds/gmVector3Lib.cpp"),
            Object(Matching, "GameMonkey/binds/gmArrayLib.cpp"),
        ],
    },
    RenderWareLib(
        "rpdmorph",
        [
            Object(NonMatching, "rwsdk/plugin/dmorph/dmphanim.c"),
            Object(NonMatching, "rwsdk/plugin/dmorph/dmphgeom.c"),
            Object(NonMatching, "rwsdk/plugin/dmorph/dmphintp.c"),
            Object(NonMatching, "rwsdk/plugin/dmorph/rpdmorph.c"),
            Object(NonMatching, "rwsdk/plugin/dmorph/unk_80329534.c"),
        ],
    ),
    RenderWareLib(
        "rphanim",
        [
            Object(NonMatching, "rwsdk/plugin/hanim/stdkey.c"),
            Object(NonMatching, "rwsdk/plugin/hanim/rphanim.c"),
        ],
    ),
    RenderWareLib(
        "rpmatfx",
        [
            Object(NonMatching, "rwsdk/plugin/matfx/rpmatfx.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/gcn/effectPipesGcn.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/gcn/multiTexGcnData.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/gcn/multiTexGcnPipe.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/gcn/multiTexGcn.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/gcn/nbtGen.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/multiTex.c"),
            Object(NonMatching, "rwsdk/plugin/matfx/multiTexEffect.c"),
        ],
    ),
    RenderWareLib(
        "rpmipkl",
        [
            Object(NonMatching, "rwsdk/plugin/mipkl/rpmipkl.c"),
        ],
    ),
    RenderWareLib(
        "rpprtstd",
        [
            Object(NonMatching, "rwsdk/plugin/prtstd/eclass.c"),
            Object(NonMatching, "rwsdk/plugin/prtstd/emitter.c"),
            Object(NonMatching, "rwsdk/plugin/prtstd/pclass.c"),
            Object(NonMatching, "rwsdk/plugin/prtstd/prop.c"),
            Object(NonMatching, "rwsdk/plugin/prtstd/pptank.c"),
            Object(NonMatching, "rwsdk/plugin/prtstd/standard.c"),
            Object(NonMatching, "rwsdk/plugin/prtstd/rpprtstd.c"),
        ],
    ),
    RenderWareLib(
        "rpptank",
        [
            Object(NonMatching, "rwsdk/plugin/ptank/rpptank.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcncallbacks.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcnrender.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_nc_ppm.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_cc_ppm.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_nc_cs_nr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_cc_cs_nr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_nc_pps_nr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_cc_pps_nr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_nc_cs_ppr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_cc_cs_ppr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_nc_pps_ppr.c"),
            Object(NonMatching, "rwsdk/plugin/ptank/gcn/ptankgcn_cc_pps_ppr.c"),
        ],
    ),
    RenderWareLib(
        "rpskinmatfx",
        [
            Object(NonMatching, "rwsdk/plugin/skin2/bsplit.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/rpskin.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skingcn.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skinstream.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/instance/instanceskin.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skinmatrixblend.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skingcnasm.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skinmatfxgcn.c"),
            Object(NonMatching, "rwsdk/plugin/skin2/gcn/skingcnm.c"),
        ],
    ),
    RenderWareLib(
        "rpusrdat",
        [
            Object(NonMatching, "rwsdk/plugin/userdata/release/rpusrdat.c"),
        ],
    ),
    RenderWareLib(
        "rpuvanim",
        [
            Object(NonMatching, "rwsdk/plugin/uvanim/stdkey.c"),
            Object(NonMatching, "rwsdk/plugin/uvanim/linear.c"),
            Object(NonMatching, "rwsdk/plugin/uvanim/param.c"),
            Object(NonMatching, "rwsdk/plugin/uvanim/rpuvanim.c"),
        ],
    ),
    RenderWareLib(
        "rpworld",
        [
            Object(NonMatching, "rwsdk/world/babinwor.c"),
            Object(NonMatching, "rwsdk/world/baclump.c"),
            Object(NonMatching, "rwsdk/world/bageomet.c"),
            Object(NonMatching, "rwsdk/world/balight.c"),
            Object(NonMatching, "rwsdk/world/bamateri.c"),
            Object(NonMatching, "rwsdk/world/bamatlst.c"),
            Object(NonMatching, "rwsdk/world/bamesh.c"),
            Object(NonMatching, "rwsdk/world/bameshop.c"),
            Object(NonMatching, "rwsdk/world/basector.c"),
            Object(NonMatching, "rwsdk/world/baworld.c"),
            Object(NonMatching, "rwsdk/world/baworobj.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/bapipew.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/gcpipe.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/vtxfmt.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/wrldpipe.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/nodeGameCubeAtomicAllInOne.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/nodeGameCubeWorldSectorAllInOne.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/gclights.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/gcmorph.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/native.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/setup.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/geomcond.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/geominst.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/ibuffer.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/instancegeom.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/instanceworld.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/itools.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/vbuffer.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/vtools.c"),
            Object(NonMatching, "rwsdk/world/pipe/p2/gcn/instance/vtxdesc.c"),
        ],
    ),
    RenderWareLib(
        "rt2d",
        [
            Object(NonMatching, "rwsdk/tool/2d/brush.c"),
            Object(NonMatching, "rwsdk/tool/2d/fill.c"),
            Object(NonMatching, "rwsdk/tool/2d/font.c"),
            Object(NonMatching, "rwsdk/tool/2d/gstate.c"),
            Object(NonMatching, "rwsdk/tool/2d/path.c"),
            Object(NonMatching, "rwsdk/tool/2d/stroke.c"),
            Object(NonMatching, "rwsdk/tool/2d/2dstr.c"),
            Object(NonMatching, "rwsdk/tool/2d/object.c"),
            Object(NonMatching, "rwsdk/tool/2d/pickreg.c"),
            Object(NonMatching, "rwsdk/tool/2d/scene.c"),
            Object(NonMatching, "rwsdk/tool/2d/shape.c"),
            Object(NonMatching, "rwsdk/tool/2d/tri.c"),
        ],
    ),
    RenderWareLib(
        "rt2danim",
        [
            Object(NonMatching, "rwsdk/tool/2d/anim/anim.c"),
            Object(NonMatching, "rwsdk/tool/2d/anim/keyframe.c"),
            Object(NonMatching, "rwsdk/tool/2d/anim/props.c"),
            Object(NonMatching, "rwsdk/tool/2d/anim/bucket.c"),
            Object(NonMatching, "rwsdk/tool/2d/anim/strlabel.c"),
            Object(NonMatching, "rwsdk/tool/2d/anim/button.c"),
            Object(NonMatching, "rwsdk/tool/2d/anim/message.c"),
            Object(NonMatching, "rwsdk/tool/2d/anim/maestro.c"),
            Object(NonMatching, "rwsdk/tool/2d/anim/handler.c"),
            Object(NonMatching, "rwsdk/tool/2d/anim/cel.c"),
            Object(NonMatching, "rwsdk/tool/2d/anim/gstate.c"),
        ],
    ),
    RenderWareLib(
        "rtanim",
        [
            Object(NonMatching, "rwsdk/tool/anim/rtanim.c"),
        ],
    ),
    RenderWareLib(
        "rtdict",
        [
            Object(NonMatching, "rwsdk/tool/dict/rtdict.c"),
        ],
    ),
    RenderWareLib(
        "rtpitexd",
        [
            Object(NonMatching, "rwsdk/tool/unk_8037F91C/unk_8037F91C.c"),
        ],
    ),
    RenderWareLib(
        "rwcore",
        [
            Object(NonMatching, "rwsdk/src/plcore/babinary.c"),
            Object(NonMatching, "rwsdk/src/plcore/babinmtx.c"),
            Object(NonMatching, "rwsdk/src/plcore/bacolor.c"),
            Object(NonMatching, "rwsdk/src/plcore/baerr.c"),
            Object(NonMatching, "rwsdk/src/plcore/bafsys.c"),
            Object(NonMatching, "rwsdk/src/plcore/balist.c"),
            Object(NonMatching, "rwsdk/src/plcore/bamatrix.c"),
            Object(NonMatching, "rwsdk/src/plcore/bamemory.c"),
            Object(NonMatching, "rwsdk/src/plcore/baresour.c"),
            Object(NonMatching, "rwsdk/src/plcore/bastream.c"),
            Object(NonMatching, "rwsdk/src/plcore/batkbin.c"),
            Object(NonMatching, "rwsdk/src/plcore/batkreg.c"),
            Object(NonMatching, "rwsdk/src/plcore/bavector.c"),
            Object(NonMatching, "rwsdk/src/plcore/resmem.c"),
            Object(NonMatching, "rwsdk/src/plcore/rwgrp.c"),
            Object(NonMatching, "rwsdk/src/plcore/rwstring.c"),
            Object(NonMatching, "rwsdk/os/gcn/osintf.c"),
            Object(NonMatching, "rwsdk/src/babbox.c"),
            Object(NonMatching, "rwsdk/src/babincam.c"),
            Object(NonMatching, "rwsdk/src/babinfrm.c"),
            Object(NonMatching, "rwsdk/src/babintex.c"),
            Object(NonMatching, "rwsdk/src/bacamera.c"),
            Object(NonMatching, "rwsdk/src/badevice.c"),
            Object(NonMatching, "rwsdk/src/baframe.c"),
            Object(NonMatching, "rwsdk/src/baimage.c"),
            Object(NonMatching, "rwsdk/src/baimras.c"),
            Object(NonMatching, "rwsdk/src/baraster.c"),
            Object(NonMatching, "rwsdk/src/baresamp.c"),
            Object(NonMatching, "rwsdk/src/basync.c"),
            Object(NonMatching, "rwsdk/src/batextur.c"),
            Object(NonMatching, "rwsdk/src/batypehf.c"),
            Object(NonMatching, "rwsdk/driver/common/palquant.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dl2drend.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dlconvrt.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dldevice.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dlraster.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dlrendst.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dlsprite.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dltexdic.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dltextur.c"),
            Object(NonMatching, "rwsdk/driver/gcn/dltoken.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/baim3d.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/bapipe.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2altmdl.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2core.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2define.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2dep.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2heap.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2renderstate.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/p2resort.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/gcn/im3dpipe.c"),
            Object(NonMatching, "rwsdk/src/pipe/p2/gcn/nodeDolphinSubmitNoLight.c"),
        ],
    ),
    RenderWareLib(
        "unk_803367B4",
        [
            Object(NonMatching, "rwsdk/plugin/unk_803367B4/unk_803367B4.c"),
            Object(NonMatching, "rwsdk/plugin/unk_803367B4/unk_80337EF4.c"),
            Object(NonMatching, "rwsdk/plugin/unk_803367B4/unk_80339878.c"),
            Object(NonMatching, "rwsdk/plugin/unk_803367B4/unk_8033A1B8.c"),
            Object(NonMatching, "rwsdk/plugin/unk_803367B4/unk_8033A8C8.c"),
            Object(NonMatching, "rwsdk/plugin/unk_803367B4/unk_8033AEE4.c"),
        ],
    ),
    RenderWareLib(
        "unk_8037D954",
        [
            Object(NonMatching, "rwsdk/tool/unk_8037D954/unk_8037D954.c"),
        ],
    ),
]


# Links the files that belong to one of this branch's changes, if it's on (they aren't in splits.txt)
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    if module_id == 0:  # DOL
        if changes["FASTER_LOADING"]:
            objects = objects + ["engine/files/DiscCache.cpp"]
    return objects


config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("no_rw", "All (excluding RenderWare)"),
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
    ProgressCategory("lib", "Third-Party Libraries"),
    ProgressCategory("rw", "RenderWare"),
]

# Everything but RenderWare also counts in "All (excluding RenderWare)"
for lib in config.libs:
    if lib.get("progress_category") not in (None, "rw"):
        lib["progress_category"] = [lib["progress_category"], "no_rw"]


# Units dtk makes for unsplit code and data: RenderWare's unsplit gaps are RenderWare, the rest
# (the unsplit game code and its data) is game code
def auto_progress_categories(name: str) -> List[str]:
    m = re.match(r"auto_\d+_([0-9A-F]{8})_text$", name)
    if m and 0x80303780 <= int(m.group(1), 16) < 0x80380974:
        return ["rw"]
    return ["game", "no_rw"]


config.auto_progress_categories = auto_progress_categories
config.progress_categories_before_all = ["no_rw"]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
