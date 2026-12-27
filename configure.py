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
            Object(Matching, "engine/memory/unk_800056A0.cpp"),
            Object(Matching, "engine/physics/unk_80005780.cpp"),
            Object(Matching, "engine/physics/unk_80007BC8.cpp"),
            Object(Matching, "engine/physics/unk_80008514.cpp"),
            Object(Matching, "engine/physics/unk_80009DAC.cpp"),
            Object(Matching, "engine/physics/unk_8000A0B4.cpp"),
            Object(Matching, "engine/physics/unk_8000A870.cpp"),
            Object(Matching, "engine/physics/unk_8000AB58.cpp"),
            Object(Matching, "engine/physics/unk_8000B398.cpp"),
            Object(Matching, "engine/physics/unk_8000B700.cpp"),
            Object(Matching, "engine/physics/unk_8000B97C.cpp"),
            Object(Matching, "engine/physics/unk_8000BE94.cpp"),
            Object(Matching, "engine/physics/unk_8000C478.cpp"),
            Object(Matching, "engine/physics/unk_80011A9C.cpp"),
            Object(Matching, "engine/physics/unk_800122D4.cpp"),
            Object(Matching, "engine/physics/unk_80013D40.cpp"),
            Object(Matching, "engine/physics/unk_8001B384.cpp"),
            Object(Matching, "engine/animation/unk_8001BDBC.cpp"),
            Object(Matching, "engine/animation/unk_8001BE4C.cpp"),
            Object(Matching, "engine/animation/unk_8001C9D4.cpp"),
            Object(Matching, "engine/animation/unk_8001E37C.cpp"),
            Object(Matching, "engine/physics/unk_8001EBCC.cpp"),
            Object(Matching, "engine/text/unk_80020014.cpp"),
            Object(Matching, "engine/system/unk_8002096C.cpp"),
            Object(Matching, "engine/objects/unk_80021BB0.cpp"),
            Object(Matching, "engine/objects/unk_80021D14.cpp"),
            Object(Matching, "engine/camera/unk_80023FF8.cpp"),
            Object(Matching, "engine/cutscenes/unk_80026928.cpp"),
            Object(Matching, "engine/objects/unk_80026ADC.cpp"),
            Object(Matching, "engine/objects/unk_8002735C.cpp"),
            Object(Matching, "engine/objects/unk_80027440.cpp"),
            Object(Matching, "engine/objects/unk_80027490.cpp"),
            Object(Matching, "engine/objects/unk_8002780C.cpp"),
            Object(Matching, "engine/objects/unk_80027A14.cpp"),
            Object(Matching, "engine/objects/unk_80027BDC.cpp"),
            Object(Matching, "engine/objects/unk_80028C00.cpp"),
            Object(Matching, "engine/input/unk_80029550.cpp"),
            Object(Matching, "engine/objects/parts/unk_8002A6E8.cpp"),
            Object(Matching, "engine/objects/parts/unk_8002A758.cpp"),
            Object(Matching, "engine/objects/unk_8002CED0.cpp"),
            Object(Matching, "engine/objects/parts/unk_8002EB70.cpp"),
            Object(Matching, "engine/objects/parts/unk_800304C4.cpp"),
            Object(Matching, "engine/objects/parts/unk_80031DC8.cpp"),
            Object(Matching, "engine/objects/parts/unk_80033064.cpp"),
            Object(Matching, "engine/objects/parts/unk_8003A04C.cpp"),
            Object(Matching, "engine/objects/parts/unk_8003CB24.cpp"),
            Object(Matching, "engine/objects/parts/unk_8004038C.cpp"),
            Object(Matching, "engine/input/unk_80041FE8.cpp"),
            Object(Matching, "engine/objects/parts/unk_80042014.cpp"),
            Object(Matching, "engine/objects/parts/unk_8004273C.cpp"),
            Object(Matching, "engine/objects/parts/unk_800431AC.cpp"),
            Object(Matching, "engine/objects/parts/unk_80044B78.cpp"),
            Object(Matching, "engine/objects/parts/unk_80046E6C.cpp"),
            Object(Matching, "engine/sound/unk_80047788.cpp"),
            Object(Matching, "engine/objects/parts/unk_8004CD88.cpp"),
            Object(Matching, "engine/camera/unk_8004CF80.cpp"),
            Object(Matching, "engine/camera/unk_8004D874.cpp"),
            Object(Matching, "engine/camera/unk_8004EC24.cpp"),
            Object(Matching, "engine/camera/unk_8004FBA0.cpp"),
            Object(Matching, "engine/camera/unk_80052338.cpp"),
            Object(Matching, "engine/camera/unk_800528B8.cpp"),
            Object(Matching, "engine/camera/unk_800533E0.cpp"),
            Object(Matching, "engine/camera/unk_800541AC.cpp"),
            Object(Matching, "engine/cutscenes/unk_80054EDC.cpp"),
            Object(Matching, "engine/world/unk_8005D11C.cpp"),
            Object(Matching, "engine/world/unk_80061BC0.cpp"),
            Object(Matching, "engine/world/unk_80061FC8.cpp"),
            Object(Matching, "engine/world/unk_80062440.cpp"),
            Object(Matching, "engine/world/unk_800630F4.cpp"),
            Object(Matching, "engine/rendering/unk_800633E8.cpp"),
            Object(Matching, "engine/animation/unk_800636CC.cpp"),
            Object(Matching, "engine/files/unk_80063DE8.cpp"),
            Object(Matching, "engine/files/unk_80064270.cpp"),
            Object(Matching, "engine/files/unk_8006440C.cpp"),
            Object(Matching, "engine/files/unk_80065254.cpp"),
            Object(Matching, "engine/scripts/unk_8006933C.cpp"),
            Object(Matching, "engine/scripts/unk_8006D004.cpp"),
            Object(Matching, "engine/text/unk_8006D244.cpp"),
            Object(Matching, "engine/text/unk_8006DD1C.cpp"),
            Object(Matching, "engine/world/unk_8006E550.cpp"),
            Object(Matching, "engine/input/unk_8006F8C0.cpp"),
            Object(Matching, "engine/files/unk_8006FC10.cpp"),
            Object(Matching, "engine/input/unk_80070790.cpp"),
            Object(Matching, "engine/sound/unk_80071310.cpp"),
            Object(Matching, "engine/sound/unk_8007164C.cpp"),
            Object(Matching, "engine/math/unk_80091848.cpp"),
            Object(Matching, "engine/math/unk_80093398.cpp"),
            Object(Matching, "engine/math/unk_80093884.cpp"),
            Object(Matching, "engine/memory/unk_8009597C.cpp"),
            Object(Matching, "engine/memory/unk_80095A70.cpp"),
            Object(Matching, "engine/memory/unk_80095F54.cpp"),
            Object(Matching, "engine/files/unk_80096234.cpp"),
            Object(Matching, "engine/math/unk_8009674C.cpp"),
            Object(Matching, "engine/math/unk_80096AA4.cpp"),
            Object(Matching, "engine/files/unk_80097604.cpp"),
            Object(Matching, "engine/files/unk_80098734.cpp"),
            Object(Matching, "engine/files/unk_80098CF0.cpp"),
            Object(Matching, "engine/files/unk_80098F50.cpp"),
            Object(Matching, "engine/files/unk_800994B4.cpp"),
            Object(Matching, "engine/util/unk_8009A140.cpp"),
            Object(Matching, "engine/util/unk_8009C08C.cpp"),
            Object(Matching, "engine/math/unk_8009D394.cpp"),
            Object(Matching, "engine/math/unk_8009D3A8.cpp"),
            Object(Matching, "engine/files/unk_8009D3C0.cpp"),
            Object(Matching, "engine/files/unk_8009EA0C.cpp"),
            Object(Matching, "engine/system/unk_800A0260.cpp"),
            Object(Matching, "engine/files/unk_800A02C8.cpp"),
            Object(Matching, "engine/system/unk_800A144C.cpp"),
            Object(Matching, "engine/text/unk_800A14C0.cpp"),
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
            Object(Matching, "game/effects/unk_800A6218.cpp"),
            Object(Matching, "game/effects/unk_800A6384.cpp"),
            Object(Matching, "game/effects/unk_800A6FC4.cpp"),
            Object(Matching, "game/effects/unk_800A900C.cpp"),
            Object(Matching, "game/effects/unk_800A9E04.cpp"),
            Object(Matching, "game/animation/unk_800AA144.cpp"),
            Object(Matching, "game/rendering/unk_800AAD20.cpp"),
            Object(Matching, "game/rendering/unk_800AB6D8.cpp"),
            Object(Matching, "game/rendering/unk_800ACFEC.cpp"),
            Object(Matching, "game/rendering/unk_800AD704.cpp"),
            Object(Matching, "game/rendering/unk_800AEF4C.cpp"),
            Object(Matching, "game/rendering/unk_800B02FC.cpp"),
            Object(Matching, "game/system/unk_800B04CC.cpp"),
            Object(Matching, "game/movies/unk_800B18E0.cpp"),
            Object(Matching, "game/movies/unk_800B1B60.cpp"),
            Object(Matching, "game/movies/unk_800B314C.cpp"),
            Object(Matching, "game/movies/unk_800B3784.cpp"),
            Object(Matching, "game/system/unk_800B4B0C.cpp"),
            Object(Matching, "game/players/unk_800B608C.cpp"),
            Object(Matching, "game/players/unk_800B71D4.cpp"),
            Object(Matching, "game/players/unk_800B73C8.cpp"),
            Object(Matching, "game/objects/unk_800B768C.cpp"),
            Object(Matching, "game/objects/unk_800B81F8.cpp"),
            Object(Matching, "game/objects/unk_800B852C.cpp"),
            Object(Matching, "game/objects/unk_800B962C.cpp"),
            Object(Matching, "game/objects/unk_800BA4D4.cpp"),
            Object(Matching, "game/players/unk_800BCC78.cpp"),
            Object(Matching, "game/players/unk_800BE874.cpp"),
            Object(Matching, "game/objects/unk_800C2C64.cpp"),
            Object(Matching, "game/objects/unk_800C4A4C.cpp"),
            Object(Matching, "game/system/unk_800C5388.cpp"),
            Object(Matching, "game/system/unk_800C5BDC.cpp"),
            Object(Matching, "game/system/unk_800CACC4.cpp"),
            Object(Matching, "game/system/unk_800CB2A0.cpp"),
            Object(Matching, "game/system/unk_800D1A88.cpp"),
            Object(Matching, "game/menus/unk_800D1BE8.cpp"),
            Object(Matching, "game/menus/unk_800D1ED8.cpp"),
            Object(Matching, "game/system/unk_800D3630.cpp"),
            Object(Matching, "game/system/unk_800D4714.cpp"),
            Object(Matching, "game/ui/unk_800D4A20.cpp"),
            Object(Matching, "game/system/unk_800D5EF0.cpp"),
            Object(Matching, "game/system/unk_800DA9D0.cpp"),
            Object(Matching, "game/system/unk_800DAB78.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/unk_800DB18C.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/unk_800DC068.cpp"),
            Object(Matching, "game/objects/unk_800DC2D4.cpp"),
            Object(Matching, "game/objects/unk_800DF2A8.cpp"),
            Object(Matching, "game/objects/unk_800DF3FC.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/unk_800DF5FC.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/unk_800E3840.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/unk_800E39AC.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/unk_800E3B00.cpp"),
            Object(Matching, "game/minigames/downtown/blisteringbarnacles/unk_800E979C.cpp"),
            Object(Matching, "game/minigames/downtown/blisteringbarnacles/unk_800EEFB8.cpp"),
            Object(Matching, "game/minigames/downtown/blisteringbarnacles/unk_800EF124.cpp"),
            Object(Matching, "game/minigames/downtown/blisteringbarnacles/unk_800F4EB0.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/unk_800F5004.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/unk_800F5918.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/unk_800F5B18.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/unk_800F6150.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/unk_800F8B90.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.cpp"),
            Object(Matching, "game/system/unk_800FD4DC.cpp"),
            Object(Matching, "game/minigames/krustykrab/flippinout/unk_80104A9C.cpp"),
            Object(Matching, "game/minigames/krustykrab/flippinout/unk_80104C34.cpp"),
            Object(Matching, "game/minigames/krustykrab/flippinout/unk_80104D88.cpp"),
            Object(Matching, "game/minigames/krustykrab/flippinout/unk_801090C0.cpp"),
            Object(Matching, "game/rendering/unk_8010BC20.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/unk_8011154C.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/unk_8011780C.cpp"),
            Object(Matching, "game/util/unk_80117940.cpp"),
            Object(Matching, "game/minigames/jail/rubblerabble/unk_80117AE0.cpp"),
            Object(Matching, "game/minigames/jail/rubblerabble/unk_8011B588.cpp"),
            Object(Matching, "game/rendering/unk_8011B6DC.cpp"),
            Object(Matching, "game/minigames/jail/rubblerabble/unk_8011BED4.cpp"),
            Object(Matching, "game/minigames/jail/rubblerabble/unk_80120C44.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/unk_80120D98.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/unk_80125664.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/unk_801257B8.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/unk_80126838.cpp"),
            Object(Matching, "game/minigames/bonus/tetheredandweathered/unk_80126AE0.cpp"),
            Object(Matching, "game/objects/unk_80126BF0.cpp"),
            Object(Matching, "game/objects/unk_80127590.cpp"),
            Object(Matching, "game/minigames/chumbucket/surfacetension/unk_8012773C.cpp"),
            Object(Matching, "game/minigames/chumbucket/surfacetension/unk_80127890.cpp"),
            Object(Matching, "game/minigames/chumbucket/surfacetension/unk_8012F5DC.cpp"),
            Object(Matching, "game/minigames/chumbucket/surfacetension/unk_80138BB8.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/unk_80138D50.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/unk_8013A068.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/unk_8013A2E0.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/unk_8013A62C.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/unk_8013B6E4.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/unk_8013B844.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/unk_80143C28.cpp"),
            Object(Matching, "game/minigames/downtown/flinginandswingin/unk_8014A890.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_8014AAD8.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_8014DA88.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_8014DBDC.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_8014DEFC.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_8015053C.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_801506B8.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/unk_8015B4D4.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/unk_8015C41C.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_8015C524.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_8015CA78.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/unk_8015CD60.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/unk_80161B84.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/unk_80161D1C.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/unk_80161E70.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/unk_80161FC4.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/unk_80165F14.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/unk_8016A718.cpp"),
            Object(Matching, "game/minigames/chumbucket/machinemeltdown/unk_8016B314.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_8016B468.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_8016CE00.cpp"),
            Object(Matching, "game/minigames/boatingschool/gooladiators/unk_8016D018.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/unk_80172180.cpp"),
            Object(Matching, "game/minigames/krustykrab/orderup/unk_80175A30.cpp"),
            Object(Matching, "game/rendering/unk_80175B84.cpp"),
            Object(Matching, "game/rendering/unk_801771DC.cpp"),
            Object(Matching, "game/rendering/unk_80177750.cpp"),
            Object(Matching, "game/rendering/unk_80177E44.cpp"),
            Object(Matching, "game/rendering/unk_801786C8.cpp"),
            Object(Matching, "game/system/unk_8017990C.cpp"),
            Object(Matching, "game/menus/unk_80179FA4.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017B4CC.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BA64.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BBC0.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017C9DC.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018507C.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018C3A0.cpp"),
            Object(Matching, "game/util/unk_8018CA60.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/unk_8018D284.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/unk_8018D6C4.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/unk_8019023C.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/unk_80190D20.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_80190E74.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_801935E8.cpp"),
            Object(Matching, "game/players/unk_80193844.cpp"),
            Object(Matching, "game/minigames/sandstadium/rockbottom/unk_80195774.cpp"),
            Object(Matching, "game/minigames/sandstadium/rockbottom/unk_801958F8.cpp"),
            Object(Matching, "game/minigames/sandstadium/rockbottom/unk_80195A7C.cpp"),
            Object(Matching, "game/minigames/sandstadium/rockbottom/unk_80198F7C.cpp"),
            Object(Matching, "game/util/unk_8019B028.cpp"),
            Object(Matching, "game/util/unk_8019C608.cpp"),
            Object(Matching, "game/util/unk_8019D108.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/unk_8019D4A4.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/unk_8019D5F8.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/unk_8019D790.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/unk_8019D8E4.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/unk_801A23D0.cpp"),
            Object(Matching, "game/minigames/goolagoon/weightandsea/unk_801A5D60.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishjamboree/unk_801AB774.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/unk_801B2488.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/unk_801B25DC.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/unk_801B54B8.cpp"),
            Object(Matching, "game/minigames/downtown/ropeburn/unk_801B560C.cpp"),
            Object(Matching, "game/util/unk_801B81FC.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/unk_801B88D0.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/unk_801B8A2C.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/unk_801B9994.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/unk_801B9DD4.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/unk_801BCAB8.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/unk_801C0A78.cpp"),
            Object(Matching, "game/camera/unk_801CDD44.cpp"),
            Object(Matching, "game/rendering/unk_801CED34.cpp"),
            Object(Matching, "game/rendering/unk_801CFC2C.cpp"),
            Object(Matching, "game/minigames/boatingschool/pedalofhonor/unk_801D1B5C.cpp"),
            Object(Matching, "game/minigames/boatingschool/pedalofhonor/unk_801D1CF4.cpp"),
            Object(Matching, "game/minigames/boatingschool/pedalofhonor/unk_801D1E48.cpp"),
            Object(Matching, "game/minigames/boatingschool/pedalofhonor/unk_801D2C88.cpp"),
            Object(Matching, "game/minigames/goolagoon/inflatablepants/unk_801D7720.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/unk_801D7978.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/unk_801D7BC4.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/unk_801D8218.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/unk_801D8428.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/unk_801DC55C.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/unk_801DDCD0.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/unk_801DFD70.cpp"),
            Object(Matching, "game/minigames/krustykrab/thebouncers/unk_801DFF1C.cpp"),
            Object(Matching, "game/ui/unk_801E1008.cpp"),
            Object(Matching, "game/ui/unk_801E2EF4.cpp"),
            Object(Matching, "game/ui/unk_801E47AC.cpp"),
            Object(Matching, "game/ui/unk_801E5EB4.cpp"),
            Object(Matching, "game/ui/widgets/unk_801E8300.cpp"),
            Object(Matching, "game/ui/widgets/unk_801EB138.cpp"),
            Object(Matching, "game/ui/widgets/unk_801F2C78.cpp"),
            Object(Matching, "game/ui/widgets/unk_801F377C.cpp"),
            Object(Matching, "game/ui/widgets/unk_801F4F98.cpp"),
            Object(Matching, "game/ui/unk_801F65A4.cpp"),
            Object(Matching, "game/ui/unk_801F7948.cpp"),
            Object(Matching, "game/ui/unk_801F85F0.cpp"),
            Object(Matching, "game/ui/unk_801F8A00.cpp"),
            Object(Matching, "game/menus/unk_801F8B5C.cpp"),
            Object(Matching, "game/menus/unk_801FD298.cpp"),
            Object(Matching, "game/camera/unk_801FF988.cpp"),
            Object(Matching, "game/camera/unk_80200FD0.cpp"),
            Object(Matching, "game/minigames/boatingschool/floorit/unk_80201508.cpp"),
            Object(Matching, "game/minigames/boatingschool/floorit/unk_80201614.cpp"),
            Object(Matching, "game/minigames/sandstadium/beatsme/unk_80207C28.cpp"),
            Object(Matching, "game/minigames/sandstadium/beatsme/unk_80208D18.cpp"),
            Object(Matching, "game/minigames/sandstadium/beatsme/unk_80209A88.cpp"),
            Object(Matching, "game/minigames/sandstadium/beatsme/unk_80209CBC.cpp"),
            Object(Matching, "game/minigames/sandstadium/beatsme/unk_8020DAE8.cpp"),
            Object(Matching, "game/minigames/boatingschool/floorit/unk_802101E0.cpp"),
            Object(Matching, "game/minigames/boatingschool/floorit/unk_80210378.cpp"),
            Object(Matching, "game/ui/widgets/unk_80212DD4.cpp"),
            Object(Matching, "game/minigames/goolagoon/surfrescgoo/unk_802137A4.cpp"),
            Object(Matching, "game/minigames/goolagoon/surfrescgoo/unk_802138F8.cpp"),
            Object(Matching, "game/minigames/goolagoon/surfrescgoo/unk_8021877C.cpp"),
            Object(Matching, "game/minigames/goolagoon/surfrescgoo/unk_80218B80.cpp"),
            Object(Matching, "game/minigames/goolagoon/surfrescgoo/unk_80218D18.cpp"),
            Object(Matching, "game/minigames/tiebreakers/rockpaperscissors/unk_8021AC88.cpp"),
            Object(Matching, "game/minigames/tiebreakers/rockpaperscissors/unk_8021ADE4.cpp"),
            Object(Matching, "game/minigames/tiebreakers/rockpaperscissors/unk_8021AF54.cpp"),
            Object(Matching, "game/minigames/tiebreakers/rockpaperscissors/unk_8021E170.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_8021F854.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_802256E0.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_8022586C.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_80225A94.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_80225C48.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_802263E0.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_80226574.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_802267DC.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_8022A220.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_8022FDDC.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_802350B4.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_802384A8.cpp"),
            Object(Matching, "game/minigames/jail/breakinout/unk_8024256C.cpp"),
            Object(Matching, "game/minigames/bonus/motherofpearl/unk_80243F34.cpp"),
            Object(Matching, "game/minigames/bonus/motherofpearl/unk_80244088.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishswish/unk_80248828.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishswish/unk_802489C0.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishswish/unk_80248AE4.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/jellyfishswish/unk_8024A39C.cpp"),
            Object(Matching, "game/minigames/bonus/motherofpearl/unk_8024E2E4.cpp"),
            Object(Matching, "game/minigames/bonus/motherofpearl/unk_8024E434.cpp"),
            Object(Matching, "game/minigames/sandstadium/jigonthebrig/unk_80253858.cpp"),
            Object(Matching, "game/minigames/sandstadium/jigonthebrig/unk_802539AC.cpp"),
            Object(Matching, "game/minigames/sandstadium/jigonthebrig/unk_80253B00.cpp"),
            Object(Matching, "game/minigames/sandstadium/jigonthebrig/unk_802578C4.cpp"),
            Object(Matching, "game/menus/unk_8025A154.cpp"),
            Object(Matching, "game/ui/unk_80260A60.cpp"),
            Object(Matching, "game/ui/widgets/unk_80262414.cpp"),
            Object(Matching, "game/ui/widgets/unk_80262F40.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/unk_80263950.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/unk_802695B0.cpp"),
            Object(Matching, "game/minigames/tiebreakers/twoup/unk_80269F9C.cpp"),
            Object(Matching, "game/minigames/tiebreakers/twoup/unk_8026A104.cpp"),
            Object(Matching, "game/minigames/tiebreakers/twoup/unk_8026C7D4.cpp"),
            Object(Matching, "game/minigames/tiebreakers/twoup/unk_8026DA14.cpp"),
            Object(Matching, "game/ui/widgets/unk_8026DB58.cpp"),
            Object(Matching, "game/ui/widgets/unk_8026E824.cpp"),
            Object(Matching, "game/ui/widgets/unk_8026E87C.cpp"),
            Object(Matching, "game/ui/widgets/unk_8026E97C.cpp"),
            Object(Matching, "game/ui/widgets/unk_8026EAA4.cpp"),
            Object(Matching, "game/ui/widgets/unk_8026EC58.cpp"),
            Object(Matching, "game/ui/widgets/unk_8026F2A0.cpp"),
            Object(Matching, "game/menus/unk_8026FD28.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/unk_802765C8.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/unk_802769A0.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/unk_80276CE4.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/unk_80276FC0.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/unk_8028010C.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/unk_802840BC.cpp"),
            Object(Matching, "game/movies/unk_8028AE88.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/unk_8028B908.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/unk_8028BA9C.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/unk_8028FAF4.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/unk_802938FC.cpp"),
            Object(Matching, "game/menus/unk_80293A48.cpp"),
            Object(Matching, "game/menus/unk_80298B14.cpp"),
            Object(Matching, "game/menus/unk_802991A4.cpp"),
            Object(Matching, "game/minigames/jail/seahorsestampede/unk_8029A528.cpp"),
            Object(Matching, "game/minigames/jail/seahorsestampede/unk_8029A67C.cpp"),
            Object(Matching, "game/minigames/jail/seahorsestampede/unk_8029A7D0.cpp"),
            Object(Matching, "game/minigames/jail/seahorsestampede/unk_802A07D8.cpp"),
            Object(Matching, "game/menus/unk_802A6B50.cpp"),
            Object(Matching, "game/menus/unk_802A6E24.cpp"),
            Object(Matching, "game/menus/unk_802A6F78.cpp"),
            Object(Matching, "game/menus/unk_802AA500.cpp"),
            Object(Matching, "game/minigames/bonus/lootscootin/unk_802AA654.cpp"),
            Object(Matching, "game/ui/unk_802AE2AC.cpp"),
            Object(Matching, "game/ui/unk_802B08FC.cpp"),
            Object(Matching, "game/menus/unk_802B0A50.cpp"),
            Object(Matching, "game/menus/unk_802B0BE8.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/unk_802B4030.cpp"),
            Object(Matching, "game/minigames/bonus/hooklineandcheddar/unk_802B41DC.cpp"),
            Object(Matching, "game/menus/unk_802B4950.cpp"),
            Object(Matching, "game/menus/unk_802B4E70.cpp"),
            Object(Matching, "game/movies/unk_802B5620.cpp"),
            Object(Matching, "game/movies/unk_802B5EFC.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/unk_802B603C.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/unk_802B6858.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/unk_802B69A8.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/unk_802B6AFC.cpp"),
            Object(Matching, "game/ui/widgets/unk_802B7504.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/unk_802B78E8.cpp"),
            Object(Matching, "game/minigames/chumbucket/charge/unk_802B7A3C.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/unk_802B8354.cpp"),
            Object(Matching, "game/minigames/jellyfishfields/thetidepiper/unk_802B9E6C.cpp"),
            Object(Matching, "game/menus/unk_802BA06C.cpp"),
            Object(Matching, "game/animation/unk_802BA79C.cpp"),
            Object(Matching, "game/animation/unk_802BC1DC.cpp"),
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


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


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
