#ifndef ENGINE_UNK_80064270_H
#define ENGINE_UNK_80064270_H

#include "engine/util/unk_8009A140.h"

struct RwTexDictionary;

// The textures' loader and their dictionary (unk_80064270.cpp). Placeholder names throughout.

// The textures' dictionary
RwTexDictionary* fn_80064270();
// Makes the dictionary and registers the textures' loader, and frees the dictionary
void fn_80064330();
void fn_80064388();
// A texture's other name (none if nothing gives them)
Struct_8009A2A8 fn_800643BC(const char* name);

// What gives a texture's other name (0 if nothing does)
extern Struct_8009A2A8 (*lbl_804E67E4)(const char* name);

#endif
