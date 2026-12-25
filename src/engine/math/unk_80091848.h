#ifndef ENGINE_UNK_80091848_H
#define ENGINE_UNK_80091848_H

#include "engine/math/unk_80093398.h"

// Blends color a towards b by t into out
void fn_80091848(Struct_8000E068* out, const Struct_8000E068* a, const Struct_8000E068* b, float t);

// The CRC-32 of a string, and of size bytes of data
unsigned int fn_80091984(const char* name);
unsigned int fn_800919C0(const void* data, unsigned int size);

#endif
