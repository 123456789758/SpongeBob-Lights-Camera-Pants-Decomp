// The file name is made up (the original's isn't known).
// The key frames of the texture animations: making a matrix from one, copying and blending them. The
// names are made up.
#include "game/rendering/unk_800AEF4C.h"
#include "engine/math/unk_8030503C.h"

// RenderWare (only the parts used)
struct RwStream;
extern "C" {
// The matrices
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* m);
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* m, const RwV3d* v, int combine);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* m, const RwV3d* axis, float angle, int combine);
// What the texture animations' scheme calls to read, write and size an animation
RtAnimAnimation* RpUVAnimKeyFrameStreamRead(RwStream* stream, RtAnimAnimation* anim);
int RpUVAnimKeyFrameStreamWrite(RtAnimAnimation* anim, RwStream* stream);
int RpUVAnimKeyFrameStreamGetSize(RtAnimAnimation* anim);
}

extern const RwV3d lbl_80392D44;
extern const RwV3d lbl_80392D50;

// Makes the matrix of a key frame: its scale and shear, turning about the texture's middle, then its
// move
static inline void fn_keyMatrix(RwMatrixTag* m, const Struct_800B02FC_Key* key) {
    const RwV3d axis = {0.0f, 0.0f, 1.0f};
    m->right.x = key->unkC;
    m->right.y = key->unk14;
    m->right.z = 0.0f;
    m->up.x = 0.0f;
    m->up.y = key->unk10;
    m->up.z = 0.0f;
    m->at.x = 0.0f;
    m->at.y = 0.0f;
    m->at.z = 0.0f;
    m->pos.x = key->unk18;
    m->pos.y = key->unk1C;
    m->pos.z = 0.0f;
    RwMatrixUpdate(m);
    RwMatrixTranslate(m, &lbl_80392D44, 2);
    RwMatrixRotate(m, &axis, 180.0f * (key->unk8 / 3.1415927f), 2);
    RwMatrixTranslate(m, &lbl_80392D50, 2);
}

// 0x800B02FC
// The texture animation's key frame as a matrix
void fn_800B02FC(void* result, void* frame) {
    fn_keyMatrix((RwMatrixTag*)result, (const Struct_800B02FC_Key*)frame);
}

// 0x800B03E8
// Copies a key frame's values
void fn_800B03E8(void* to, void* from) {
    Struct_800B02FC_Key* out = (Struct_800B02FC_Key*)to;
    Struct_800B02FC_Key* in = (Struct_800B02FC_Key*)from;
    out->unk8 = in->unk8;
    out->unkC = in->unkC;
    out->unk10 = in->unk10;
    out->unk14 = in->unk14;
    out->unk18 = in->unk18;
    out->unk1C = in->unk1C;
}

// 0x800B041C
// Blends two key frames (t is how far between; the turn goes the short way round)
void fn_800B041C(void* to, void* from1, void* from2, float t) {
    Struct_800B02FC_Key* out = (Struct_800B02FC_Key*)to;
    Struct_800B02FC_Key* a = (Struct_800B02FC_Key*)from1;
    Struct_800B02FC_Key* b = (Struct_800B02FC_Key*)from2;
    float turn = b->unk8 - a->unk8;
    if (turn < -3.1415927f) {
        turn += 6.2831855f;
    } else if (turn > 3.1415927f) {
        turn -= 6.2831855f;
    }
    out->unk8 = t * turn + a->unk8;
    out->unkC = t * (b->unkC - a->unkC) + a->unkC;
    out->unk10 = t * (b->unk10 - a->unk10) + a->unk10;
    out->unk14 = t * (b->unk14 - a->unk14) + a->unk14;
    out->unk18 = t * (b->unk18 - a->unk18) + a->unk18;
    out->unk1C = t * (b->unk1C - a->unk1C) + a->unk1C;
}

// 0x800B04C4
// Does nothing (what the texture animation scheme calls where it has nothing to do)
void fn_800B04C4() {
}

// 0x800B04C8
void fn_800B04C8() {
}

// What the texture animations' scheme gives RenderWare
RtAnimInterpolatorInfo lbl_803960A8 = {
    0xCAFE71,
    0x20,
    0x20,
    fn_800B02FC,
    fn_800B041C,
    (void (*)(void*, void*, void*, float, void*))fn_800B03E8,
    (void (*)(void*, void*, void*))fn_800B04C8,
    (void (*)(void*, void*))fn_800B04C4,
    RpUVAnimKeyFrameStreamRead,
    RpUVAnimKeyFrameStreamWrite,
    RpUVAnimKeyFrameStreamGetSize,
    0x44,
};
