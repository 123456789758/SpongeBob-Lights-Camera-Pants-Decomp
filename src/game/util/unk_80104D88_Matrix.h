#ifndef GAME_UNK_80104D88_Matrix_H
#define GAME_UNK_80104D88_Matrix_H

#include "engine/objects/unk_80021BB0.h"

// The game's matrix: RenderWare's one as a class, with the ways of setting it. It's named after the
// bench's part (unk_80104D88.cpp); many units use it.

// A matrix (or a copy of the renderer's)
struct Struct_80104D88_Matrix {
    Struct_80104D88_Matrix() { unk0.flags = 0; }
    // One that scales by s
    Struct_80104D88_Matrix(float s) {
        fn_set(s, 0.0f, 0.0f, 0.0f, 0.0f, s, 0.0f, 0.0f, 0.0f, 0.0f, s, 0.0f);
        fn_setFlags(0);
    }
    Struct_80104D88_Matrix(const RwMatrixTag& m) {
        unk0.right.x = m.right.x;
        unk0.right.y = m.right.y;
        unk0.right.z = m.right.z;
        unk0.flags = m.flags;
        unk0.up.x = m.up.x;
        unk0.up.y = m.up.y;
        unk0.up.z = m.up.z;
        unk0.pad1 = m.pad1;
        unk0.at.x = m.at.x;
        unk0.at.y = m.at.y;
        unk0.at.z = m.at.z;
        unk0.pad2 = m.pad2;
        unk0.pos.x = m.pos.x;
        unk0.pos.y = m.pos.y;
        unk0.pos.z = m.pos.z;
        unk0.pad3 = m.pad3;
    }

    // Sets it: the x of each row, then the y, then the z
    void fn_set(float rx, float ux, float ax, float px, float ry, float uy, float ay, float py, float rz, float uz,
                float az, float pz) {
        unk0.right.x = rx;
        unk0.up.x = ux;
        unk0.at.x = ax;
        unk0.pos.x = px;
        unk0.right.y = ry;
        unk0.up.y = uy;
        unk0.at.y = ay;
        unk0.pos.y = py;
        unk0.right.z = rz;
        unk0.up.z = uz;
        unk0.at.z = az;
        unk0.pos.z = pz;
    }
    // Sets the word after each row
    void fn_setFlags(int flags) {
        unk0.flags = flags;
        unk0.pad1 = flags;
        unk0.pad2 = flags;
        unk0.pad3 = flags;
    }
    // Sets where it puts things (the frame's matrix has to be worked out again)
    void fn_setPos(const Struct_80007C74& p) {
        unk0.pos.x = p.x;
        unk0.pos.y = p.y;
        unk0.pos.z = p.z;
        unk0.flags &= ~0x20000;
    }
    void fn_identity() {
        fn_set(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
        fn_setFlags(0);
    }

    /* 0x00 */ RwMatrixTag unk0;
} __attribute__((aligned(16)));

// RenderWare's matrix as the game's
inline const Struct_80104D88_Matrix& fn_gameMatrix(const RwMatrixTag& m) {
    return reinterpret_cast<const Struct_80104D88_Matrix&>(m);
}
// o's matrix as the game's
inline const Struct_80104D88_Matrix& fn_matrix(const Struct_80021F3C* o) {
    return reinterpret_cast<const Struct_80104D88_Matrix&>(o->fn_matrix());
}
// Sets where m puts things (the flags stay as they are)
inline void fn_setPos(Struct_80104D88_Matrix& m, const Struct_80007C74& pos) {
    m.unk0.pos.x = pos.x;
    m.unk0.pos.y = pos.y;
    m.unk0.pos.z = pos.z;
}
// Makes m o's transform
inline void fn_place(Struct_80021F3C* o, Struct_80104D88_Matrix& m) {
    m.unk0.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m.unk0, 0);
}

#endif
