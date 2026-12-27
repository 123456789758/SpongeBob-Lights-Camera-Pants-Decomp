// The file name is made up (the original's isn't known).
// Collision mesh data: reading and writing it, and testing points, segments, boxes and spheres
// against its triangles through its tree of boxes (unk_80009DAC.h), and drawing them. Also arrays
// for building mesh data, whose code the original's linker dropped. The names are made up.
// This file also emits a weak copy of the vector's constructor, which the original calls in
// unk_80007BC8.cpp.
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/physics/unk_800122D4.h"

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

bool fn_80007518(const Struct_80007C74* center, const Struct_80007C74* extent,
                 const Struct_80007C74* p0, const Struct_80007C74* p1);
void fn_80007BC8(const Struct_800059D4* extent, const float (*m)[4], Struct_800059D4* out);

// Draws a polygon: its vertices, how many, and its color
extern void (*lbl_804E6718)(Struct_80007C74* verts, int count, Struct_8000E068* color);

// The vertices of the polygon handed out last
static Struct_80007C74 lbl_803ABA68[10];

// The vertices of the polygon handed out last, placed in the world
static Struct_80007C74 lbl_803ABAE0[10];

// Arrays for building mesh data: its vertices, vertex indices, triangles, planes, tree nodes,
// materials and ids. The code that used them isn't in the game (the linker dropped it), but they
// are still constructed at startup.
static Struct_80009A94<Struct_80007C74> lbl_803ABB64;
static Struct_80009A94<unsigned short> lbl_803ABB80;
static Struct_80009A94<Struct_8000E1E8> lbl_803ABB9C;
static Struct_80009A94<Struct_8000DCDC> lbl_803ABBB8;
static Struct_80009A94<Struct_8000E390> lbl_803ABBD4;
static Struct_80009A94<unsigned int> lbl_803ABBF0;
static Struct_80009A94<unsigned long> lbl_803ABC0C;

// Not in the game: the linker stripped it, so it has no address. Code like it must have been here,
// since the game has this file's copies of the growing of the arrays of vectors, shorts, planes and
// longs (other files call them), and of the plane's destructor. Everything else about it is a
// guess, its name too: it adds a vertex, a vertex index, the plane through the vertex and an id
void fn_addEntry(const Struct_80007C74& vert, unsigned short index, const Struct_80007C74& normal,
                 unsigned long id) {
    lbl_803ABB64.fn_80009A94(vert);
    lbl_803ABB80.fn_80009A94(index);
    Struct_8000DCDC plane(normal, vert);
    lbl_803ABBB8.fn_80009A94(plane);
    lbl_803ABC0C.fn_80009A94(id);
}

// This function isn't in the game either, and it's a guess: its name, arguments and body. The order
// of the arrays' functions in the file shows that something before the tree walks left the boxes'
// array push as a call, which the compiler does in a function that calls itself. So it's guessed that
// the tree of boxes over the triangles was built by such a function: this one makes the node of count
// triangles from first on, and gives back its index
int fn_buildNode(int first, int count) {
    int index = lbl_803ABBD4.unk4;
    Struct_8000E390 node;
    node.unk18 = -2 - first;
    node.unk1A = -1;
    lbl_803ABBD4.fn_80009A94(node);
    if (count > 1) {
        int half = count / 2;
        lbl_803ABBD4[index].unk18 = fn_buildNode(first, half);
        lbl_803ABBD4[index].unk1A = fn_buildNode(first + half, count - half);
    }
    return index;
}

// count points placed by m
static inline void fn_transformPoints(Struct_80007C74* out, const Struct_80007C74* in, int count,
                                      const Struct_80007BC8* m) {
    while (count--) {
        fn_transform(out, in, m);
        out++;
        in++;
    }
}

// The point t of the way along d from p
static inline void fn_along(Struct_80007C74* out, const Struct_80007C74* p,
                            const Struct_80007C74* d, float t) {
    out->x = d->x * t + p->x;
    out->y = d->y * t + p->y;
    out->z = d->z * t + p->z;
}

// p placed by m
static inline void fn_transform(Struct_80007C74* out, Struct_80007C74& p, const Struct_80007BC8* m) {
    out->x = p.x * m->unk0.x + p.y * m->unk10.x + p.z * m->unk20.x + m->unk30.x;
    out->y = p.x * m->unk0.y + p.y * m->unk10.y + p.z * m->unk20.y + m->unk30.y;
    out->z = p.x * m->unk0.z + p.y * m->unk10.z + p.z * m->unk20.z + m->unk30.z;
}

// a - b
static inline void fn_sub(Struct_80007C74* out, Struct_80007C74& a, Struct_80007C74& b) {
    out->x = a.x - b.x;
    out->y = a.y - b.y;
    out->z = a.z - b.z;
}

// Whether a box (center, half extents) and a polygon (its normal and vertices) overlap
// (unk_80005780.cpp)
bool fn_8000638C(const Struct_800059D4* center, const Struct_800059D4* extent,
                 Struct_800059D4* normal, const Struct_800059D4* verts, int count);

// Where a box moving from start to end first touches a polygon (its normal and vertices): t and
// the normal there (unk_80005780.cpp)
bool fn_80006998(const Struct_800059D4* start, const Struct_800059D4* end,
                 const Struct_800059D4* extent, const Struct_800059D4* normal,
                 const Struct_800059D4* verts, int count, float* t, Struct_800059D4* outNormal);

// p rounded up to a multiple of n (a power of two)
static inline char* fn_align(char* p, unsigned int n) {
    return (char*)(((unsigned int)p + n - 1) & ~(n - 1));
}

// Whether point p (on the plane) is inside the polygon; if not, the nearest point of its edges goes
// to closest (unk_8001B384.cpp)
bool fn_8001B384(const Struct_80007C74* p, const Struct_80007C74* verts, int count,
                 const Struct_80007C74* normal, Struct_80007C74* closest);

// Debug switches: bit 0 makes every polygon two-sided (unk_80005780.cpp)
extern unsigned int lbl_804E671C;

// Whether polygons can be hit from behind as well
static inline bool fn_twoSided(const Struct_8000E1E8* t) {
    unsigned int flags = t->unk0;
    return (lbl_804E671C & 1) ? true : (flags & 0x8000) != 0;
}

// Where along p0 to p1 (as t, 0-1) the segment crosses plane, if it does
static inline bool fn_crosses(const Struct_8000DCDC* plane, const Struct_80007C74* p0,
                              const Struct_80007C74* p1, float* t) {
    float s0 = plane->fn_distance(*p0);
    float s1 = plane->fn_distance(*p1);
    if (s1 < 0.0f) {
        if (s0 < 0.0f) {
            return false;
        }
        *t = s0 / (s0 - s1);
        return true;
    } else {
        if (s0 > 0.0f) {
            return false;
        }
        *t = s0 / (s0 - s1);
        return true;
    }
}

// RenderWare's stream functions (C)
extern "C" {
RwStream* RwStreamWriteReal(RwStream* stream, const float* reals, unsigned int size);
RwStream* RwStreamWriteInt32(RwStream* stream, const int* ints, unsigned int size);
RwStream* RwStreamWriteInt16(RwStream* stream, const short* ints, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* reals, unsigned int size);
RwStream* RwStreamReadInt32(RwStream* stream, int* ints, unsigned int size);
RwStream* RwStreamReadInt16(RwStream* stream, short* ints, unsigned int size);
RwStream* RwStreamRead(RwStream* stream, void* bytes, unsigned int size);
RwStream* RwStreamWrite(RwStream* stream, const void* bytes, unsigned int size);
}

// 0x8000C478
Struct_8000C478::Struct_8000C478() {
    unk6C = 1;
    unk30 = 0;
    unk34 = 0;
    unk38 = 0;
    unk3C = 0;
    unk40 = 0;
    unk44 = 0;
    unk48 = 0;
    unk4C = 0;
    unk50 = 0;
    unk54 = 0;
    unk58 = 0;
    unk5C = 0;
    unk60 = 0;
    unk64 = 0;
    unk68 = 0;
}

// 0x8000C4C4
Struct_8000C478::~Struct_8000C478() {
    fn_8000C570();
}

// 0x8000C514
void Struct_8000C478::fn_8000C514() {
    unk6C++;
}

// 0x8000C524
void Struct_8000C478::fn_8000C524() {
    if (--unk6C == 0) {
        delete this;
    }
}

// 0x8000C570
void Struct_8000C478::fn_8000C570() {
    if (unk4C != 0) {
        delete[] unk4C;
        unk4C = 0;
    }
}

// 0x8000C5B0
bool Struct_8000C478::fn_8000C5B0(RwStream* stream, bool write) {
    if (write) {
        int magic = 'abt1';
        RwStreamWriteInt32(stream, &magic, 4);
        RwStreamWriteInt32(stream, (int*)&unk30, 4);
        RwStreamWriteInt32(stream, (int*)&unk34, 4);
        RwStreamWriteInt32(stream, (int*)&unk38, 4);
        RwStreamWriteInt32(stream, (int*)&unk3C, 4);
        RwStreamWriteInt32(stream, (int*)&unk40, 4);
        RwStreamWriteInt32(stream, (int*)&unk44, 4);
        RwStreamWriteInt32(stream, (int*)&unk48, 4);
        RwStreamWriteReal(stream, &unk0.x, 12);
        RwStreamWriteReal(stream, &unkC.x, 12);
        RwStreamWriteReal(stream, &unk18.x, 12);
        RwStreamWriteReal(stream, &unk24.x, 12);
        if (unk30 != 0) {
            RwStreamWriteReal(stream, (float*)unk50, unk30 * 12);
        }
        if (unk34 != 0) {
            RwStreamWriteInt16(stream, (short*)unk54, unk34 * 2);
        }
        if (unk38 != 0) {
            RwStreamWriteInt16(stream, (short*)unk58, unk38 * 8);
        }
        if (unk3C != 0) {
            RwStreamWriteReal(stream, (float*)unk5C, unk3C * 16);
        }
        if (unk44 != 0) {
            RwStreamWriteInt32(stream, unk64, unk44 * 4);
        }
        if (unk48 != 0) {
            RwStreamWrite(stream, unk68, unk48 * 3);
        }
        for (unsigned int i = 0; i < unk40; i++) {
            RwStreamWriteReal(stream, &unk60[i].unk0.x, 12);
            RwStreamWriteReal(stream, &unk60[i].unkC.x, 12);
            RwStreamWriteInt16(stream, &unk60[i].unk18, 2);
            RwStreamWriteInt16(stream, &unk60[i].unk1A, 2);
        }
    } else {
        fn_8000C570();
        int magic = 0;
        RwStreamReadInt32(stream, &magic, 4);
        RwStreamReadInt32(stream, (int*)&unk30, 4);
        RwStreamReadInt32(stream, (int*)&unk34, 4);
        RwStreamReadInt32(stream, (int*)&unk38, 4);
        RwStreamReadInt32(stream, (int*)&unk3C, 4);
        RwStreamReadInt32(stream, (int*)&unk40, 4);
        if (magic != 'pabt' && magic != 'abt0' && magic != 'abt1') {
            return false;
        }
        if (magic == 'abt0') {
            RwStreamReadInt32(stream, (int*)&unk44, 4);
        } else if (magic == 'abt1') {
            RwStreamReadInt32(stream, (int*)&unk44, 4);
            RwStreamReadInt32(stream, (int*)&unk48, 4);
        }
        RwStreamReadReal(stream, &unk0.x, 12);
        RwStreamReadReal(stream, &unkC.x, 12);
        RwStreamReadReal(stream, &unk18.x, 12);
        RwStreamReadReal(stream, &unk24.x, 12);
        if (unk30 + unk34 + unk38 + unk3C + unk44 + unk48 + unk40 == 0) {
            return true;
        }
        fn_8000E270();
        if (unk30 != 0) {
            RwStreamReadReal(stream, (float*)unk50, unk30 * 12);
        }
        if (unk34 != 0) {
            RwStreamReadInt16(stream, (short*)unk54, unk34 * 2);
        }
        if (unk38 != 0) {
            RwStreamReadInt16(stream, (short*)unk58, unk38 * 8);
        }
        if (unk3C != 0) {
            RwStreamReadReal(stream, (float*)unk5C, unk3C * 16);
        }
        if (magic == 'abt0') {
            if (unk44 != 0) {
                RwStreamReadInt32(stream, unk64, unk44 * 4);
            }
        } else if (magic == 'abt1') {
            if (unk44 != 0) {
                RwStreamReadInt32(stream, unk64, unk44 * 4);
            }
            if (unk48 != 0) {
                RwStreamRead(stream, unk68, unk48 * 3);
            }
        }
        for (unsigned int i = 0; i < unk40; i++) {
            RwStreamReadReal(stream, &unk60[i].unk0.x, 12);
            RwStreamReadReal(stream, &unk60[i].unkC.x, 12);
            RwStreamReadInt16(stream, &unk60[i].unk18, 2);
            RwStreamReadInt16(stream, &unk60[i].unk1A, 2);
        }
    }
    return true;
}

// 0x8000CACC
int Struct_8000C478::fn_8000CACC() {
    int size = 0x50;
    size += unk30 * 12;
    size += unk34 * 2;
    size += unk38 * 8;
    size += unk3C * 16;
    size += unk40 * 0x1C;
    size += unk44 * 4;
    size += unk48 * 3;
    return size;
}

// 0x8000CB28
bool Struct_8000C478::fn_8000CB28(const Struct_80007C74* p0, const Struct_80007C74* p1, void* out) {
    bool hit = false;
    if (fn_80007518(&unk18, &unk24, p0, p1)) {
        Struct_80007C74 d(p1->x - p0->x, p1->y - p0->y, p1->z - p0->z);
        fn_8000E390(unk60, p0, p1, &d, (Struct_80009A94<int>*)out, &hit);
    }
    return hit;
}

// 0x8000CBEC
bool Struct_8000C478::fn_8000CBEC(const Struct_80007C74* point, void* out, float radius) {
    bool hit = false;
    Struct_80007C74 r;
    r.x = r.y = r.z = radius;
    if (fn_overlap(&unk18, &unk24, point, &r)) {
        fn_800103BC(unk60, point, &r, (Struct_80009A94<int>*)out, &hit);
    }
    return hit;
}

// 0x8000CCC4
bool Struct_8000C478::fn_8000CCC4(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  void* out) {
    bool hit = false;
    if (fn_overlap(&unk18, &unk24, center, extent)) {
        Struct_8000F02C q;
        q.unk0 = *center;
        q.unk18 = *center;
        q.unkC = *extent;
        q.unk24 = *extent;
        fn_8000F02C(unk60, &q, (Struct_80009A94<int>*)out, &hit);
    }
    return hit;
}

// 0x8000CDDC
bool Struct_8000C478::fn_8000CDDC(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  const Struct_80007BC8* m, const Struct_80007BC8* inv, void* out) {
    bool hit = false;
    Struct_8000F02C q;
    q.unk30 = m;
    q.unk0 = *center;
    q.unkC = *extent;
    fn_transform(&q.unk18, (Struct_80007C74&)*center, inv);
    fn_80007BC8((const Struct_800059D4*)extent, (const float(*)[4])inv, (Struct_800059D4*)&q.unk24);
    if (fn_overlap(&unk18, &unk24, &q.unk18, &q.unk24)) {
        fn_8000F02C(unk60, &q, (Struct_80009A94<int>*)out, &hit);
    }
    return hit;
}

// 0x8000CF94
bool Struct_8000C478::fn_8000CF94(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit) {
    hit->unk18 = 3.4028235e38f;
    if (fn_80007518(&unk18, &unk24, p0, p1)) {
        Struct_80007C74 d(p1->x - p0->x, p1->y - p0->y, p1->z - p0->z);
        fn_8000EA0C(unk60, p0, p1, &d, hit);
    }
    return 3.4028235e38f != hit->unk18;
}

// 0x8000D068
bool Struct_8000C478::fn_8000D068(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit, float radius) {
    Struct_80010804 q;
    hit->unk18 = 3.4028235e38f;
    Struct_80007C74 r;
    r.x = r.y = r.z = radius;
    for (int i = 0; i < 3; i++) {
        if ((*p0)[i] < (*p1)[i]) {
            q.unk24[i] = (*p0)[i] - r[i];
            q.unk30[i] = (*p1)[i] + r[i];
        } else {
            q.unk24[i] = (*p1)[i] - r[i];
            q.unk30[i] = (*p0)[i] + r[i];
        }
    }
    if (fn_80011A1C(&q.unk24, &q.unk30, &unk0, &unkC)) {
        q.unk4C = hit;
        q.unk0 = *p0;
        q.unkC = *p1;
        fn_sub(&q.unk18, (Struct_80007C74&)*p1, (Struct_80007C74&)*p0);
        q.unk3C.x = q.unk3C.y = q.unk3C.z = radius;
        fn_80010804(unk60, &q);
    }
    return 3.4028235e38f != hit->unk18;
}

// 0x8000D280
bool Struct_8000C478::fn_8000D280(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  Struct_8000A870* hit, const Struct_80007BC8* m,
                                  const Struct_80007BC8* inv, float radius) {
    Struct_80010804 q;
    Struct_80007C74 a;
    Struct_80007C74 b;
    hit->unk18 = 3.4028235e38f;
    Struct_80007C74 r;
    r.x = r.y = r.z = radius;
    fn_transform(&a, (Struct_80007C74&)*p0, inv);
    fn_transform(&b, (Struct_80007C74&)*p1, inv);
    Struct_80007C74 c;
    Struct_80007C74 e;
    Struct_80007C74 h;
    fn_sub(&h, b, a);
    h *= 0.5f;
    // The box covering the whole way
    for (int i = 0; i < 3; i++) {
        e[i] = r[i] + fabsf(h[i]);
        c[i] = a[i] + h[i];
    }
    q.unk24 = c - e;
    q.unk30 = c + e;
    if (fn_80011A1C(&q.unk24, &q.unk30, &unk0, &unkC)) {
        q.unk4C = hit;
        q.unk0 = a;
        q.unkC = b;
        fn_sub(&q.unk18, b, a);
        q.unk3C.x = q.unk3C.y = q.unk3C.z = radius;
        fn_80010804(unk60, &q);
        if (3.4028235e38f != hit->unk18) {
            fn_place(&hit->unkC, m);
            fn_rotate(&hit->unk0, m);
        }
    }
    return 3.4028235e38f != hit->unk18;
}

// 0x8000D644
bool Struct_8000C478::fn_8000D644(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  const Struct_80007C74* extent, Struct_8000A870* hit) {
    Struct_80010804 q;
    hit->unk18 = 3.4028235e38f;
    for (int i = 0; i < 3; i++) {
        if ((*p0)[i] < (*p1)[i]) {
            q.unk24[i] = (*p0)[i] - (*extent)[i];
            q.unk30[i] = (*p1)[i] + (*extent)[i];
        } else {
            q.unk24[i] = (*p1)[i] - (*extent)[i];
            q.unk30[i] = (*p0)[i] + (*extent)[i];
        }
    }
    if (fn_80011A1C(&q.unk24, &q.unk30, &unk0, &unkC)) {
        q.unk4C = hit;
        q.unk0 = *p0;
        q.unkC = *p1;
        fn_sub(&q.unk18, (Struct_80007C74&)*p1, (Struct_80007C74&)*p0);
        q.unk3C = *extent;
        fn_8000F8E8(unk60, &q);
    }
    return 3.4028235e38f != hit->unk18;
}

// 0x8000D864
bool Struct_8000C478::fn_8000D864(const Struct_80007C74* p0, const Struct_80007C74* p1,
                                  const Struct_80007C74* extent, Struct_8000A870* hit,
                                  const Struct_80007BC8* m, const Struct_80007BC8* inv) {
    Struct_80010804 q;
    Struct_80007C74 a;
    Struct_80007C74 b;
    hit->unk18 = 3.4028235e38f;
    fn_transform(&a, (Struct_80007C74&)*p0, inv);
    fn_transform(&b, (Struct_80007C74&)*p1, inv);
    Struct_800059D4 le;
    fn_80007BC8((const Struct_800059D4*)extent, (const float(*)[4])inv, &le);
    Struct_80007C74 c;
    Struct_80007C74 e;
    Struct_80007C74 h;
    fn_sub(&h, b, a);
    h *= 0.5f;
    // The box covering the whole way
    for (int i = 0; i < 3; i++) {
        e[i] = le[i] + fabsf(h[i]);
        c[i] = a[i] + h[i];
    }
    q.unk24 = c - e;
    q.unk30 = c + e;
    if (fn_80011A1C(&q.unk24, &q.unk30, &unk0, &unkC)) {
        q.unk4C = hit;
        q.unk0 = *p0;
        q.unkC = *p1;
        fn_sub(&q.unk18, (Struct_80007C74&)*p1, (Struct_80007C74&)*p0);
        q.unk3C = *extent;
        q.unk48 = m;
        fn_8000F8E8(unk60, &q);
    }
    return 3.4028235e38f != hit->unk18;
}

// 0x8000DBA0
bool Struct_8000C478::fn_8000DBA0(int i, Struct_8000DBA0* out) const {
    Struct_8000E1E8* t = &unk58[i];
    for (int j = 0; j < t->unk6; j++) {
        lbl_803ABA68[j] = unk50[unk54[t->unk4 + j]];
    }
    out->unkC = lbl_803ABA68;
    out->unk0 = unk5C[t->unk2].unk0;
    out->unk10 = t->unk6;
    out->unk18 = t->unk0;
    out->unk14 = fn_material(t->unk0 & 0xFF);
    if (!fn_color((t->unk0 >> 8) & 0x3F, &out->unk1C)) {
        out->unk1C.word = 0xFFFFFFFF;
    }
    return true;
}

// 0x8000DCDC
bool Struct_8000C478::fn_8000DCDC(int i, Struct_8000DBA0* out, const Struct_80007BC8* m) const {
    Struct_8000E1E8* t = &unk58[i];
    for (int j = 0; j < t->unk6; j++) {
        lbl_803ABA68[j] = unk50[unk54[t->unk4 + j]];
        fn_place(&lbl_803ABA68[j], m);
    }
    out->unkC = lbl_803ABA68;
    const Struct_80007C74* n = &unk5C[t->unk2].unk0;
    out->unk0.x = n->x * m->unk0.x + n->y * m->unk10.x + n->z * m->unk20.x;
    out->unk0.y = n->x * m->unk0.y + n->y * m->unk10.y + n->z * m->unk20.y;
    out->unk0.z = n->x * m->unk0.z + n->y * m->unk10.z + n->z * m->unk20.z;
    float len = sqrtf(out->unk0.x * out->unk0.x + out->unk0.y * out->unk0.y +
                      out->unk0.z * out->unk0.z);
    if (len == 0.0f) {
        out->unk0.x = out->unk0.y = out->unk0.z = 0.0f;
    } else {
        float inv = 1.0f / len;
        out->unk0.x *= inv;
        out->unk0.y *= inv;
        out->unk0.z *= inv;
    }
    out->unk10 = t->unk6;
    out->unk18 = t->unk0;
    out->unk14 = fn_material(t->unk0 & 0xFF);
    if (!fn_color((t->unk0 >> 8) & 0x3F, &out->unk1C)) {
        out->unk1C.word = 0xFFFFFFFF;
    }
    return true;
}

// 0x8000E068
void Struct_8000C478::fn_8000E068(const Struct_8000E068* arg, const Struct_80007BC8* m) {
    Struct_8000E068 color = *arg;
    for (int i = 0; i < (int)unk38; i++) {
        int count;
        Struct_80007C74* verts = fn_8000E1E8(i, &count);
        if (!fn_color((unk58[i].unk0 >> 8) & 0x3F, &color)) {
            color = *arg;
        }
        if (m != 0) {
            Struct_80007C74* v = verts;
            for (int j = 0; j < count; j++) {
                fn_place(v, m);
                v++;
            }
        }
        lbl_804E6718(verts, count, &color);
    }
}

// 0x8000E1E8
Struct_80007C74* Struct_8000C478::fn_8000E1E8(int i, int* count) const {
    Struct_8000E1E8* t = &unk58[i];
    for (*count = 0; *count < t->unk6; (*count)++) {
        lbl_803ABA68[*count] = unk50[unk54[t->unk4 + *count]];
    }
    return lbl_803ABA68;
}

// 0x8000E270
void Struct_8000C478::fn_8000E270() {
    // One block for every array, with room to align each of them
    char* p = new char[unk30 * sizeof(Struct_80007C74) + unk34 * sizeof(unsigned short) +
                       unk38 * sizeof(Struct_8000E1E8) + unk3C * sizeof(Struct_8000DCDC) +
                       unk40 * sizeof(Struct_8000E390) + unk44 * sizeof(int) + unk48 * 3 + 0x80];
    unk4C = p;
    p = fn_align(p, 16);
    unk50 = (Struct_80007C74*)p;
    p += unk30 * sizeof(Struct_80007C74);
    p = fn_align(p, 4);
    unk54 = (unsigned short*)p;
    p += unk34 * sizeof(unsigned short);
    p = fn_align(p, 4);
    unk58 = (Struct_8000E1E8*)p;
    p += unk38 * sizeof(Struct_8000E1E8);
    p = fn_align(p, 16);
    unk5C = (Struct_8000DCDC*)p;
    p += unk3C * sizeof(Struct_8000DCDC);
    p = fn_align(p, 16);
    unk60 = (Struct_8000E390*)p;
    p += unk40 * sizeof(Struct_8000E390);
    p = fn_align(p, 4);
    unk64 = (int*)p;
    p += unk44 * sizeof(int);
    p = fn_align(p, 4);
    unk68 = (unsigned char*)p;
}

// 0x8000E390
bool Struct_8000C478::fn_8000E390(const Struct_8000E390* node, const Struct_80007C74* p0,
                                  const Struct_80007C74* p1, const Struct_80007C74* d,
                                  Struct_80009A94<int>* out, bool* hit) {
    if (node->unk18 < -1) {
        int i;
        int count;
        Struct_80007C74* verts;
        Struct_8000DCDC* plane;
        float t;
        Struct_80007C74 p;
        i = -(node->unk18 + 2);
        verts = fn_8000E1E8(i, &count);
        plane = &unk5C[unk58[i].unk2];
        if ((fn_twoSided(&unk58[i]) || fn_dot(*d, plane->unk0) <= 0.0f) &&
            fn_crosses(plane, p0, p1, &t)) {
            p.x = d->x * t + p0->x;
            p.y = d->y * t + p0->y;
            p.z = d->z * t + p0->z;
            if (fn_8001B384(&p, verts, count, &plane->unk0, 0)) {
                *hit = true;
                if (out != 0) {
                    out->fn_80009A94(i);
                } else {
                    return true;
                }
            }
        }
        if (node->unk1A < -1) {
            i = -(node->unk1A + 2);
            verts = fn_8000E1E8(i, &count);
            plane = &unk5C[unk58[i].unk2];
            if ((fn_twoSided(&unk58[i]) || fn_dot(*d, plane->unk0) <= 0.0f) &&
                fn_crosses(plane, p0, p1, &t)) {
                p.x = d->x * t + p0->x;
                p.y = d->y * t + p0->y;
                p.z = d->z * t + p0->z;
                if (fn_8001B384(&p, verts, count, &plane->unk0, 0)) {
                    *hit = true;
                    if (out != 0) {
                        out->fn_80009A94(i);
                    } else {
                        return true;
                    }
                }
            }
        }
        return false;
    }
    Struct_8000E390* a = &unk60[node->unk18];
    Struct_8000E390* b = &unk60[node->unk1A];
    Struct_80007C74 c;
    Struct_80007C74 e;
    a->fn_box(&c, &e);
    bool inA = fn_80007518(&c, &e, p0, p1);
    b->fn_box(&c, &e);
    bool inB = fn_80007518(&c, &e, p0, p1);
    if (inA && inB) {
        if (fn_8000E390(a, p0, p1, d, out, hit)) {
            return true;
        }
        if (fn_8000E390(b, p0, p1, d, out, hit)) {
            return true;
        }
    } else if (inA) {
        if (fn_8000E390(a, p0, p1, d, out, hit)) {
            return true;
        }
    } else if (inB) {
        if (fn_8000E390(b, p0, p1, d, out, hit)) {
            return true;
        }
    }
    return false;
}

// 0x8000EA0C
void Struct_8000C478::fn_8000EA0C(const Struct_8000E390* node, const Struct_80007C74* p0,
                                  const Struct_80007C74* p1, const Struct_80007C74* d,
                                  Struct_8000A870* hit) {
    if (node->unk18 < -1) {
        int i;
        int count;
        Struct_80007C74* verts;
        Struct_8000DCDC* plane;
        float t;
        Struct_80007C74 p;
        // Leaves hold up to two triangles
        {
            i = -(node->unk18 + 2);
            verts = fn_8000E1E8(i, &count);
            plane = &unk5C[unk58[i].unk2];
            if ((fn_twoSided(&unk58[i]) || fn_dot(*d, plane->unk0) <= 0.0f) &&
                fn_crosses(plane, p0, p1, &t) && t < hit->unk18) {
                p.x = d->x * t + p0->x;
                p.y = d->y * t + p0->y;
                p.z = d->z * t + p0->z;
                if (fn_8001B384(&p, verts, count, &plane->unk0, 0)) {
                    hit->unk0.x = plane->unk0.x;
                    hit->unk0.y = plane->unk0.y;
                    hit->unk0.z = plane->unk0.z;
                    hit->unkC.x = p.x;
                    hit->unkC.y = p.y;
                    hit->unkC.z = p.z;
                    hit->unk18 = t;
                    hit->unk1C = i;
                    hit->unk20 = 0;
                }
            }
        }
        if (node->unk1A < -1) {
            i = -(node->unk1A + 2);
            verts = fn_8000E1E8(i, &count);
            plane = &unk5C[unk58[i].unk2];
            if ((fn_twoSided(&unk58[i]) || fn_dot(*d, plane->unk0) <= 0.0f) &&
                fn_crosses(plane, p0, p1, &t) && t < hit->unk18) {
                p.x = d->x * t + p0->x;
                p.y = d->y * t + p0->y;
                p.z = d->z * t + p0->z;
                if (fn_8001B384(&p, verts, count, &plane->unk0, 0)) {
                    hit->unk0.x = plane->unk0.x;
                    hit->unk0.y = plane->unk0.y;
                    hit->unk0.z = plane->unk0.z;
                    hit->unkC.x = p.x;
                    hit->unkC.y = p.y;
                    hit->unkC.z = p.z;
                    hit->unk18 = t;
                    hit->unk1C = i;
                    hit->unk20 = 0;
                }
            }
        }
        return;
    }
    Struct_8000E390* a = &unk60[node->unk18];
    Struct_8000E390* b = &unk60[node->unk1A];
    Struct_80007C74 c;
    Struct_80007C74 e;
    a->fn_box(&c, &e);
    bool inA = fn_80007518(&c, &e, p0, p1);
    b->fn_box(&c, &e);
    bool inB = fn_80007518(&c, &e, p0, p1);
    if (inA && inB) {
        fn_8000EA0C(a, p0, p1, d, hit);
        fn_8000EA0C(b, p0, p1, d, hit);
    } else if (inA) {
        fn_8000EA0C(a, p0, p1, d, hit);
    } else if (inB) {
        fn_8000EA0C(b, p0, p1, d, hit);
    }
}

// 0x8000F02C
bool Struct_8000C478::fn_8000F02C(const Struct_8000E390* node, Struct_8000F02C* q,
                                  Struct_80009A94<int>* out, bool* hit) {
    if (node->unk18 < -1) {
        int i;
        int count;
        Struct_80007C74* verts;
        i = -(node->unk18 + 2);
        verts = fn_8000E1E8(i, &count);
        Struct_80007C74 n = unk5C[unk58[i].unk2].unk0;
        if (q->unk30 != 0) {
            fn_transformPoints(lbl_803ABAE0, verts, count, q->unk30);
            verts = lbl_803ABAE0;
            fn_rotate(&n, q->unk30);
        }
        if (fn_8000638C((const Struct_800059D4*)&q->unk0, (const Struct_800059D4*)&q->unkC,
                        (Struct_800059D4*)&n, (const Struct_800059D4*)verts, count)) {
            *hit = true;
            if (out != 0) {
                out->fn_80009A94(i);
            } else {
                return true;
            }
        }
        if (node->unk1A < -1) {
            i = -(node->unk1A + 2);
            verts = fn_8000E1E8(i, &count);
            Struct_80007C74 n = unk5C[unk58[i].unk2].unk0;
            if (q->unk30 != 0) {
                fn_transformPoints(lbl_803ABAE0, verts, count, q->unk30);
                verts = lbl_803ABAE0;
                fn_rotate(&n, q->unk30);
            }
            if (fn_8000638C((const Struct_800059D4*)&q->unk0, (const Struct_800059D4*)&q->unkC,
                            (Struct_800059D4*)&n, (const Struct_800059D4*)verts, count)) {
                *hit = true;
                if (out != 0) {
                    out->fn_80009A94(i);
                } else {
                    return true;
                }
            }
        }
        return false;
    }
    Struct_8000E390* a = &unk60[node->unk18];
    Struct_8000E390* b = &unk60[node->unk1A];
    bool inA = a->fn_overlaps(&q->unk18, &q->unk24);
    bool inB = b->fn_overlaps(&q->unk18, &q->unk24);
    if (inA && inB) {
        if (fn_8000F02C(a, q, out, hit)) {
            return true;
        }
        if (fn_8000F02C(b, q, out, hit)) {
            return true;
        }
    } else if (inA) {
        if (fn_8000F02C(a, q, out, hit)) {
            return true;
        }
    } else if (inB) {
        if (fn_8000F02C(b, q, out, hit)) {
            return true;
        }
    }
    return false;
}

// 0x8000F8E8
void Struct_8000C478::fn_8000F8E8(const Struct_8000E390* node, Struct_80010804* q) {
    if (node->unk18 < -1) {
        fn_8000FE3C(-(node->unk18 + 2), q);
        if (node->unk1A < -1) {
            fn_8000FE3C(-(node->unk1A + 2), q);
        }
        return;
    }
    Struct_8000E390* a = &unk60[node->unk18];
    Struct_8000E390* b = &unk60[node->unk1A];
    bool inA = fn_80011A1C(&q->unk24, &q->unk30, &a->unk0, &a->unkC);
    bool inB = fn_80011A1C(&q->unk24, &q->unk30, &b->unk0, &b->unkC);
    if (inA && inB) {
        fn_8000F8E8(a, q);
        fn_8000F8E8(b, q);
    } else if (inA) {
        fn_8000F8E8(a, q);
    } else if (inB) {
        fn_8000F8E8(b, q);
    }
}

// 0x8000FE3C
bool Struct_8000C478::fn_8000FE3C(int i, Struct_80010804* q) {
    float t;
    Struct_80007C74 normal;
    int count;
    Struct_80007C74* verts = fn_8000E1E8(i, &count);
    Struct_80007C74 n = unk5C[unk58[i].unk2].unk0;
    if (q->unk48 != 0) {
        fn_transformPoints(lbl_803ABAE0, verts, count, q->unk48);
        verts = lbl_803ABAE0;
        fn_rotate(&n, q->unk48);
        float len = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
        if (len == 0.0f) {
            n.x = n.y = n.z = 0.0f;
        } else {
            float inv = 1.0f / len;
            n.x *= inv;
            n.y *= inv;
            n.z *= inv;
        }
    }
    if (!fn_twoSided(&unk58[i]) && fn_dot(q->unk18, n) > 0.0f) {
        return false;
    }
    if (fn_80006998((const Struct_800059D4*)&q->unk0, (const Struct_800059D4*)&q->unkC,
                    (const Struct_800059D4*)&q->unk3C, (Struct_800059D4*)&n,
                    (const Struct_800059D4*)verts, count, &t, (Struct_800059D4*)&normal) &&
        t < q->unk4C->unk18) {
        // Face the normal against the movement
        if (fn_dot(normal, q->unk18) > 0.0f) {
            q->unk4C->unk0 = -normal;
        } else {
            q->unk4C->unk0 = normal;
        }
        q->unk4C->unk18 = t;
        q->unk4C->unk1C = i;
        fn_along(&q->unk4C->unkC, &q->unk0, &q->unk18, t);
        return true;
    }
    return false;
}

// 0x800103BC
bool Struct_8000C478::fn_800103BC(const Struct_8000E390* node, const Struct_80007C74* c,
                                  const Struct_80007C74* r, Struct_80009A94<int>* out, bool* hit) {
    if (node->unk18 < -1) {
        int i = -(node->unk18 + 2);
        int count;
        Struct_80007C74* verts = fn_8000E1E8(i, &count);
        if (fn_800127BC(c, &unk5C[unk58[i].unk2].unk0, verts, count, r->x)) {
            *hit = true;
            if (out != 0) {
                out->fn_80009A94(i);
            } else {
                return true;
            }
        }
        if (node->unk1A < -1) {
            int i = -(node->unk1A + 2);
            int count;
            Struct_80007C74* verts = fn_8000E1E8(i, &count);
            if (fn_800127BC(c, &unk5C[unk58[i].unk2].unk0, verts, count, r->x)) {
                *hit = true;
                if (out != 0) {
                    out->fn_80009A94(i);
                } else {
                    return true;
                }
            }
        }
        return false;
    }
    Struct_8000E390* a = &unk60[node->unk18];
    Struct_8000E390* b = &unk60[node->unk1A];
    bool inA = a->fn_overlaps(c, r);
    bool inB = b->fn_overlaps(c, r);
    if (inA && inB) {
        if (fn_800103BC(a, c, r, out, hit)) {
            return true;
        }
        if (fn_800103BC(b, c, r, out, hit)) {
            return true;
        }
    } else if (inA) {
        if (fn_800103BC(a, c, r, out, hit)) {
            return true;
        }
    } else if (inB) {
        if (fn_800103BC(b, c, r, out, hit)) {
            return true;
        }
    }
    return false;
}

// 0x80010804
void Struct_8000C478::fn_80010804(const Struct_8000E390* node, Struct_80010804* q) {
    if (node->unk18 < -1) {
        fn_80010D58(-(node->unk18 + 2), q);
        if (node->unk1A < -1) {
            fn_80010D58(-(node->unk1A + 2), q);
        }
        return;
    }
    Struct_8000E390* a = &unk60[node->unk18];
    Struct_8000E390* b = &unk60[node->unk1A];
    bool inA = fn_80011A1C(&q->unk24, &q->unk30, &a->unk0, &a->unkC);
    bool inB = fn_80011A1C(&q->unk24, &q->unk30, &b->unk0, &b->unkC);
    if (inA && inB) {
        fn_80010804(a, q);
        fn_80010804(b, q);
    } else if (inA) {
        fn_80010804(a, q);
    } else if (inB) {
        fn_80010804(b, q);
    }
}

// 0x80010D58
bool Struct_8000C478::fn_80010D58(int i, Struct_80010804* q) {
    float t;
    Struct_80007C74 normal;
    int count;
    Struct_80007C74* verts = fn_8000E1E8(i, &count);
    Struct_80007C74 n = unk5C[unk58[i].unk2].unk0;
    if (q->unk48 != 0) {
        fn_transformPoints(lbl_803ABAE0, verts, count, q->unk48);
        verts = lbl_803ABAE0;
        fn_rotate(&n, q->unk48);
    }
    if (!fn_twoSided(&unk58[i]) && fn_dot(q->unk18, n) > 0.0f) {
        return false;
    }
    if (fn_800128F4((const Struct_800059D4*)&q->unk0, (const Struct_800059D4*)&q->unkC,
                    (const Struct_800059D4*)&n, (const Struct_800059D4*)verts, count, &t,
                    (Struct_800059D4*)&normal,
                    q->unk3C.x) &&
        t < q->unk4C->unk18) {
        // Face the normal against the movement
        if (fn_dot(normal, q->unk18) > 0.0f) {
            q->unk4C->unk0 = -normal;
        } else {
            q->unk4C->unk0 = normal;
        }
        q->unk4C->unk18 = t;
        q->unk4C->unk1C = i;
        fn_along(&q->unk4C->unkC, &q->unk0, &q->unk18, t);
        return true;
    }
    return false;
}
