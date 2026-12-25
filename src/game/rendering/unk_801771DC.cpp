// The file name is made up (the original's isn't known).
// The renderer's pass base: it sets the render states a material asks for (once per material), and
// changes and puts back a material's colour, data and shine for one atomic. Also the constructor of
// the pass that groups its atomics by material. The names are made up.
// NON-MATCHING: 1 function
#include "game/rendering/unk_801771DC.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_800AD704.h"

// The material colour's own struct (only the colour is used)
struct RpMaterial {
    /* 0x00 */ void* unk0;
    /* 0x04 */ unsigned char unk4[4];
};

// An atomic's geometry and its first material
struct RpGeometry {
    /* 0x00 */ char unk0[0x20];
    /* 0x20 */ RpMaterial** unk20;
};
struct RpAtomic {
    /* 0x00 */ char unk0[0x18];
    /* 0x18 */ RpGeometry* unk18;
};

extern "C" {
void RwCameraBeginUpdate(RwCamera* camera);
void RwCameraEndUpdate(RwCamera* camera);
int RpMatFXMaterialGetEffects(RpMaterial* material);
float RpMatFXMaterialGetEnvMapCoefficient(RpMaterial* material);
RpMaterial* RpMatFXMaterialSetEnvMapCoefficient(RpMaterial* material, float coefficient);
}

// The material the render states were last set for
// unk_80175B84.cpp
extern RpMaterial* lbl_804E5A60;

// The pass list's grow is in this unit's range
template struct Struct_80009A94<Struct_801771E0*>;

// 0x801771DC
void Struct_801771E0::fn_vt0C() {
}

// 0x801771E0
Struct_801771E0::Struct_801771E0(Struct_80175B84* renderer, int type, int flags) {
    unk4 = renderer;
    unk8 = type;
    unkC = flags;
    unk10 = "";
}

// 0x80177250
Struct_801771E0::~Struct_801771E0() {
}

// 0x801772B4
// Ends the camera's update and nudges the depth for a pass that's drawn in front
void Struct_801771E0::fn_vt18() {
    if (unkC & 0x10) {
        RwCamera* camera = unk4->unk50;
        RwCameraEndUpdate(camera);
        fn_800AE5D0(camera);
        fn_setRenderState(8, 0);
    }
}

// 0x80177314
// Puts the depth back
void Struct_801771E0::fn_vt1C() {
    if (unkC & 0x10) {
        fn_setRenderState(8, 1);
        RwCamera* camera = unk4->unk50;
        fn_800AE594(camera);
        RwCameraBeginUpdate(camera);
    }
}

// 0x80177378
// Sets the render states for a material
bool Struct_801771E0::fn_80177378(RpMaterial* material, RpAtomic* atomic) {
    // NON-MATCHING: first draft
    if (lbl_804E5A60 == material && material != 0) {
        return false;
    }
    int zTest = 1;
    int zWrite = 1;
    int fog = 0;
    int dest = 2;
    if (atomic != 0) {
        Struct_800AF0F4* data = fn_atomicData(atomic);
        if (data->unk10 & 0x4000) {
            zWrite = 0;
            fn_setRenderState(0x1D, 8);
        }
        fog = (data->unk10 >> 8) & 1;
        fn_setRenderState(0xE, fog);
    }
    if (material != 0) {
        // (the original reads the whole word each time: these are Struct_800AF790's unk11, unk23,
        // unk15, unk7, unk3, unk0 and unk26)
        const unsigned int* flags = fn_materialWord(material);
        int alphaFunc = (*flags >> 11) & 0xF;
        zTest = (*flags >> 23) & 1;
        fn_setRenderState(0x1D, alphaFunc);
        if (alphaFunc != 8) {
            fn_setRenderState(0x1E, (*flags >> 15) & 0xFF);
        }
        dest = (*flags >> 7) & 0xF;
        int source = (*flags >> 3) & 0xF;
        int cull = *flags & 7;
        if (dest == 1) {
            zWrite = 1;
            fn_setRenderState(0xC, 0);
        } else {
            zWrite = 0;
            fn_setRenderState(0xC, 1);
            if ((*flags >> 26) & 1) {
                cull = 2;
            }
        }
        fn_setRenderState(0xA, source);
        fn_setRenderState(0xB, dest);
        fn_setRenderState(0x14, cull);
    }
    fn_setRenderState(6, zTest);
    fn_setRenderState(8, zWrite);
    if (fog != 0) {
        unsigned int colour = dest == 2 ? 0 : unk4->unk100;
        if (colour != unk4->unk104) {
            unk4->unk104 = colour;
            fn_setRenderState(0xF, colour);
        }
    }
    lbl_804E5A60 = material;
    return true;
}

// 0x801775A8
// Applies the atomic's colour, data and shine to its material, or puts the material's back
void Struct_801771E0::fn_801775A8(Struct_801775A8* state) {
    Struct_800AF0F4* data = fn_atomicData(state->unk0);
    RpMaterial* material = state->unk0->unk18->unk20[0];
    unsigned int* flags = fn_materialWord(material);
    if (state->unk10 != 0) {
        state->unk4[0] = material->unk4[0];
        state->unk4[1] = material->unk4[1];
        state->unk4[2] = material->unk4[2];
        state->unk4[3] = material->unk4[3];
        if (data->unk10 & 0x40) {
            material->unk4[0] = data->unk18;
            material->unk4[1] = data->unk19;
            material->unk4[2] = data->unk1A;
            material->unk4[3] = data->unk1B;
        }
        if (data->unk10 & 0x200) {
            material->unk4[3] = (material->unk4[3] * data->unk16) / 255u;
        }
        if (data->unk10 & 0x80) {
            state->unk8 = *flags;
            *flags = data->unk24;
        }
        if (RpMatFXMaterialGetEffects(material) == 2) {
            state->unkC = RpMatFXMaterialGetEnvMapCoefficient(material);
            RpMatFXMaterialSetEnvMapCoefficient(
                material,
                (state->unkC * (float)material->unk4[3]) / (255.0f * (float)state->unk4[3]));
        }
    } else {
        material->unk4[0] = state->unk4[0];
        material->unk4[1] = state->unk4[1];
        material->unk4[2] = state->unk4[2];
        material->unk4[3] = state->unk4[3];
        if (data->unk10 & 0x80) {
            *flags = state->unk8;
        }
        if (RpMatFXMaterialGetEffects(material) == 2) {
            RpMatFXMaterialSetEnvMapCoefficient(material, state->unkC);
        }
    }
}
