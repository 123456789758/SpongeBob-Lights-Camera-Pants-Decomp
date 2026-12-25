#ifndef ENGINE_UNK_80020014_H
#define ENGINE_UNK_80020014_H

#include "engine/unk_types.h"
#include "engine/sound/unk_8007490C.h"
#include "engine/math/unk_80093398.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/files/unk_800706E0.h"

class Struct_80029550;
class Struct_800B30C4;
struct RwCamera;

// The game's top level (unk_80020014.cpp): the fonts, starting the game's systems up and shutting
// them down, a frame, and the screens. Placeholder names throughout.

// The pads (unk_80020014.cpp)
extern Struct_8006FB30* lbl_804E675C;
// The slot of the screen that's showing
extern int lbl_804E674C;
// The movie screen (unk_800B04CC.h), and a second one that's never set
extern Struct_800B30C4* lbl_804E6760;
extern Struct_800B30C4* lbl_804E6764;

// The screens the game shows (one per slot): lists of systems (unk_800C5BDC.h)
class Struct_800C8D3C;

// The font cache: empties it, lets go of every font held, frees it, lets go of a font, starts one
// loading into it, and waits for those
void fn_80020014();
void fn_80020030();
void fn_800200B0();
void fn_800200FC(const char* name);
void fn_8002018C(const char* name);
void fn_80020288();
// Loads the font with the given name (false if it can't)
bool fn_80020510(const char* name);
// Lets go of the font with the given name
bool fn_8002084C(const char* name);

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
