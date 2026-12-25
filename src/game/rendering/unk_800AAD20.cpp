// The file name is made up (the original's isn't known).
// The lights: the key frame addition the animation info uses and registering the animation info
// (key frames of 0x30 bytes, type 0x101), the lights of the world (255 slots; adding a light, taking
// one out, a point light's second light for lighting from behind) and setting the lights an atomic is
// lit by, the second lights dimming with the distance. The names are made up.
// NON-MATCHING: 3 functions
#include "game/rendering/unk_800AAD20.h"
#include "game/animation/unk_800AA144.h"
#include "game/rendering/unk_800AF0F4.h"
#include "game/rendering/unk_800AD704.h"
#include "game/rendering/unk_80175B84.h"
#include "game/effects/unk_800A6384.h"
#include "engine/objects/unk_80021BB0.h"

// RenderWare (only the parts used)
struct RwFrame;
struct RpWorld;
struct RpLight {
    /* 0x00 */ unsigned char unk0;
    // Its type: 128 is a point light
    /* 0x01 */ unsigned char unk1;
    // Whether it lights
    /* 0x02 */ unsigned char unk2;
    /* 0x03 */ unsigned char unk3;
    /* 0x04 */ RwFrame* unk4;
    /* 0x08 */ int unk8[2];
    /* 0x10 */ float unk10;
    // How far it reaches
    /* 0x14 */ float unk14;
    /* 0x18 */ RwRGBAReal unk18;
};
struct RpAtomic {
    /* 0x00 */ int unk0[1];
    /* 0x04 */ RwFrame* unk4;
};

struct RtAnimInterpolatorInfo {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

extern "C" {
RpLight* RpLightCreate(int type);
bool RpLightDestroy(RpLight* light);
RpLight* RpLightSetColor(RpLight* light, const RwRGBAReal* color);
RpLight* _rwObjectHasFrameSetFrame(RpLight* light, RwFrame* frame);
RpWorld* RpWorldAddLight(RpWorld* world, RpLight* light);
RpWorld* RpWorldRemoveLight(RpWorld* world, RpLight* light);
RwFrame* RwFrameCreate();
bool RwFrameDestroy(RwFrame* frame);
RwMatrix* RwFrameGetLTM(RwFrame* frame);
float RwV3dLength(const RwV3d* v);
const RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic* atomic);
// The world a light is in
RpWorld* fn_8035D1A4(RpLight* light);
// Finds a place for the animation info's functions
int RtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo* info, int (*size)(RtAnimAnimation*),
                                      int (*write)(RtAnimAnimation*, RwStream*),
                                      RtAnimAnimation* (*read)(RwStream*, RtAnimAnimation*),
                                      void (*mulRecip)(Struct_800AA174_Key*, const Struct_800AA174_Key*),
                                      void (*add)(Struct_800AA174_Key*, const Struct_800AA174_Key*,
                                                  const Struct_800AA174_Key*),
                                      void (*interpolate)(Struct_800AA174_Key*, const Struct_800AA174_Key*,
                                                          Struct_800AA174_Key*, float),
                                      void (*blend)(Struct_800AA174_Key*, const Struct_800AA174_Key*,
                                                    Struct_800AA174_Key*, float));
}

// A light's type (RenderWare's macro)
static inline int fn_lightType(const RpLight* light) {
    // NON-MATCHING: first draft
    return light->unk1;
}

// The colour of the lights that aren't lit
const RwRGBAReal lbl_80385A48 = { 0.0f, 0.0f, 0.0f, 0.0f };

// RenderWare (only the parts used)
struct RwMatrix;

// 0x800AAD20
int Struct_800AAD20::fn_800AAD20(unsigned char slot) const {
    for (int i = 0; i < 4; i++) {
        if (slot == unk0b[i]) {
            return i;
        }
    }
    return -1;
}

// 0x800AAD7C
Struct_800AAF34::Struct_800AAF34() {
    // NON-MATCHING: first draft
    unkBF4 = 0;
    unkBF5 = 0xFF;
    for (unsigned int i = 0; i < 255; i++) {
        unk0[i].unk0 = 0;
        unk0[i].unk4 = 0;
        unk0[i].unk8 = false;
    }
    unkBF8 = RpLightCreate(1);
    _rwObjectHasFrameSetFrame(unkBF8, RwFrameCreate());
    unkBF8->unk2 = 0;
    RwRGBAReal color = lbl_80385A48;
    RpLightSetColor(unkBF8, &color);
}

// 0x800AAEC0
Struct_800AAF34::~Struct_800AAF34() {
    RwFrame* frame = unkBF8->unk4;
    _rwObjectHasFrameSetFrame(unkBF8, 0);
    RwFrameDestroy(frame);
    RpLightDestroy(unkBF8);
}

// 0x800AAF34
unsigned char Struct_800AAF34::fn_800AAF34(RpLight* light, int out) {
    // NON-MATCHING: first draft
    Struct_800AAF34_Slot** slotOut = (Struct_800AAF34_Slot**)out;
    if (unkBF4 == 0xFF) {
        if (slotOut != 0) {
            *slotOut = 0;
        }
        return 0xFF;
    }
    Struct_800AAF34_Slot* spare;
    if (slotOut == 0) {
        slotOut = &spare;
    }
    Struct_800AAF34_Slot* slot = unk0;
    for (int i = 0;; slot++, i++) {
        if (slot->unk0 == 0) {
            if (slotOut != 0) {
                *slotOut = slot;
            }
            unkBF4++;
            (*slotOut)->unk0 = light;
            RpWorld* world = fn_80176014()->unk4C;
            RpWorldAddLight(world, light);
            light->unk2 = 0;
            if (fn_lightType(light) == 0x80) {
                slot->unk4 = RpLightCreate(1);
                _rwObjectHasFrameSetFrame(slot->unk4, light->unk4);
                RpWorldAddLight(world, slot->unk4);
                slot->unk4->unk2 = 0;
            }
            return i;
        }
    }
}

// 0x800AB044
bool Struct_800AAF34::fn_800AB044(unsigned char slotIndex) {
    if (slotIndex != 0xFF) {
        Struct_800AAF34_Slot* slot = &unk0[slotIndex];
        RpWorld* world = fn_8035D1A4(slot->unk0);
        if (world != 0) {
            RpWorldRemoveLight(world, slot->unk0);
        }
        if (slot->unk4 != 0) {
            if (world != 0) {
                RpWorldRemoveLight(world, slot->unk4);
            }
            _rwObjectHasFrameSetFrame(slot->unk4, 0);
            RpLightDestroy(slot->unk4);
            slot->unk4 = 0;
        }
        slot->unk0 = 0;
        unkBF4--;
        if (slotIndex == unkBF5) {
            unkBF5 = 0xFF;
        }
        return true;
    }
    return false;
}

// 0x800AB124
void Struct_800AAF34::fn_800AB124(RpAtomic* atomic) {
    // NON-MATCHING: first draft
    Struct_800AF0F4* data = fn_atomicData(atomic);
    if (data->unk1CAll == 0xFFFFFFFF) {
        return;
    }
    const unsigned char* slots = data->unk1C;
    for (unsigned int i = 0; i < 4; i++) {
        if (slots[i] == 0xFF) {
            continue;
        }
        Struct_800AAF34_Slot* slot = &unk0[slots[i]];
        RpLight* light = slot->unk0;
        if (light != 0) {
            if (fn_lightType(light) == 0x80) {
                if (data->unk10 & 0x1000) {
                    light->unk2 = 1;
                } else {
                    // The second light lights the atomic from the light's side
                    slot->unk4->unk2 = 1;
                    RwMatrix* m = RwFrameGetLTM(slot->unk4->unk4);
                    fn_800AD910(m, &m->unk30, &RwFrameGetLTM(atomic->unk4)->unk30, 0);
                    fn_800AD7AC(slot->unk4->unk4, m, 0);
                    RwRGBAReal color = slot->unk0->unk18;
                    const RwSphere* sphere = RpAtomicGetWorldBoundingSphere(atomic);
                    RwV3d d;
                    d.x = sphere->center.x - RwFrameGetLTM(slot->unk0->unk4)->unk30.x;
                    d.y = sphere->center.y - RwFrameGetLTM(slot->unk0->unk4)->unk30.y;
                    d.z = sphere->center.z - RwFrameGetLTM(slot->unk0->unk4)->unk30.z;
                    float distance = RwV3dLength(&d) - sphere->radius;
                    float reach = slot->unk0->unk14;
                    float scale = distance > reach ? 0.0f : 1.0f - distance / reach;
                    color.red *= scale;
                    color.green *= scale;
                    color.blue *= scale;
                    RpLightSetColor(slot->unk4, &color);
                }
            } else {
                light->unk2 = 1;
            }
        }
        slot->unk8 = true;
    }
}

// 0x800AB314
void Struct_800AAF34::fn_800AB314(RpAtomic* atomic) {
    const unsigned char* slots = fn_atomicData(atomic)->unk1C;
    if (*reinterpret_cast<const unsigned int*>(slots) == 0xFFFFFFFF) {
        return;
    }
    for (int i = 0; i < 4; i++) {
        if (slots[i] != 0xFF) {
            Struct_800AAF34_Slot* slot = &unk0[slots[i]];
            if (slot->unk0 != 0) {
                slot->unk0->unk2 = 0;
                if (slot->unk4 != 0) {
                    slot->unk4->unk2 = 0;
                }
            }
            slot->unk8 = false;
        }
    }
}

// 0x800AB418
bool Struct_800AAF34::fn_800AB418(RpAtomic* atomic) {
    Struct_800AF0F4* data = fn_atomicData(atomic);
    if (!(data->unk10 & 0x1000)) {
        for (int i = 0; i < 4; i++) {
            unsigned char index = data->unk1C[i];
            if (index != 0xFF && unk0[index].unk4 != 0) {
                return true;
            }
        }
    }
    return false;
}

// 0x800AB4D4
int Struct_800AAF34::fn_800AB4D4(const unsigned char* slots, unsigned char b) {
    int ambient = 0;
    int directional = 0;
    int others = 0;
    if (unkBF5 != 0xFF) {
        if (b != 0) {
            unk0[unkBF5].unk0->unk2 = 0;
        } else {
            ambient = 1;
            unk0[unkBF5].unk0->unk2 = 1;
        }
    }
    if (*reinterpret_cast<const unsigned int*>(slots) == 0xFFFFFFFF) {
        return 0;
    }
    for (int i = 0; i < 4; i++) {
        if (slots[i] == 0xFF) {
            continue;
        }
        Struct_800AAF34_Slot* slot = &unk0[slots[i]];
        if (b == 0 && slot->unk4 != 0) {
            others++;
        } else {
            switch (slot->unk0->unk1) {
            case 2:
                break;
            case 1:
                others++;
                break;
            case 0x80:
                directional++;
                break;
            }
        }
    }
    if (ambient == 1 && directional == 1 && others == 0) {
        return 3;
    }
    if (ambient == 1 && directional == 0 && others == 1) {
        return 1;
    }
    if (ambient == 1 && directional == 0 && others > 1) {
        // (what this did for the lights there's still room for is gone)
        for (int i = others; i < 4; i++) {
        }
        return 2;
    }
    return 0;
}

// 0x800AB698
void Struct_800AAF34::fn_800AB698(unsigned char slot) {
    if (unkBF5 != 0xFF) {
        unk0[unkBF5].unk0->unk2 = 0;
    }
    unkBF5 = slot;
    if (unkBF5 != 0xFF) {
        unk0[unkBF5].unk0->unk2 = 0;
    }
}
