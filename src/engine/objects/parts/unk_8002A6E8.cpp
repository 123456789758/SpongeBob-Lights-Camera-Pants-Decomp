// The file name is made up (the original's isn't known).
// Only the inline functions of the game's systems (unk_8002A6E8.h) and of the lists of them
// (unk_80061FC8.h) are left of this file in the game.
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/world/unk_80061FC8.h"

// This function isn't in the game. The original has copies of the inline functions here, so
// something in this file that the linker stripped used them. What that was is unknown: the name, the
// arguments and the body are all a guess
static void dummy(Struct_80061FC8* systems, Struct_8002A6E8* system) {
    systems->fn_8002A754();
    delete system;
}
