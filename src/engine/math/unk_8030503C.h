#ifndef ENGINE_UNK_8030503C_H
#define ENGINE_UNK_8030503C_H

#include "engine/unk_types.h"

// RenderWare's matrix: its right, up and at axes and its position, each followed by a word (the
// first holds its flags).

struct RwMatrixTag {
    /* 0x00 */ RwV3d right;
    /* 0x0C */ unsigned int flags;
    /* 0x10 */ RwV3d up;
    /* 0x1C */ unsigned int pad1;
    /* 0x20 */ RwV3d at;
    /* 0x2C */ unsigned int pad2;
    /* 0x30 */ RwV3d pos;
    /* 0x3C */ unsigned int pad3;
};

#endif
