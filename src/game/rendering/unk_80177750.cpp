// The file name is made up (the original's isn't known).
// The renderer's pass that draws its atomics material by material (sharing the lights and colour
// changes between neighbours). The names are made up.
#include "game/rendering/unk_80177750.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_800AB6D8.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_8030B280.h"
#include "engine/rendering/unk_803538F8.h"
#include "engine/objects/unk_803508D0.h"
#include <string.h>

struct RpMesh;
struct RpMeshHeader;

extern "C" {
bool RpMaterialDestroy(RpMaterial* material);
RpGeometry* RpGeometryForAllMeshes(RpGeometry* geometry,
                                   RpMesh* (*callback)(RpMesh* mesh, RpMeshHeader* header, void* data),
                                   void* data);
}
// unk_800AB6D8.cpp
RpMesh* fn_800AC750(RpMesh* mesh, RpMeshHeader* header, void* data);

// An atomic's render callback, kept in its data
typedef RpAtomic* (*Struct_801777D4_Render)(RpAtomic* atomic);

// The render callback in an atomic's data
static inline Struct_801777D4_Render fn_atomicRender(const RpAtomic* atomic) {
    return *reinterpret_cast<const Struct_801777D4_Render*>(reinterpret_cast<const char*>(atomic) + lbl_804E6940 +
                                                      0x28);
}

// The material an atomic uses: its animated material's copy, if it has one
inline RpMaterial* fn_sharedMaterial(RpAtomic* const& atomic, Struct_800AF0F4* data) {
    Struct_800ABC78_Entry* entry;
    RpMaterial* material = atomic->geometry->matList.materials[0];
    if (data->unk10 & 0x400) {
        entry = data->unk0;
        if (material != entry->unk8) {
            entry->unk8->refCount++;
            RpMaterialDestroy(material);
            material = entry->unk8;
            RpGeometry* geometry = atomic->geometry;
            geometry->matList.materials[0] = material;
            RpGeometryForAllMeshes(geometry, fn_800AC750, material);
        }
    }
    return material;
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
                RpMaterial* material = fn_sharedMaterial(node->unk0, data);
                fn_80177378(material, node->unk0);
                while (node != 0) {
                    RpAtomic* first = node->unk0;
                    Struct_800AF0F4* const firstData = fn_atomicData(first);
                    const unsigned char* lights = firstData->unk1C;
                    Struct_80177750_Node* end;
                    for (end = node->unk4; end != 0; end = end->unk4) {
                        RpAtomic* other = end->unk0;
                        Struct_800AF0F4* const d = fn_atomicData(other);
                        const unsigned int mask = 0x13C0;
                        if ((d->unk10 & mask) != (firstData->unk10 & mask)) {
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
