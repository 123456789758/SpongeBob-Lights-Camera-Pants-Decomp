#ifndef GAME_HALFLENGTHSCRIPTS_H
#define GAME_HALFLENGTHSCRIPTS_H

// The file name and the names are made up.
// HALF_LENGTH_MINIGAMES. A mini-game's time limit, and when things happen during it, are numbers in
// its scripts, which aren't part of this repository: they're changed in the compiled script before
// the script machine loads it. The points a role in story mode needs are halved in SBGameGroup.cpp.
// Only ScriptLoader.cpp includes this.

#include <string.h>
#include <extras.h>
#include "engine/macros.h"
#include "gmByteCode.h"

struct ScriptTime {
    const char* m_script;
    int m_time;     // a number in it, in seconds or milliseconds (matched as a float too)
    int m_newTime;  // what it becomes, everywhere in that script
    // if set, only where it follows the reading of this member (the number can mean other things too)
    const char* m_member;
};

// A script's entries are together. Mini-games without a time limit aren't listed, except for two whose
// HUD scripts set a time nothing uses.
static const ScriptTime s_halfLengthTimes[] = {
    // Flippin' Out
    {"scr_0001_scene.gm", 180000, 90000},
    {"scr_0001_hud.gm", 180000, 90000},
    // Machine Meltdown
    {"scr_0002_hudmanager.gm", 180000, 90000},
    // Mother of Pearl
    {"scr_0003_scene.gm", 180000, 90000},
    {"scr_0003_hudmanager.gm", 180000, 90000},
    // Charge!
    {"scr_0004_manager.gm", 60, 30},  // power surges
    {"scr_0004_manager.gm", 135, 67},
    {"scr_0004_hudmanager.gm", 180000, 90000},
    // Rope Burn
    {"scr_0006_batterymanager.gm", 16, 8},  // the belts' speed-ups
    {"scr_0006_batterymanager.gm", 61, 30},  // and their sounds
    {"scr_0006_hudmanager.gm", 180, 90},
    // Tethered & Weathered
    {"scr_0008_scene.gm", 83, 38},  // half-time
    {"scr_0008_hud.gm", 180, 90},
    // Flingin' & Swingin'
    {"scr_0010_hudmanager.gm", 240000, 120000},
    // Breakin' Out
    {"scr_0012_scene.gm", 180000, 90000},
    {"scr_0012_hudmanager.gm", 180000, 90000},
    // The Tide Piper
    {"scr_0015_scene.gm", 35, 17},  // the King's visits: the wait before each, and how long he stays
    {"scr_0015_scene.gm", 45, 22},
    {"scr_0015_scene.gm", 30, 15},
    {"scr_0015_hudmanager.gm", 180000, 90000},
    // Surface Tension
    {"scr_0017_hud.gm", 180000, 90000},
    {"scr_0017_bubblemanager.gm", 35000, 17500},  // the bubble events
    {"scr_0017_bubblemanager.gm", 75000, 37500},
    {"scr_0017_bubblemanager.gm", 120000, 60000},
    {"scr_0017_bubblemanager.gm", 155000, 77500},
    // Order Up
    {"scr_0018_scene.gm", 91, 46},  // half-time
    {"scr_0018_hudmanager.gm", 180000, 90000},
    // Jellyfish Jamboree
    {"scr_0019_hudmanager.gm", 180000, 90000},
    // Surf Resc-Goo
    {"scr_0026_manager.gm", 65, 32},  // whirlpools
    {"scr_0026_manager.gm", 15, 7},
    {"scr_0026_hudmanager.gm", 180000, 90000},
    // Goo-ladiators: more bumpers come while more than this is left, so without these two the game
    // would end as soon as it starts
    {"scr_0027_scene.gm", 120, 60},
    {"scr_0027_scene.gm", 60, 30},
    {"scr_0027_hudmanager.gm", 180000, 90000},
    // Floor It (no time limit, unused)
    {"scr_0028_hudmanager.gm", 180000, 90000},
    // Pedal of Honor
    {"scr_0032_hudmanager.gm", 180, 90},
    // Weight & Sea
    {"scr_0035_hudmanager.gm", 180000, 90000},
    // Beats Me (no time limit, unused)
    {"scr_0036_hud.gm", 180000, 90000},
    // Rubble Rabble
    {"scr_0042_scene.gm", 180000, 90000},
    {"scr_0042_hudmanager.gm", 180000, 90000},
    // The Bouncers
    {"scr_0043_scene.gm", 59, 29},  // the rounds
    {"scr_0043_scene.gm", 60, 30},
    {"scr_0043_scene.gm", 61, 31},
    {"scr_0043_hudmanager.gm", 240000, 120000},
    // Jellyfish Swish
    {"scr_0044_scene.gm", 60, 30},  // frenzies
    {"scr_0044_hudmanager.gm", 180000, 90000},
    // Seahorse Stampede (each half)
    {"scr_0045_hudmanager.gm", 90000, 45000},
    // Loot Scootin'
    {"scr_0046_hudmanager.gm", 180000, 90000},
    {"scr_0046_dutchman.gm", 20, 10},  // the Dutchman's attacks
    {"scr_0046_dutchman.gm", 50, 20},
    // Hook, Line & Cheddar
    {"scr_0097_scene.gm", 44, 14},  // the waits: there's no timer until the last 10 seconds
    {"scr_0097_scene.gm", 60, 30},
    {"scr_0097_scene.gm", 40, 10},
    {"scr_0097_hudmanager.gm", 180000, 90000},  // and the mini-map's bar
    // The hookings the medals need are only looked at when the count is exactly this
    {"scr_0097_player.gm", 10, 5, "m_awardHookings"},
    {"scr_0097_player.gm", 15, 8, "m_awardHookings"},
};

// The compiled script's layout (gmLibHooks.cpp keeps its declarations to itself)
struct ScriptLibHeader {
    unsigned int m_magic;
    unsigned int m_flags;  // 1: with debug information
    unsigned int m_stringsOffset;
    unsigned int m_sourceOffset;
    unsigned int m_functionsOffset;
};

struct ScriptLibFunction {
    unsigned int m_magic;
    unsigned int m_id;
    unsigned int m_flags;
    unsigned int m_numParams;
    unsigned int m_numLocals;
    unsigned int m_maxStackSize;
    unsigned int m_byteCodeLength;
};

// Words in a compiled script aren't all aligned
static inline unsigned int ReadScriptWord(const unsigned char* a_at) {
    unsigned int word;
    memcpy(&word, a_at, sizeof(word));
    return word;
}

// Changes the number pushed by an instruction if it's one of a_times. a_member is the member the
// instruction before it read (NULL if it didn't read one).
static void ChangeScriptNumber(unsigned char* a_number, bool a_isFloat, const ScriptTime* a_times, int a_count,
                               const char* a_member) {
    for (int i = 0; i < a_count; i++) {
        if (a_times[i].m_member != 0 && (a_member == 0 || strcmp(a_member, a_times[i].m_member) != 0)) {
            continue;
        }
        if (a_isFloat) {
            float number;
            memcpy(&number, a_number, sizeof(number));
            if (number == a_times[i].m_time) {
                number = a_times[i].m_newTime;
                memcpy(a_number, &number, sizeof(number));
                return;
            }
        } else if (static_cast<int>(ReadScriptWord(a_number)) == a_times[i].m_time) {
            memcpy(a_number, &a_times[i].m_newTime, sizeof(a_times[i].m_newTime));
            return;
        }
    }
}

// Changes the times in a compiled script, if it's one of the listed ones
static void HalveScriptTimes(const char* a_name, void* a_library) {
    const ScriptTime* times = 0;
    int count = 0;
    for (int i = 0; i < ARRAY_SIZE(s_halfLengthTimes); i++) {
        if (stricmp(s_halfLengthTimes[i].m_script, a_name) == 0) {
            if (count == 0) {
                times = &s_halfLengthTimes[i];
            }
            count++;
        }
    }
    if (count == 0) {
        return;
    }
    unsigned char* library = static_cast<unsigned char*>(a_library);
    ScriptLibHeader header;
    memcpy(&header, library, sizeof(header));
    unsigned char* at = library + header.m_functionsOffset;
    unsigned int numFunctions = ReadScriptWord(at);
    at += sizeof(numFunctions);
    for (unsigned int i = 0; i < numFunctions; i++) {
        ScriptLibFunction function;
        memcpy(&function, at, sizeof(function));
        at += sizeof(function);
        unsigned char* end = at + function.m_byteCodeLength;
        const char* member = 0;
        while (at < end) {
            unsigned int opcode = ReadScriptWord(at);
            at += sizeof(opcode);
            const char* read = member;
            member = 0;
            if (opcode == BC_GETDOT) {
                // The operand is the name's place in the string table, which starts with its size
                member = reinterpret_cast<const char*>(library + header.m_stringsOffset + sizeof(unsigned int) +
                                                       ReadScriptWord(at));
            }
            // skip the operand of those that have one (all are 4 bytes)
            switch (opcode) {
            case BC_PUSHINT:
            case BC_PUSHFP:
                ChangeScriptNumber(at, opcode == BC_PUSHFP, times, count, read);
                at += 4;
                break;
            case BC_BRA:
            case BC_BRZ:
            case BC_BRNZ:
            case BC_BRZK:
            case BC_BRNZK:
            case BC_FOREACH:
            case BC_CALL:
            case BC_GETLOCAL:
            case BC_SETLOCAL:
            case BC_GETDOT:
            case BC_SETDOT:
            case BC_GETTHIS:
            case BC_SETTHIS:
            case BC_GETGLOBAL:
            case BC_SETGLOBAL:
            case BC_PUSHSTR:
            case BC_PUSHFN:
                at += 4;
                break;
            }
        }
        if (header.m_flags & 1) {
            // the function's name, then the line numbers and the names of parameters and locals
            at += sizeof(unsigned int);
            unsigned int numLines = ReadScriptWord(at);
            at += sizeof(numLines) + numLines * (2 * sizeof(unsigned int));
            at += (function.m_numParams + function.m_numLocals) * sizeof(unsigned int);
        }
    }
}

#endif
