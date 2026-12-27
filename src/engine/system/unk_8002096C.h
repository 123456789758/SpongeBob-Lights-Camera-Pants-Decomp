#ifndef ENGINE_UNK_8002096C_H
#define ENGINE_UNK_8002096C_H

#include "engine/input/unk_8006FB30.h"

class Struct_800B30C4;

// The game's top level (unk_8002096C.cpp): starting the game's systems up and shutting them down,
// a frame, and the screens. Placeholder names throughout.

// The pads (unk_8002096C.cpp)
extern Struct_8006FB30* lbl_804E675C;
// The slot of the screen that's showing
extern int lbl_804E674C;
// The movie screen (unk_800B18E0.h), and a second one that's never set
extern Struct_800B30C4* lbl_804E6760;
extern Struct_800B30C4* lbl_804E6764;

// The screens the game shows (one per slot): lists of systems (unk_800C5BDC.h)
class Struct_800C8D3C;

// Starts the game's systems up (false if they don't), shuts them down, and moves them on a frame
bool fn_8002096C();
void fn_80020D74();
void fn_80020F50(float dt);

// Shows the screen in slot
void fn_800213BC(int slot);
// Puts screen in slot
void fn_800213D0(int slot, Struct_800C8D3C* screen);
// The screen in slot
Struct_800C8D3C* fn_800213F0(int slot);

#endif
