#ifndef GAME_UNK_80104D88_Matrix_H
#define GAME_UNK_80104D88_Matrix_H

#include "engine/objects/unk_80021BB0.h"

// The game's matrix: RenderWare's one as a class, with the ways of setting it. It's named after the
// bench's part (unk_80104D88.cpp); many units use it.

// A matrix (or a copy of the renderer's)
struct Struct_80104D88_Matrix {
    Struct_80104D88_Matrix() { unk0.unkC = 0; }
    // One that scales by s
    Struct_80104D88_Matrix(float s) {
        fn_set(s, 0.0f, 0.0f, 0.0f, 0.0f, s, 0.0f, 0.0f, 0.0f, 0.0f, s, 0.0f);
        fn_setFlags(0);
    }
    Struct_80104D88_Matrix(const RwMatrix& m) {
        unk0.unk0.x = m.unk0.x;
        unk0.unk0.y = m.unk0.y;
        unk0.unk0.z = m.unk0.z;
        unk0.unkC = m.unkC;
        unk0.unk10.x = m.unk10.x;
        unk0.unk10.y = m.unk10.y;
        unk0.unk10.z = m.unk10.z;
        unk0.unk1C = m.unk1C;
        unk0.unk20.x = m.unk20.x;
        unk0.unk20.y = m.unk20.y;
        unk0.unk20.z = m.unk20.z;
        unk0.unk2C = m.unk2C;
        unk0.unk30.x = m.unk30.x;
        unk0.unk30.y = m.unk30.y;
        unk0.unk30.z = m.unk30.z;
        unk0.unk3C = m.unk3C;
    }

    // Sets it: the x of each row, then the y, then the z
    void fn_set(float rx, float ux, float ax, float px, float ry, float uy, float ay, float py, float rz, float uz,
                float az, float pz) {
        unk0.unk0.x = rx;
        unk0.unk10.x = ux;
        unk0.unk20.x = ax;
        unk0.unk30.x = px;
        unk0.unk0.y = ry;
        unk0.unk10.y = uy;
        unk0.unk20.y = ay;
        unk0.unk30.y = py;
        unk0.unk0.z = rz;
        unk0.unk10.z = uz;
        unk0.unk20.z = az;
        unk0.unk30.z = pz;
    }
    // Sets the word after each row
    void fn_setFlags(int flags) {
        unk0.unkC = flags;
        unk0.unk1C = flags;
        unk0.unk2C = flags;
        unk0.unk3C = flags;
    }
    // Sets where it puts things (the frame's matrix has to be worked out again)
    void fn_setPos(const Struct_80007C74& p) {
        unk0.unk30.x = p.x;
        unk0.unk30.y = p.y;
        unk0.unk30.z = p.z;
        unk0.unkC &= ~0x20000;
    }
    void fn_identity() {
        fn_set(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
        fn_setFlags(0);
    }

    /* 0x00 */ RwMatrix unk0;
} __attribute__((aligned(16)));

// RenderWare's matrix as the game's
inline const Struct_80104D88_Matrix& fn_gameMatrix(const RwMatrix& m) {
    return reinterpret_cast<const Struct_80104D88_Matrix&>(m);
}
// o's matrix as the game's
inline const Struct_80104D88_Matrix& fn_matrix(const Struct_80021F3C* o) {
    return reinterpret_cast<const Struct_80104D88_Matrix&>(o->fn_matrix());
}
// Sets where m puts things (the flags stay as they are)
inline void fn_setPos(Struct_80104D88_Matrix& m, const Struct_80007C74& pos) {
    m.unk0.unk30.x = pos.x;
    m.unk0.unk30.y = pos.y;
    m.unk0.unk30.z = pos.z;
}
// Makes m o's transform
inline void fn_place(Struct_80021F3C* o, Struct_80104D88_Matrix& m) {
    m.unk0.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m.unk0, 0);
}

#endif
