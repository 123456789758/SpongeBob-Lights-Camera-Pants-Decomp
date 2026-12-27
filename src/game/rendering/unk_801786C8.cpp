// The file name is made up (the original's isn't known).
// The sky pass's drawing, and the two passes that draw queued immediate-mode primitives (in the world
// and on the screen). The names are made up.
#include "game/rendering/unk_801786C8.h"
#include "game/system/unk_800D5EF0.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_800AD704.h"
#include "game/system/unk_800D1A88.h"
#include "game/menus/unk_802991A4.h"
#include "engine/input/unk_80029550.h"
#include "engine/system/unk_8002096C.h"
#include "engine/rendering/unk_803538F8.h"

// An atomic's render callback, kept in its data
typedef RpAtomic* (*Struct_80178704_Render)(RpAtomic* atomic);

extern "C" {
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
void* RwIm3DTransform(void* vertices, int count, RwMatrixTag* ltm, int flags);
bool RwIm3DRenderPrimitive(int type);
bool RwIm3DRenderIndexedPrimitive(int type, unsigned short* indices, int count);
bool RwIm3DEnd();
}

// 0x801786C8
Struct_801786C8::Struct_801786C8(Struct_80175B84* renderer, int type, int flags)
    : Struct_80177750(renderer, type, flags) {
}

// 0x80178704
Struct_801786C8::~Struct_801786C8() {
}

// 0x80178764
// Draws the sky's atomics around the camera, with depth writes off
int Struct_801786C8::fn_vt14() {
    if (unk14 == 0) {
        return 0;
    }
    RwV3d* cameraPos = &RwFrameGetLTM(static_cast<RwFrame*>(unk4->unk50->object.object.parent))->pos;
    fn_vt18();
    RwFrame* frame;
    int count = 0;
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        if (unk2C.unk0[i] == 0) {
            continue;
        }
        Struct_80177750_Node* node = unk2C.unk0[i];
        unk2C.unk0[i] = 0;
        for (; node != 0; node = node->unk4) {
            RpAtomic* atomic = node->unk0;
            frame = static_cast<RwFrame*>(atomic->object.object.parent);
            float x = frame->unk10.pos.x;
            float y = frame->unk10.pos.y;
            float z = frame->unk10.pos.z;
            fn_800AD704(frame, cameraPos);
            fn_80177378(atomic->geometry->matList.materials[0], atomic);
            fn_setRenderState(8, 0);
            fn_atomicData(atomic)->unk28(atomic);
            frame->unk10.pos.x = x;
            frame->unk10.pos.y = y;
            frame->unk10.pos.z = z;
            RwFrameUpdateObjects(frame);
            count++;
        }
    }
    fn_vt1C();
    return count;
}

// 0x801788E0
Struct_801788E0::Struct_801788E0(Struct_80175B84* renderer, int type, int flags)
    : Struct_801771E0(renderer, type, flags) {
}

// 0x80178960
Struct_801788E0::~Struct_801788E0() {
}

// 0x80178A24
// Alpha blended, depth tested, without depth writes or a texture
void Struct_801788E0::fn_vt18() {
    Struct_801771E0::fn_vt18();
    fn_setRenderState(0xC, 0);
    fn_setRenderState(10, 2);
    fn_setRenderState(0xB, 1);
    fn_setRenderState(6, 1);
    fn_setRenderState(8, 0);
    fn_setRenderState(0x1D, 8);
    fn_setRenderState(1, 0);
}

// 0x80178AEC
// Empties the queue
int Struct_801788E0::fn_vt10() {
    unk14 = 0;
    unk18.fn_resize(0);
    unk28.fn_resize(0);
    unk38.fn_resize(0);
    return 0;
}

// 0x80178B8C
// Draws the queued primitives, setting the render states between them
int Struct_801788E0::fn_vt14() {
    unsigned int numPrims = unk48.fn_count();
    if (numPrims != 0) {
        fn_vt18();
        unsigned int i;
        unsigned int numStates = unk18.unk4;
        Struct_80178CFC_State* state = unk18.unk4 != 0 ? unk18.unk0 : 0;
        Struct_800A14C0_Vertex3D* vertices = unk28.unk0;
        unsigned short* indices = unk38.unk4 != 0 ? unk38.unk0 : 0;
        for (i = 0; i < numPrims; i++) {
            for (; numStates != 0 && state->unk0 == i; state++, numStates--) {
                fn_setRenderState(state->unk4, state->unk8);
            }
            Struct_80178D84_Prim* prim = &unk48[i];
            if (RwIm3DTransform(vertices, prim->unk4, 0, prim->unkC) != 0) {
                if (prim->unk8 != 0) {
                    RwIm3DRenderIndexedPrimitive(prim->unk0, indices, prim->unk8);
                } else {
                    RwIm3DRenderPrimitive(prim->unk0);
                }
                RwIm3DEnd();
            }
            vertices += prim->unk4;
            indices += prim->unk8;
        }
        unk48.fn_resize(0);
        fn_vt1C();
    }
    return 0;
}

// 0x80178CFC
void Struct_801788E0::fn_80178CFC(int state, int value) {
    Struct_80178CFC_State& s = unk18.fn_add();
    s.unk0 = unk14;
    s.unk4 = state;
    s.unk8 = value;
}

// Makes room for n more entries at the end of a list, and gives where they start
template <class T>
static inline unsigned int fn_grow(Struct_80009A94<T>& list, unsigned int n) {
    unsigned int first = list.unk4;
    list.fn_resize(first + n);
    return first;
}

// 0x80178D84
Struct_800A14C0_Vertex3D* Struct_801788E0::fn_80178D84(int type, int numVerts, int flags) {
    Struct_80178D84_Prim& prim = unk48.fn_add();
    unsigned int first = fn_grow(unk28, numVerts);
    prim.unk0 = type;
    prim.unk4 = numVerts;
    prim.unk8 = 0;
    prim.unkC = flags;
    unk14++;
    return &unk28.unk0[first];
}

// 0x80178E44
Struct_800A14C0_Vertex3D* Struct_801788E0::fn_80178E44(int type, int numVerts, int numIndices,
                                                       int flags, unsigned short** indices) {
    Struct_80178D84_Prim& prim = unk48.fn_add();
    unsigned int first = fn_grow(unk28, numVerts);
    unsigned int firstIndex = fn_grow(unk38, numIndices);
    prim.unk0 = type;
    prim.unk4 = numVerts;
    prim.unk8 = numIndices;
    prim.unkC = flags;
    unk14++;
    *indices = &unk38.unk0[firstIndex];
    return &unk28.unk0[first];
}

// 0x80178F40
void Struct_801788E0::fn_80178F40(unsigned int numVerts, unsigned int numIndices) {
    Struct_80178D84_Prim* prim = &unk48.unk0[unk48.unk4 - 1];
    int old = prim->unk4;
    prim->unk4 = numVerts;
    unk28.fn_resize(unk28.unk4 - (old - numVerts));
    old = prim->unk8;
    prim->unk8 = numIndices;
    unk38.fn_resize(unk38.unk4 - (old - numIndices));
    if (numVerts == 0 || numIndices == 0) {
        unk48.fn_resize(unk48.unk4 - 1);
        unk14--;
    }
}

// 0x80179030
Struct_80179030::Struct_80179030(Struct_80175B84* renderer, int type, int flags)
    : Struct_801771E0(renderer, type, flags) {
}

// 0x801790B0
Struct_80179030::~Struct_80179030() {
}

// 0x80179174
// Alpha blended, depth tested and written, without fog or a texture
void Struct_80179030::fn_vt18() {
    Struct_801771E0::fn_vt18();
    fn_setRenderState(0xC, 0);
    fn_setRenderState(10, 2);
    fn_setRenderState(0xB, 1);
    fn_setRenderState(6, 1);
    fn_setRenderState(8, 1);
    fn_setRenderState(0x1D, 8);
    fn_setRenderState(1, 0);
    fn_setRenderState(0xE, 0);
}

// 0x80179254
// Empties the queue
int Struct_80179030::fn_vt10() {
    unk14 = 0;
    unk18.fn_resize(0);
    unk28.fn_resize(0);
    unk38.fn_resize(0);
    return 0;
}

// 0x801792F4
// Draws the queued primitives, setting the render states between them
int Struct_80179030::fn_vt14() {
    unsigned int numPrims = unk48.fn_count();
    if (numPrims != 0) {
        fn_vt18();
        unsigned int i;
        unsigned int numStates = unk18.unk4;
        Struct_8017946C_State* state = unk18.unk4 != 0 ? unk18.unk0 : 0;
        Struct_800A14C0_Vertex2D* vertices = unk28.unk0;
        unsigned short* indices = unk38.unk4 != 0 ? unk38.unk0 : 0;
        for (i = 0; i < numPrims; i++) {
            for (; numStates != 0 && state->unk0 == i; state++, numStates--) {
                fn_setRenderState(state->unk4, state->unk8);
            }
            Struct_801794F4_Prim* prim = &unk48[i];
            if (prim->unk8 != 0) {
                RwEngineInstance->unk34(prim->unk0, vertices, prim->unk4, indices, prim->unk8);
            } else {
                RwEngineInstance->unk30(prim->unk0, vertices, prim->unk4);
            }
            vertices += prim->unk4;
            indices += prim->unk8;
        }
        unk48.fn_resize(0);
        fn_vt1C();
    }
    return 0;
}

// 0x8017946C
void Struct_80179030::fn_8017946C(int state, int value) {
    Struct_8017946C_State& s = unk18.fn_add();
    s.unk0 = unk14;
    s.unk4 = state;
    s.unk8 = value;
}

// 0x801794F4
Struct_800A14C0_Vertex2D* Struct_80179030::fn_801794F4(int type, int numVerts) {
    Struct_801794F4_Prim& prim = unk48.fn_add();
    unsigned int first = fn_grow(unk28, numVerts);
    prim.unk0 = type;
    prim.unk4 = numVerts;
    prim.unk8 = 0;
    unk14++;
    return &unk28.unk0[first];
}
