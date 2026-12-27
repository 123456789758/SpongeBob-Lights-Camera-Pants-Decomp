// The file name is made up (the original's isn't known).
// Pushing and popping the masks that say which pads can be read (the pads' base, Struct_8006FB30).
// The names are made up.
#include "engine/input/unk_8006FB30.h"

// 0x80041FE8
void Struct_8006FB30::fn_80041FE8(unsigned int mask) {
    unk8[unk4++] = mask;
}

// 0x80042004
void Struct_8006FB30::fn_80042004(unsigned int mask) {
    unk4--;
}
