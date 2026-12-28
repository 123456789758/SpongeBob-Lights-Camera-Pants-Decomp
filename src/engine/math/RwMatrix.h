#ifndef ENGINE_RWMATRIX_H
#define ENGINE_RWMATRIX_H

// The file name is made up (the original's isn't known).
// RenderWare's matrix. RwMatrixTag is RenderWare's own name.

#include "engine/EngineTypes.h"

// What a matrix is known to be: the MATRIX_ flags, in RwMatrixTag::flags and in the engine's own matrix
// types (Transform, BoneMatrix ...). The names are ours.
enum {
    MATRIX_UNIT_AXES = 1,        // the axes have length 1
    MATRIX_ORTHOGONAL_AXES = 2,  // the axes are at right angles
    MATRIX_IDENTITY = 0x20000
};

// The right, up and at axes and the position, each followed by a word (the first holds the MATRIX_ flags)
struct RwMatrixTag {
    /* 0x00 */ RwV3d right;
    /* 0x0C */ unsigned int flags;  // MATRIX_ flags
    /* 0x10 */ RwV3d up;
    /* 0x1C */ unsigned int pad1;
    /* 0x20 */ RwV3d at;
    /* 0x2C */ unsigned int pad2;
    /* 0x30 */ RwV3d pos;
    /* 0x3C */ unsigned int pad3;
};

#endif
