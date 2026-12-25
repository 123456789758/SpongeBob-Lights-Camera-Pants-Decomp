// The file name is made up (the original's isn't known).
// Two of the renderer's passes: the one that draws its atomics material by material (sharing the
// lights and colour changes between neighbours), and the one that draws them back to front, sorted
// into slices of depth. The names are made up.
// NON-MATCHING: 4 functions
#include "game/rendering/unk_80177750.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_800AAD20.h"
#include "game/rendering/unk_800AB6D8.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_8000C478.h"
#include <math.h>
#include <string.h>

// An atomic (only the parts used)
struct RpMaterial {
    /* 0x00 */ char unk0[0x18];
    /* 0x18 */ short unk18;  // how many hold it
};
struct RpGeometry {
    /* 0x00 */ char unk0[0x20];
    /* 0x20 */ RpMaterial** unk20;
};
struct RpAtomic {
    /* 0x00 */ char unk0[4];
    /* 0x04 */ RwFrame* unk4;
    /* 0x08 */ char unk8[0x10];
    /* 0x18 */ RpGeometry* unk18;
    /* 0x1C */ RwV3d unk1C;  // its bounding sphere's centre
    /* 0x28 */ char unk28[0x24];
    /* 0x4C */ unsigned int unk4C;  // the interpolator's flags
};
struct RpMesh;
struct RpMeshHeader;

extern "C" {
bool RpMaterialDestroy(RpMaterial* material);
RpGeometry* RpGeometryForAllMeshes(RpGeometry* geometry,
                                   RpMesh* (*callback)(RpMesh* mesh, RpMeshHeader* header, void* data),
                                   void* data);
void _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic);
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* in, const RwMatrix* m);
}
// unk_800AB6D8.cpp
RpMesh* fn_800AC750(RpMesh* mesh, RpMeshHeader* header, void* data);

// The camera
struct RwCamera {
    /* 0x00 */ char unk0[4];
    /* 0x04 */ RwFrame* unk4;
    /* 0x08 */ char unk8[0x7C];
    /* 0x84 */ float unk84;  // the far plane
};

// An atomic's render callback, kept in its data
typedef RpAtomic* (*Struct_801777D4_Render)(RpAtomic* atomic);

// The render callback in an atomic's data
static inline Struct_801777D4_Render fn_atomicRender(const RpAtomic* atomic) {
    // NON-MATCHING: first draft
    return *reinterpret_cast<const Struct_801777D4_Render*>(reinterpret_cast<const char*>(atomic) + lbl_804E6940 +
                                                      0x28);
}

// The nearest slice
#pragma explicit_zero_data on
int lbl_804E5A70 = 0;
#pragma explicit_zero_data off

// The material an atomic uses: its animated material's copy, if it has one
inline void fn_shareMaterial(RpAtomic* const& atomic, Struct_800AF0F4* data, RpMaterial*& material) {
    // NON-MATCHING: first draft
    if (data->unk10 & 0x400) {
        Struct_800ABC78_Entry* entry = data->unk0;
        if (material != entry->unk8) {
            entry->unk8->unk18++;
            RpMaterialDestroy(material);
            material = entry->unk8;
            RpGeometry* geometry = atomic->unk18;
            geometry->unk20[0] = material;
            RpGeometryForAllMeshes(geometry, fn_800AC750, material);
        }
    }
}

// 0x80177750
Struct_80177750::Struct_80177750(Struct_80175B84* renderer, int type, int flags)
    : Struct_801771E0(renderer, type, flags), unk18(8, 0x80) {
    fn_vt0C();
}

// 0x801777D4
Struct_80177750::~Struct_80177750() {
    fn_vt0C();
}

// 0x80177884
// Empties the lists
void Struct_80177750::fn_vt0C() {
    unk14 = 0;
    unk18.fn_80095F34();
    unk2C.fn_resize(0);
    unk3C.fn_resize(0);
}

// 0x80177904
// Starts the frame: makes room for every material there is
int Struct_80177750::fn_vt10() {
    unk14 = 0;
    unk18.fn_80095F34();
    unsigned int count = unk4->unk10.unk8;
    unsigned int old = unk2C.unk4;
    if (count > old) {
        unk2C.fn_resize(count);
        unsigned int words = (count + 31) >> 5;
        unk3C.fn_resize(words);
        memset(unk2C.unk0 + old, 0, (count - old) * sizeof(Struct_80177750_Node*));
        memset(unk3C.unk0, 0, unk3C.unk4 * sizeof(unsigned long));
    }
    unk4C = unk3C.unk4;
    unk50 = 0;
    return 0;
}

// 0x801779F4
// Adds an atomic to its material's list
RpAtomic* Struct_80177750::fn_vt20(RpAtomic* atomic) {
    Struct_800AF0F4* data = fn_atomicData(atomic);
    if (data->unk0 == 0) {
        return 0;
    }
    {
        unsigned int key = data->unk0->unk10;
        Struct_80177750_Node* node = static_cast<Struct_80177750_Node*>(unk18.fn_80095BC8());
        node->unk0 = atomic;
        node->unk4 = unk2C.unk0[key];
        if (unk2C.unk0[key] == 0) {
            unsigned int word = key >> 5;
            unk3C.unk0[word] |= 1 << (key & 31);
            if (word > unk50) {
                unk50 = word;
            }
            if (word < unk4C) {
                unk4C = word;
            }
        }
        unk2C.unk0[key] = node;
        unk14++;
        return atomic;
    }
}

// 0x80177AD4
// Draws the lists: atomics that are lit and coloured the same are drawn together
int Struct_80177750::fn_vt14() {
    // NON-MATCHING: first draft
    if (unk14 == 0) {
        return 0;
    }
    fn_vt18();
    for (unsigned int word = unk4C; word <= unk50; word++) {
        if (unk3C.unk0[word] == 0) {
            continue;
        }
        unsigned long bits = unk3C.unk0[word];
        unk3C.unk0[word] = 0;
        int i = word << 5;
        do {
            if (bits & 1) {
                Struct_80177750_Node* node = unk2C.unk0[i];
                unk2C.unk0[i] = 0;
                RpAtomic* atomic = node->unk0;
                Struct_800AF0F4* data = fn_atomicData(atomic);
                RpMaterial* material = atomic->unk18->unk20[0];
                fn_shareMaterial(node->unk0, data, material);
                fn_80177378(material, node->unk0);
                while (node != 0) {
                    RpAtomic* first = node->unk0;
                    Struct_800AF0F4* const firstData = fn_atomicData(first);
                    const unsigned char* lights = firstData->unk1C;
                    Struct_80177750_Node* end;
                    for (end = node->unk4; end != 0; end = end->unk4) {
                        RpAtomic* other = end->unk0;
                        Struct_800AF0F4* const d = fn_atomicData(other);
                        if ((d->unk10 & 0x13C0u) != (firstData->unk10 & 0x13C0u)) {
                            break;
                        }
                        if ((d->unk10 & 0x40) && *(int*)&firstData->unk18 != *(int*)&d->unk18) {
                            break;
                        }
                        if ((d->unk10 & 0x80) && firstData->unk24 != d->unk24) {
                            break;
                        }
                        if (*reinterpret_cast<const unsigned int*>(lights) != d->unk1CAll) {
                            break;
                        }
                        if (unk4->unk108.fn_800AB418(other)) {
                            break;
                        }
                    }
                    unk4->unk108.fn_800AB124(first);
                    Struct_801775A8 state;
                    if (firstData->unk10 & 0x2C0) {
                        state.unk0 = first;
                        state.unk10 = 1;
                        fn_801775A8(&state);
                    }
                    unk4->unk108.fn_800AB4D4(lights, (firstData->unk10 >> 12) & 1);
                    while (node != end) {
                        fn_atomicRender(node->unk0)(node->unk0);
                        node = node->unk4;
                    }
                    if (firstData->unk10 & 0x2C0) {
                        state.unk10 = 0;
                        fn_801775A8(&state);
                    }
                    unk4->unk108.fn_800AB314(first);
                }
            }
            bits >>= 1;
            i++;
        } while (bits != 0);
    }
    fn_vt1C();
    return unk14;
}

// 0x80177E44
Struct_80177E44::Struct_80177E44(Struct_80175B84* renderer, int type, int flags)
    : Struct_801771E0(renderer, type, flags), unk14(8, 0x80) {
    unk48 = 0x400;
    unk28.fn_resize(unk48);
    unk38.fn_resize((unsigned int)unk48 >> 5);
    memset(unk28.unk0, 0, unk28.unk4 * sizeof(Struct_80177E44_Node*));
    memset(unk38.unk0, 0, unk38.unk4 * sizeof(unsigned long));
}

// 0x80177F38
Struct_80177E44::~Struct_80177E44() {
}

// 0x80177FD8
// Starts the frame
int Struct_80177E44::fn_vt10() {
    unk58 = unk38.unk4;
    unk5C = 0;
    unk4C = 0;
    unk14.fn_80095F34();
    unk50 = unk4->unk50->unk84;
    unk54 = 1.0f / unk50;
    return 0;
}

// Whether two atomics next to each other can be drawn without changing anything
inline bool fn_sameState(Struct_800AF0F4* a, Struct_800AF0F4* b) {
    // NON-MATCHING: first draft
    if (a->unk0 != b->unk0) {
        return false;
    }
    if ((a->unk10 & 0x53C0u) != (b->unk10 & 0x53C0u)) {
        return false;
    }
    if ((a->unk10 & 0x40) && *(int*)&a->unk18 != *(int*)&b->unk18) {
        return false;
    }
    if ((a->unk10 & 0x80) && a->unk24 != b->unk24) {
        return false;
    }
    if (a->unk12 != b->unk12) {
        return false;
    }
    if (a->unk1CAll != b->unk1CAll) {
        return false;
    }
    return true;
}

// 0x80178040
// Draws the atomics from the farthest slice to the nearest
int Struct_80177E44::fn_vt14() {
    // NON-MATCHING: first draft
    if (unk4C != 0) {
        fn_vt18();
        Struct_801775A8 state;
        state.unk10 = 0;
        RpAtomic* last = 0;
        Struct_800AF0F4* lastData = 0;
        for (unsigned int word = unk5C + 1; word > unk58;) {
            word--;
            unsigned long bits = unk38.unk0[word];
            unk38.unk0[word] = 0;
            if (bits == 0) {
                continue;
            }
            int i = word * 32 + 31;
            do {
                if (bits & 1) {
                    Struct_80177E44_Node* node = unk28.unk0[i];
                    unk28.unk0[i] = 0;
                    do {
                        RpAtomic* atomic = node->unk0;
                        Struct_800AF0F4* data = fn_atomicData(atomic);
                        if (lastData == 0 || !fn_sameState(lastData, data)) {
                            if (lastData != 0) {
                                if (state.unk10 != 0) {
                                    state.unk10 = 0;
                                    fn_801775A8(&state);
                                }
                                unk4->unk108.fn_800AB314(last);
                            }
                            lastData = data;
                            last = atomic;
                            if (data->unk10 & 0x2C0) {
                                state.unk10 = 1;
                                state.unk0 = atomic;
                                fn_801775A8(&state);
                            }
                            unk4->unk108.fn_800AB124(atomic);
                            if (data->unk10 & 0x4000) {
                                fn_80177378(0, atomic);
                            } else {
                                RpMaterial* material = atomic->unk18->unk20[0];
                                fn_shareMaterial(atomic, data, material);
                                fn_80177378(material, atomic);
                            }
                            unk4->unk108.fn_800AB4D4(data->unk1C, (data->unk10 >> 12) & 1);
                        }
                        reinterpret_cast<Struct_801777D4_Render>(data->unk28)(atomic);
                        node = node->unk4;
                    } while (node != 0);
                }
                bits >>= 1;
                i--;
            } while (bits != 0);
        }
        if (lastData != 0) {
            if (state.unk10 != 0) {
                state.unk10 = 0;
                fn_801775A8(&state);
            }
            unk4->unk108.fn_800AB314(last);
        }
        fn_vt1C();
    }
    return unk4C;
}

// 0x80178354
// Adds an atomic to the slice its distance from the camera puts it in
RpAtomic* Struct_80177E44::fn_vt20(RpAtomic* atomic) {
    // NON-MATCHING: first draft
    float distance = fn_80178488(atomic);
    if (distance < unk50) {
        int i = fn_clamp((int)(unk54 * ((float)unk48 * distance)), lbl_804E5A70, unk48 - 1);
        Struct_80177E44_Node* node = static_cast<Struct_80177E44_Node*>(unk14.fn_80095BC8());
        node->unk0 = atomic;
        node->unk4 = unk28.unk0[i];
        if (unk28.unk0[i] == 0) {
            unsigned int word = i >> 5;
            unk38.unk0[word] |= 0x80000000 >> (i & 31);
            if (word > unk5C) {
                unk5C = word;
            }
            if (word < unk58) {
                unk58 = word;
            }
        }
        unk28.unk0[i] = node;
        unk4C++;
    }
    return atomic;
}

// 0x80178488
// How far an atomic's middle is from the camera
float fn_80178488(RpAtomic* atomic) {
    // NON-MATCHING: first draft
    if (atomic->unk4C & 2) {
        _rpAtomicResyncInterpolatedSphere(atomic);
    }
    RwV3d centre;
    RwV3dTransformPoint(&centre, &atomic->unk1C, RwFrameGetLTM(atomic->unk4));
    RwMatrix* camera = RwFrameGetLTM(fn_80176014()->unk50->unk4);
    Struct_80007C74 d(centre.x - camera->unk30.x, centre.y - camera->unk30.y,
                      centre.z - camera->unk30.z);
    return sqrtf(d.fn_lengthSq());
}
