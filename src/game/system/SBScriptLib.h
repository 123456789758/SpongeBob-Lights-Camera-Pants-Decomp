#ifndef GAME_SBSCRIPTLIB_H
#define GAME_SBSCRIPTLIB_H

#include "gmMachine.h"

// The file name is made up (the original's isn't known).
// The SB script functions (SBScriptLib.cpp). The names are made up; unknown things keep their
// address names.

class gmUserObject;

// Where the front end starts (SBGame.cpp), and the script functions' pad mask
extern int g_frontEndEntryPoint;
extern int g_scriptPadMask;

bool SetScriptPadMask();

// Registers every library of script functions
void BindSBLib(gmMachine* a_machine);

#endif
