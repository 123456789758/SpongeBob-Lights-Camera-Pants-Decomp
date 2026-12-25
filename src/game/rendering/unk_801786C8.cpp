// The file name is made up (the original's isn't known).
// The sky pass's drawing, the two passes that draw queued immediate-mode primitives (in the world
// and on the screen), and the first part of the game's screen: the level and the modules it runs.
// The names are made up.
// NON-MATCHING: 8 functions
#include "game/rendering/unk_801786C8.h"
#include "game/system/unk_800D5EF0.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_800AD704.h"
#include "game/system/unk_800C5388.h"
#include "game/system/unk_800D1A88.h"
#include "game/menus/unk_802991A4.h"
#include "game/unk_ids.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/input/unk_80029550.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_8006FB30.h"

struct RpMaterial;
struct RpGeometry {
    /* 0x00 */ char unk0[0x20];
    /* 0x20 */ RpMaterial** unk20;
};
struct RpAtomic {
    /* 0x00 */ char unk0[4];
    /* 0x04 */ RwFrame* unk4;
    /* 0x08 */ char unk8[0x10];
    /* 0x18 */ RpGeometry* unk18;
};

// An atomic's render callback, kept in its data
typedef RpAtomic* (*Struct_80178704_Render)(RpAtomic* atomic);

extern "C" {
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
void* RwIm3DTransform(void* vertices, int count, RwMatrix* ltm, int flags);
bool RwIm3DRenderPrimitive(int type);
bool RwIm3DRenderIndexedPrimitive(int type, unsigned short* indices, int count);
bool RwIm3DEnd();
}

// The name the screen's flash display module goes by
const char* lbl_804E5A88 = "FSMDisplayModule";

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
    // NON-MATCHING: first draft
    if (unk14 == 0) {
        return 0;
    }
    RwV3d* cameraPos = &RwFrameGetLTM(unk4->unk50->unk4)->unk30;
    fn_vt18();
    int count = 0;
    for (unsigned int i = 0; i < unk2C.unk4; i++) {
        Struct_80177750_Node* node = unk2C.unk0[i];
        if (node == 0) {
            continue;
        }
        unk2C.unk0[i] = 0;
        for (; node != 0; node = node->unk4) {
            RpAtomic* atomic = node->unk0;
            RwFrame* frame = atomic->unk4;
            float x = frame->unk10.unk30.x;
            float y = frame->unk10.unk30.y;
            float z = frame->unk10.unk30.z;
            fn_800AD704(frame, cameraPos);
            fn_80177378(atomic->unk18->unk20[0], atomic);
            fn_setRenderState(8, 0);
            ((Struct_80178704_Render)fn_atomicData(atomic)->unk28)(atomic);
            frame->unk10.unk30.x = x;
            frame->unk10.unk30.y = y;
            frame->unk10.unk30.z = z;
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
    // NON-MATCHING: first draft
    unsigned int numPrims = unk48.unk4;
    if (numPrims != 0) {
        fn_vt18();
        unsigned int numStates = unk18.unk4;
        Struct_80178CFC_State* state = unk18.unk4 != 0 ? unk18.unk0 : 0;
        Struct_800A14C0_Vertex3D* vertices = unk28.unk0;
        unsigned short* indices = unk38.unk4 != 0 ? unk38.unk0 : 0;
        for (unsigned int i = 0; i < numPrims; i++) {
            for (; numStates != 0 && state->unk0 == i; state++, numStates--) {
                fn_setRenderState(state->unk4, state->unk8);
            }
            Struct_80178D84_Prim* prim = &unk48.unk0[i];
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

// 0x80178D84
Struct_800A14C0_Vertex3D* Struct_801788E0::fn_80178D84(int type, int numVerts, int flags) {
    // NON-MATCHING: first draft
    Struct_80178D84_Prim& prim = unk48.fn_add();
    unsigned int first = unk28.unk4;
    unk28.fn_resize(first + numVerts);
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
    // NON-MATCHING: first draft
    Struct_80178D84_Prim& prim = unk48.fn_add();
    unsigned int first = unk28.unk4;
    unk28.fn_resize(first + numVerts);
    unsigned int firstIndex = unk38.unk4;
    unk38.fn_resize(firstIndex + numIndices);
    prim.unk0 = type;
    prim.unk4 = numVerts;
    prim.unk8 = numIndices;
    prim.unkC = flags;
    unk14++;
    *indices = &unk38.unk0[firstIndex];
    return &unk28.unk0[first];
}

// 0x80178F40
void Struct_801788E0::fn_80178F40(int numVerts, int numIndices) {
    // NON-MATCHING: first draft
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
    // NON-MATCHING: first draft
    unsigned int numPrims = unk48.unk4;
    if (numPrims != 0) {
        fn_vt18();
        unsigned int numStates = unk18.unk4;
        Struct_8017946C_State* state = unk18.unk4 != 0 ? unk18.unk0 : 0;
        Struct_800A14C0_Vertex2D* vertices = unk28.unk0;
        unsigned short* indices = unk38.unk4 != 0 ? unk38.unk0 : 0;
        for (unsigned int i = 0; i < numPrims; i++) {
            for (; numStates != 0 && state->unk0 == i; state++, numStates--) {
                fn_setRenderState(state->unk4, state->unk8);
            }
            Struct_801794F4_Prim* prim = &unk48.unk0[i];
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
    // NON-MATCHING: first draft
    Struct_801794F4_Prim& prim = unk48.fn_add();
    unsigned int first = unk28.unk4;
    unk28.fn_resize(first + numVerts);
    prim.unk0 = type;
    prim.unk4 = numVerts;
    prim.unk8 = 0;
    unk14++;
    return &unk28.unk0[first];
}

// 0x8017990C
Struct_8017990C::Struct_8017990C() {
    unk10 = 0;
    unk14 = 0;
    unk20 = 0;
    unk24 = -1;
}

// 0x80179974
Struct_8017990C::~Struct_8017990C() {
}

// 0x801799E4
// Makes the display module and the level maker
void Struct_8017990C::fn_8002A754() {
    unk14 = new Struct_802991A4;
    fn_800620CC(unk14, Struct_8009A2A8(lbl_804E5A88));
    unk10 = new Struct_800D1A88;
    fn_800620CC(unk10, Struct_8009A2A8("Level"));
}

// 0x80179A9C
bool Struct_8017990C::fn_vt0C() {
    if (!Struct_80061FC8::fn_vt0C()) {
        return false;
    }
    fn_80179E80();
    unk20 = 0;
    return true;
}

// 0x80179AEC
// Stops everything (the HUD last) and lets go of the display, level and loading modules
bool Struct_8017990C::fn_vt18() {
    Struct_8002A6E8* hud = fn_8006202C("HUD");
    if (hud != 0) {
        fn_80062118(hud);
    }
    Struct_80061FC8::fn_vt18();
    if (hud != 0) {
        hud->fn_vt18();
    }
    if (unk14 != 0) {
        delete unk14;
        unk14 = 0;
    }
    if (unk10 != 0) {
        delete unk10;
        unk10 = 0;
    }
    Struct_8002A6E8* loading = fn_8006202C("SBLoadingModule");
    if (loading != 0) {
        fn_80062118(loading);
        delete loading;
    }
    return true;
}

// 0x80179C08
bool Struct_8017990C::fn_vt10(float dt) {
    return Struct_80061FC8::fn_vt10(dt);
}

// 0x80179C28
// Loads a scene (only from the idle and loading states)
bool Struct_8017990C::fn_vt24(const char* name, int index) {
    unk24 = -1;
    fn_800C5388().fn_800C5434("sceneIndex", index);
    bool ok = false;
    if (unk20 == 0 || unk20 == 1) {
        if (unk20 == 0) {
            if (fn_vt2C(2)) {
                ok = unk10->fn_vt24(name);
            }
        } else if (unk20 == 1) {
            ok = unk10->fn_vt24(name);
        }
    }
    if (ok) {
        unk24 = index;
    }
    return ok;
}

// 0x80179D24
void Struct_8017990C::fn_vt28() {
    unk10->fn_vt28();
    fn_vt2C(0);
    fn_setRenderState(1, 0);
}

// 0x80179D90
void Struct_8017990C::fn_80179D90() {
    fn_setSystemActive(unk10, false);
}

// 0x80179DCC
bool Struct_8017990C::fn_80179DCC(int state) {
    switch (state) {
    case 0:
        break;
    case 1:
        if (unk20 != 0 || fn_8006202C("SBLoadingModule") == 0) {
            return false;
        }
        break;
    case 2:
        if (unk20 != 0 && unk20 != 1) {
            return false;
        }
        break;
    case 3:
        if (unk20 == 1 || unk20 == 0) {
            return false;
        }
        break;
    default:
        return false;
    }
    return true;
}

// 0x80179E80
// Hides every system
void Struct_8017990C::fn_80179E80() {
    // NON-MATCHING: first draft
    Struct_80049D3C_Iter<Struct_8002A6E8> it;
    for (it.fn_begin(&unk4); it.fn_valid(); ++it) {
        fn_setSystemActive(*it, false);
        fn_setSystemShown(*it, false);
    }
}

// 0x80179F2C
// Stops the first pad's rumble. Defined last: the game calls it rather than inlining it (it's
// probably from the other half of the screen's file)
void Struct_8017990C::fn_80179F2C() {
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(0, -1);
    if (pad != 0) {
        pad->fn_80029F74(0, 0);
        pad->fn_80029F74(0, 1);
        pad->fn_setRumble(0, 0.0f);
        pad->fn_setRumble(1, 0.0f);
    }
}
