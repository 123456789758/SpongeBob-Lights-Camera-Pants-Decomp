#ifndef GAME_UNK_800D5EF0_H
#define GAME_UNK_800D5EF0_H

#include "gmMachine.h"

// The scripts' functions for the game's settings, pads, profiles, unlocks and menus
// (unk_800D5EF0.cpp). Placeholder names throughout.

class gmUserObject;

// The pad buttons' mask the scripts read the pads with, and the front end's entry point
extern int lbl_804E69B8;
extern int lbl_804E69E8;

// The scripts' functions (registered in unk_800D5EF0.cpp)
extern gmFunctionEntry lbl_8039AD14[];

// Sets the pad mask the scripts' functions read with
bool fn_800D5EF0();

// Registers every library of scripts' functions
void fn_800DA6FC(gmMachine* a_machine);

#endif
