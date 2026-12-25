// The file name is made up (the original's isn't known).
// The game's collision world: the indexes are keyed by room, and a query searches the room it's
// in plus the one through a portal it reaches. Also the collision materials (loaded from
// CollisionMaterials.xml), and the hooks the collision code draws with (empty in this build).
// The names are made up.
// NON-MATCHING: 7 of 18 functions still differ (each has a note). The weak destructors of the
// material array and the material, and the base's empty fn_8001B080, are extra copies (the
// original's linker stripped them).
#include "engine/physics/unk_8001EBCC.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_80098F50.h"
#include "engine/files/unk_8009EB0C.h"
#include "engine/math/unk_80093398.h"
#include "engine/world/unk_8006E550.h"
#include <stdlib.h>
#include <string.h>

// The geometry tests take the geometry's own vector type
#define VEC(p) ((const Struct_800059D4*)(p))

// What the collision code draws with: a line, a triangle, a sphere, an arrow and a polygon
extern void (*lbl_804E6708)(const Struct_80007C74* a, const Struct_80007C74* b,
                            const Struct_8000E068* color);
extern void (*lbl_804E670C)(const Struct_80007C74* a, const Struct_80007C74* b,
                            const Struct_80007C74* c, const Struct_8000E068* color);
extern void (*lbl_804E6710)(const Struct_80007C74* center, float radius,
                            const Struct_8000E068* color);
extern void (*lbl_804E6714)(const Struct_80007C74* a, const Struct_80007C74* b,
                            const Struct_8000E068* color);
extern void (*lbl_804E6718)(const Struct_80007C74* verts, int count, const Struct_8000E068* color);

// The debug drawing (unk_800A144C.cpp, empty in this build)
void fn_800A14AC(unsigned int color);
void fn_800A14B0(const Struct_80007C74* center, int x, float radius);
void fn_800A14B4(const Struct_80007C74* a, const Struct_80007C74* b);
void fn_800A14B8(const Struct_80007C74* a, const Struct_80007C74* b, const Struct_80007C74* c);
void fn_800A14BC(const Struct_80007C74* a, const Struct_80007C74* b);

bool fn_8000638C(const Struct_800059D4* center, const Struct_800059D4* extent,
                 Struct_800059D4* normal, const Struct_800059D4* verts, int count);
// A name's hash
unsigned int fn_80091984(const char* name);

void fn_8001EBCC(const Struct_80007C74* a, const Struct_80007C74* b, const Struct_8000E068* color) {
    fn_800A14AC(color->word);
    fn_800A14B4(a, b);
}

void fn_8001EC14(const Struct_80007C74* a, const Struct_80007C74* b, const Struct_80007C74* c,
                 const Struct_8000E068* color) {
    fn_800A14AC(color->word);
    fn_800A14B8(a, b, c);
}

void fn_8001EC6C(const Struct_80007C74* center, float radius, const Struct_8000E068* color) {
    fn_800A14AC(color->word);
    fn_800A14B0(center, 0, radius);
}

void fn_8001ECB8(const Struct_80007C74* verts, int count, const Struct_8000E068* color) {
    fn_800A14AC(color->word);
    if (count > 2) {
        for (int i = 0; i < count - 1; i++) {
            fn_800A14BC(&verts[i], &verts[i + 1]);
        }
        fn_800A14BC(&verts[count - 1], &verts[0]);
    }
}

void fn_8001ED50(const Struct_80007C74* a, const Struct_80007C74* b, const Struct_8000E068* color) {
    fn_800A14AC(color->word);
    fn_800A14BC(a, b);
}

Struct_8001ED98::Struct_8001ED98(Struct_8001EBCC_World* world) {
    lbl_804E6708 = fn_8001EBCC;
    lbl_804E670C = fn_8001EC14;
    lbl_804E6710 = fn_8001EC6C;
    lbl_804E6714 = fn_8001ED50;
    lbl_804E6718 = fn_8001ECB8;
    unk150 = world;
}

Struct_8001ED98::~Struct_8001ED98() {}

Struct_8006E550* Struct_8001ED98::fn_8001EEA8(Struct_8006E550* room,
                                                   const Struct_80007C74& p0,
                                                   const Struct_80007C74& p1) {
    // NON-MATCHING: register allocation (the loop's registers and the plane distances' floats)
    for (unsigned int i = 0; i < room->unk2C->unk40; i++) {
        Struct_8001EBCC_Portal* portal = room->unk2C->unk44[i];
        float d1 = fn_dot(portal->unk10, p1) - portal->unk1C;
        float d0 = fn_dot(portal->unk10, p0) - portal->unk1C;
        if (d0 > 0.0f && d1 < 0.0f) {
            // It goes through the portal's plane: is it inside the portal there?
            float t = d0 / (d0 - d1);
            Struct_800059D4 p;
            p.x = t * (p1.x - p0.x) + p0.x;
            p.y = t * (p1.y - p0.y) + p0.y;
            p.z = t * (p1.z - p0.z) + p0.z;
            Struct_800059D4 n = -portal->unk10;
            if (fn_80093480(&p, portal->unkC, portal->unk8, &n, 0)) {
                return unk150->unk20[portal->unk20];
            }
        }
    }
    return room;
}

// The rooms a segment (p0 to p1, from room) is in: room, and the one through the first portal it
// goes through. Gives how many.
inline int Struct_8001ED98::fn_segmentRooms(unsigned int room, const Struct_80007C74* p0,
                                            const Struct_80007C74* p1, unsigned int* rooms) {
    Struct_8006E550* r = (Struct_8006E550*)room;
    Struct_8001EBCC_Portal* portal;
    rooms[0] = room;
    int n = 1;
    for (unsigned int i = 0; i < r->unk2C->unk40; i++) {
        portal = r->unk2C->unk44[i];
        float d1 = fn_dot(portal->unk10, *p1) - portal->unk1C;
        float d0 = fn_dot(portal->unk10, *p0) - portal->unk1C;
        if (d0 > 0.0f && d1 < 0.0f) {
            float t = d0 / (d0 - d1);
            Struct_800059D4 p;
            p.x = t * (p1->x - p0->x) + p0->x;
            p.y = t * (p1->y - p0->y) + p0->y;
            p.z = t * (p1->z - p0->z) + p0->z;
            Struct_800059D4 normal = -portal->unk10;
            if (fn_80093480(&p, portal->unkC, portal->unk8, &normal, 0)) {
                rooms[n++] = (unsigned int)unk150->unk20[portal->unk20];
                return n;
            }
        }
    }
    return n;
}

// The rooms a box (center, half extents, in room) is in: room, and the one through the first portal
// it touches. Gives how many.
inline int Struct_8001ED98::fn_boxRooms(unsigned int room, const Struct_80007C74* center,
                                        const Struct_80007C74* extent, unsigned int* rooms) {
    Struct_8006E550* r = (Struct_8006E550*)room;
    Struct_8001EBCC_Portal* portal;
    rooms[0] = room;
    int n = 1;
    float r2 = fn_dot(*extent, *extent);
    for (unsigned int i = 0; i < r->unk2C->unk40; i++) {
        portal = r->unk2C->unk44[i];
        float d = fn_dot(portal->unk10, *center) - portal->unk1C;
        if (d * d <= r2 &&
            fn_8000638C(VEC(center), VEC(extent), &portal->unk10, portal->unkC, portal->unk8)) {
            rooms[n++] = (unsigned int)unk150->unk20[portal->unk20];
            return n;
        }
    }
    return n;
}

bool Struct_8001ED98::fn_8001F04C(unsigned int key, const Struct_80007C74* p0,
                                  const Struct_80007C74* p1) {
    // NON-MATCHING: float register allocation in the inlined portal search
    fn_80014990();
    unsigned int rooms[2];
    int count = fn_segmentRooms(key, p0, p1, rooms);
    for (int i = 0; i < count; i++) {
        fn_800149DC(rooms[i]);
    }
    return count > 0;
}

bool Struct_8001ED98::fn_8001F248(unsigned int key, const Struct_80007C74* center,
                                  const Struct_80007C74* extent) {
    // NON-MATCHING: the inlined portal search loads the portal's plane in a different order
    fn_80014990();
    unsigned int rooms[2];
    int count = fn_boxRooms(key, center, extent, rooms);
    for (int i = 0; i < count; i++) {
        fn_800149DC(rooms[i]);
    }
    return count > 0;
}

bool Struct_8001ED98::fn_8001F3D0(unsigned int key, const Struct_80007C74* old,
                                  const Struct_80007C74* center, const Struct_80007C74* extent,
                                  unsigned int* keys, int* count) {
    // NON-MATCHING: register allocation and load order in the two inlined portal searches
    unsigned int rooms[2];
    int n = fn_boxRooms((unsigned int)fn_8001EEA8((Struct_8006E550*)key, *old, *center), center,
                        extent, rooms);
    for (int i = 0; i < n; i++) {
        keys[i] = rooms[i];
    }
    *count = n;
    return true;
}

bool Struct_8001ED98::fn_8001F720(Struct_80009DAC* o, bool added) {
    if (o->unkC == 0) {
        return true;
    }
    Struct_80021F3C* owner = o->unkC->unk4;
    if (!added) {
        o->unkC->fn_80030D80();
    }
    // The rooms are the keys of the indexes it's in
    Struct_8006E550* rooms[2];
    for (int i = 0; i < o->unk90; i++) {
        rooms[i] = (Struct_8006E550*)o->unk68[i]->unk30;
    }
    owner->fn_80023250(rooms, o->unk90);
    return true;
}

Struct_8001EBCC_Material* Struct_8001ED98::fn_8001F7B8(unsigned int hash) {
    // NON-MATCHING: the list and the count swap registers
    int mid;
    Struct_8001EBCC_Material* list = unk140.unk0;
    int lo = 0;
    int hi = unk140.unk4 - 1;
    while (hi >= lo) {
        mid = (lo + hi) >> 1;
        Struct_8001EBCC_Material* m = &list[mid];
        if (hash == m->unk0) {
            return m;
        }
        if (hash < m->unk0) {
            hi = mid - 1;
        } else {
            lo = mid + 1;
        }
    }
    return 0;
}

bool Struct_8001ED98::fn_8001F808(Struct_8001EBCC_Material* m) {
    m->unk0 = fn_80091984(m->unk4.unk0);
    for (unsigned int i = 0; i < unk140.unk4; i++) {
        if (m->unk0 == unk140.unk0[i].unk0) {
            return false;
        }
        if (unk140.unk0[i].unk0 > m->unk0) {
            unk140.fn_8001FC14(i, *m);
            return true;
        }
    }
    unk140.fn_push(*m);
    return true;
}

void Struct_8001ED98::fn_8001F934() {
    // NON-MATCHING: fn_8001F808 is inlined here; the original calls it (kept out of line, this
    // matches but for a frame 0x10 bytes bigger)
    Struct_80099910 file;
    Struct_8009F1C0 doc;
    Struct_8001EBCC_Material m;
    m.unk10 = 1.0f;
    if (file.fn_800999C8("CollisionMaterials.xml", true) && doc.fn_8009F884(&file)) {
        Struct_8009F0C0* root = doc.unk0;
        if (strcmp(root->unk14.unk0, "CollisionMaterials") == 0) {
            for (Struct_8009F0C0* e = root->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
                if (strcmp(e->unk14.unk0, "Material") != 0) {
                    continue;
                }
                Struct_8009A2A8 value;
                value = e->unk8.fn_8009EB0C("Name");
                m.unk4 = value;
                value = e->unk8.fn_8009EB0C("Climb");
                if (strcmp(value.unk0, "1") == 0) {
                    m.unk8_40 = true;
                } else {
                    m.unk8_40 = false;
                }
                value = e->unk8.fn_8009EB0C("Hang");
                if (strcmp(value.unk0, "1") == 0) {
                    m.unk8_80 = true;
                } else {
                    m.unk8_80 = false;
                }
                value = e->unk8.fn_8009EB0C("Reflect");
                if (strcmp(value.unk0, "1") == 0) {
                    m.unk14 = true;
                } else {
                    m.unk14 = false;
                }
                value = e->unk8.fn_8009EB0C("Friction");
                if (value.fn_length() != 0) {
                    m.unkC = atof(value.unk0);
                }
                fn_8001F808(&m);
            }
        }
    }
}
