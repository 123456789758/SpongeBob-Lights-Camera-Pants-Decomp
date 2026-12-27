// The file name is made up (the original's isn't known).
// The renderer's pass that draws its atomics back to front, sorted into slices of depth. The names are
// made up.
#include "game/rendering/unk_80177750.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_800AB6D8.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_8030B280.h"
#include "engine/rendering/unk_803538F8.h"
#include "engine/objects/unk_803508D0.h"
#include <math.h>
#include <string.h>

struct RpMesh;
struct RpMeshHeader;

extern "C" {
bool RpMaterialDestroy(RpMaterial* material);
RpGeometry* RpGeometryForAllMeshes(RpGeometry* geometry,
                                   RpMesh* (*callback)(RpMesh* mesh, RpMeshHeader* header, void* data),
                                   void* data);
void _rpAtomicResyncInterpolatedSphere(RpAtomic* atomic);
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* in, const RwMatrixTag* m);
}
// unk_800AB6D8.cpp
RpMesh* fn_800AC750(RpMesh* mesh, RpMeshHeader* header, void* data);

// The nearest slice
#pragma explicit_zero_data on
int lbl_804E5A70 = 0;
#pragma explicit_zero_data off

// 0x80177E44
Struct_80177E44::Struct_80177E44(Struct_80175B84* renderer, int type, int flags)
    : Struct_801771E0(renderer, type, flags), unk14(8, 0x80) {
    unk48 = 0x400;
    unk28.fn_resize(unk48);
    unk38.fn_resize(unk48 >> 5);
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
    unk50 = unk4->unk50->farPlane;
    unk54 = 1.0f / unk50;
    return 0;
}

// Whether two atomics next to each other can be drawn without changing anything
inline bool fn_sameState(Struct_800AF0F4* a, Struct_800AF0F4* b) {
    if (a->unk0 != b->unk0) {
        return false;
    }
    const unsigned int mask = 0x53C0;
    if ((a->unk10 & mask) != (b->unk10 & mask)) {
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
    if (unk4C != 0) {
        fn_vt18();
        Struct_801775A8 state;
        state.unk10 = 0;
        Struct_80177E44_Node* node;
        RpAtomic* atomic;
        RpAtomic* last = 0;
        Struct_800AF0F4* data;
        Struct_800AF0F4* lastData = 0;
        for (unsigned int word = unk5C + 1; word > unk58;) {
            unsigned long bits = unk38.unk0[--word];
            unk38.unk0[word] = 0;
            if (bits == 0) {
                continue;
            }
            int i = word * 32 + 31;
            do {
                if (bits & 1) {
                    node = unk28.unk0[i];
                    unk28.unk0[i] = 0;
                    do {
                        atomic = node->unk0;
                        data = fn_atomicPluginData(atomic);
                        if (lastData == 0 || !fn_sameState(lastData, data)) {
                            if (lastData != 0) {
                                if (state.unk10 != 0) {
                                    state.unk10 = 0;
                                    fn_801775A8(&state);
                                }
                                unk4->unk108.fn_800AB314(last);
                            }
                            last = atomic;
                            lastData = data;
                            if (data->unk10 & 0x2C0) {
                                state.unk10 = 1;
                                state.unk0 = atomic;
                                fn_801775A8(&state);
                            }
                            unk4->unk108.fn_800AB124(atomic);
                            if (data->unk10 & 0x4000) {
                                fn_80177378(0, atomic);
                            } else {
                                RpMaterial* material = atomic->geometry->matList.materials[0];
                                if (data->unk10 & 0x400) {
                                    Struct_800ABC78_Entry* entry = data->unk0;
                                    if (material != entry->unk8) {
                                        entry->unk8->refCount++;
                                        RpMaterialDestroy(material);
                                        material = entry->unk8;
                                        RpGeometry* geometry = atomic->geometry;
                                        geometry->matList.materials[0] = material;
                                        RpGeometryForAllMeshes(geometry, fn_800AC750, material);
                                    }
                                }
                                fn_80177378(material, atomic);
                            }
                            unk4->unk108.fn_800AB4D4(data->unk1C, (data->unk10 >> 12) & 1);
                        }
                        data->unk28(atomic);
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

// An index kept between lo and hi (the shared fn_clamp's ternary gives other code)
static inline int fn_clampIndex(const int& x, const int& lo, const int& hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// 0x80178354
// Adds an atomic to the slice its distance from the camera puts it in
RpAtomic* Struct_80177E44::fn_vt20(RpAtomic* atomic) {
    float distance = fn_80178488(atomic);
    if (distance < unk50) {
        int i = fn_clampIndex((int)(unk54 * ((float)unk48 * distance)), lbl_804E5A70, unk48 - 1);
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
    if (atomic->interpolator.flags & 2) {
        _rpAtomicResyncInterpolatedSphere(atomic);
    }
    RwV3d centre;
    RwV3dTransformPoint(&centre, &atomic->boundingSphere.center, RwFrameGetLTM(static_cast<RwFrame*>(atomic->object.object.parent)));
    RwMatrixTag* camera = RwFrameGetLTM(static_cast<RwFrame*>(fn_80176014()->unk50->object.object.parent));
    float dx = centre.x - camera->pos.x;
    float dy = centre.y - camera->pos.y;
    float dz = centre.z - camera->pos.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}
