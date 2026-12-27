#ifndef ENGINE_UNK_80042014_H
#define ENGINE_UNK_80042014_H

#include "engine/objects/unk_80021BB0.h"

// An object's render part (unk_80042014.cpp). Placeholder names throughout.

class gmMachine;

// Makes an object's render part (draw is called before it's drawn)
Struct_80042090* fn_80042014(Struct_80021F3C* o, void (*draw)());
// Registers the scripts' functions for render parts
void fn_80042664(gmMachine* a_machine, int a_type);

#endif
