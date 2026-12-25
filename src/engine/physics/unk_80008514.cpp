// The file name is made up (the original's isn't known).
// A spatial index of collidable objects: a hash table from object to entry, and a k-d tree whose
// nodes list the entries straddling their split (or lying in a leaf). Objects are added, removed and
// re-sorted after moving; queries collect the objects (passing a filter) touching a box or a
// segment. The names are made up.
// NON-MATCHING: 5 of 43 functions still differ slightly (each has a note); 4 more differ only in
// their literal pools' names. This file also emits a weak copy of the vector's default constructor,
// which the original calls in unk_80007BC8.cpp (see below).
#include <cstring>
#include "engine/physics/unk_80008514.h"

// In this file the vector's default constructor is known (and inlined); unk_80007BC8.cpp has the
// copy that's linked.
inline Struct_80007C74::Struct_80007C74() {}

bool fn_80007518(const Struct_80007C74* center, const Struct_80007C74* extent,
                 const Struct_80007C74* p0, const Struct_80007C74* p1);

Struct_80008514::Struct_80008514(int unk30, const Struct_80007C74& min,
                                 const Struct_80007C74& max)
    : unkC(0x40), unk18(sizeof(Struct_80009BD8), 0x18), unk34(min, max, 7, 2.5f) {
    this->unk30 = unk30;
}

Struct_80008514::~Struct_80008514() {}

// Adds object o
void Struct_80008514::fn_80008644(Struct_80009DAC* o) {
    Struct_80009BD8* e = static_cast<Struct_80009BD8*>(unk18.fn_alloc());
    e->unkC = o;
    unkC.fn_800098DC(e);
    unk34.fn_80008AAC(e);
}

// Removes object o
bool Struct_80008514::fn_800086C0(Struct_80009DAC* o) {
    Struct_80009BD8* e = unkC.fn_800099A8(o);
    unkC.fn_80009948(e);
    unk34.fn_80008A8C(e);
    unk18.fn_free(e);
    return true;
}

// Re-sorts object o after it's moved
bool Struct_80008514::fn_80008738(Struct_80009DAC* o) {
    Struct_80009BD8* e = unkC.fn_800099A8(o);
    return unk34.fn_800089B8(e);
}

// The objects passing f in the box (center, half extents), added to out; true if there were any
bool Struct_80008514::fn_80008780(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out) {
    return unk34.fn_80008914(center, extent, f, out);
}

// The objects passing f touching the segment (start, end), added to out; true if there were any
bool Struct_80008514::fn_800087A4(const Struct_80007C74* start, const Struct_80007C74* end,
                                  const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out) {
    return unk34.fn_80008888(start, end, f, out);
}

Struct_80008B68::~Struct_80008B68() {}

bool Struct_80008B68::fn_80008888(const Struct_80007C74* start, const Struct_80007C74* end,
                                  const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out) {
    Struct_80008888 q;
    q.unk0 = *start;
    q.unkC = *end;
    q.unk18 = f;
    q.unk1C = out;
    unsigned int n = out->unk4;
    fn_800090C4(unk0, &q);
    return out->unk4 > n;
}

bool Struct_80008B68::fn_80008914(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out) {
    Struct_80008888 q;
    q.unk0 = *center - *extent;
    q.unkC = *center + *extent;
    q.unk18 = f;
    q.unk1C = out;
    unsigned int n = out->unk4;
    fn_80009588(unk0, &q);
    return out->unk4 > n;
}

bool Struct_80008B68::fn_800089B8(Struct_80009BD8* e) {
    fn_80008A8C_unlink(e);
    fn_80008AAC_add(*e->fn_80009BE0(), *e->fn_80009BEC(), e);
    return true;
}

bool Struct_80008B68::fn_80008A8C(Struct_80009BD8* e) {
    fn_80008A8C_unlink(e);
    return true;
}

// Puts entry e in the node it belongs in
bool Struct_80008B68::fn_80008AAC(Struct_80009BD8* e) {
    // NON-MATCHING: ends with an extra (unreachable) blr, and the split value and extent swap float
    // registers
    const Struct_80007C74* c = e->fn_80009BEC();
    const Struct_80007C74* ext = e->fn_80009BE0();
    Struct_80009C98* n = unk0;
    for (;;) {
        bool below = (*c)[n->unk0] - (*ext)[n->unk0] < n->unk4;
        bool above = (*c)[n->unk0] + (*ext)[n->unk0] >= n->unk4;
        if (n->unk0 == -1 || (below && above)) {
            n->fn_80009C98_add(e);
            return true;
        }
        n = above ? n->unk8 : n->unkC;
    }
}

void fn_80008B64() {}

Struct_80008B68::Struct_80008B68(const Struct_80007C74& min, const Struct_80007C74& max,
                                 int maxDepth, float minSize)
    : unk4(sizeof(Struct_80009C98), 0x40) {
    unk0 = (Struct_80009C98*)unk4.fn_80095BC8();
    Struct_80009C98::fn_80009C98(unk0);
    fn_80008C3C(unk0, min, max, 1, maxDepth, minSize);
}

// Splits node (covering min to max) across its longest axis, down to maxDepth levels or cells
// minSize across
inline void Struct_80008B68::fn_80008C3C(Struct_80009C98* node, const Struct_80007C74& min,
                                         const Struct_80007C74& max, int depth, int maxDepth,
                                         float minSize) {
    Struct_80007C74 d = max - min;
    Struct_80007C74 lo;
    Struct_80007C74 hi;
    int axis = d.fn_80009D00();
    float len = d[axis];
    if (len < minSize || depth >= maxDepth) {
        return;
    }
    node->unk0 = axis;
    node->unk4 = 0.5f * len + min[axis];
    lo = min;
    hi = max;
    hi[axis] = node->unk4;
    node->unkC = (Struct_80009C98*)unk4.fn_80095BC8();
    Struct_80009C98::fn_80009C98(node->unkC);
    fn_80008C3C(node->unkC, lo, hi, depth + 1, maxDepth, minSize);
    lo = min;
    hi = max;
    lo[axis] = node->unk4;
    node->unk8 = (Struct_80009C98*)unk4.fn_80095BC8();
    Struct_80009C98::fn_80009C98(node->unk8);
    fn_80008C3C(node->unk8, lo, hi, depth + 1, maxDepth, minSize);
}

// Collects the objects passing the filter touching the segment, from node down
inline void Struct_80008B68::fn_800090C4(Struct_80009C98* node, Struct_80008888* q) {
    // NON-MATCHING: the filter's and (see fn_80009BF8); the segment test's two box pointers are
    // computed in the other order; and the inner copies pass the iterator temporary to operator= by
    // the constructor's result, not its address
    while (node != 0) {
        Struct_80009A84 it;
        for (it = Struct_80009A84(&node->unk10); it.fn_800099FC(); ++it) {
            Struct_80009BD8* e = *it;
            if (e->fn_80009BF8(q->unk18) &&
                fn_80007518(e->fn_80009BEC(), e->fn_80009BE0(), &q->unk0, &q->unkC)) {
                q->unk1C->fn_80009A94(e->fn_80009BD8());
            }
        }
        if (node->unk0 == -1) {
            return;
        }
        float a = q->unk0[node->unk0] - node->unk4;
        float b = q->unkC[node->unk0] - node->unk4;
        if (a > 1e-6f && b > 1e-6f) {
            node = node->unk8;
        } else if (a < -1e-6f && b < -1e-6f) {
            node = node->unkC;
        } else {
            fn_800090C4(node->unk8, q);
            fn_800090C4(node->unkC, q);
            return;
        }
    }
}

// Whether object o's box overlaps the query box
static inline bool fn_80009588_overlap(Struct_80009DAC* o, Struct_80008888* q) {
    if (o->unk30.x - o->unk3C.x > q->unkC.x || o->unk30.x + o->unk3C.x < q->unk0.x) {
        return false;
    }
    if (o->unk30.y - o->unk3C.y > q->unkC.y || o->unk30.y + o->unk3C.y < q->unk0.y) {
        return false;
    }
    if (o->unk30.z - o->unk3C.z > q->unkC.z || o->unk30.z + o->unk3C.z < q->unk0.z) {
        return false;
    }
    return true;
}

// Collects the objects passing the filter in the box, from node down
void Struct_80008B68::fn_80009588(Struct_80009C98* node, Struct_80008888* q) {
    // NON-MATCHING: only the inlined filter's and (see fn_80009BF8)
    Struct_80009A84 it;
    for (it = Struct_80009A84(&node->unk10); it.fn_800099FC(); ++it) {
        Struct_80009BD8* e = *it;
        if (e->fn_80009BF8(q->unk18) && fn_80009588_overlap(e->fn_80009BD8(), q)) {
            q->unk1C->fn_80009A94(e->fn_80009BD8());
        }
    }
    if (node->unk0 != -1) {
        bool below = q->unk0[node->unk0] < node->unk4;
        bool above = q->unkC[node->unk0] >= node->unk4;
        if (below) {
            fn_80009588(node->unkC, q);
        }
        if (above) {
            fn_80009588(node->unk8, q);
        }
    }
}

Struct_80009818::Struct_80009818(int size) {
    unk8 = size;
    unk0 = new Struct_80009BD8*[size];
    int i = unk8;
    while (i-- != 0) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

Struct_80009818::~Struct_80009818() {
    delete[] unk0;
}

// Adds e; if its object is already in, returns that entry instead
Struct_80009BD8* Struct_80009818::fn_800098DC(Struct_80009BD8* e) {
    unsigned int key = (unsigned int)e->unkC;
    Struct_80009BD8* cur;
    Struct_80009BD8** p = &unk0[(unk8 - 1) & (key >> 2)];
    while ((cur = *p) != 0) {
        int d = key - (unsigned int)cur->unkC;
        if (d == 0) {
            return cur;
        }
        if (d < 0) {
            break;
        }
        p = &cur->Struct_800098DC::unk0;
    }
    e->Struct_800098DC::unk0 = cur;
    *p = e;
    unk4++;
    return 0;
}

// Takes e out; returns it, or 0 if it isn't in
Struct_80009BD8* Struct_80009818::fn_80009948(Struct_80009BD8* e) {
    Struct_80009BD8** p = &unk0[(unk8 - 1) & ((unsigned int)e->unkC >> 2)];
    Struct_80009BD8* cur;
    while ((cur = *p) != 0) {
        if (e == cur) {
            *p = e->Struct_800098DC::unk0;
            unk4--;
            return e;
        }
        p = &cur->Struct_800098DC::unk0;
    }
    return 0;
}

// The entry for object key, or 0
Struct_80009BD8* Struct_80009818::fn_800099A8(Struct_80009DAC* const& key) {
    // NON-MATCHING: the bucket index's and takes its operands in the other order
    unsigned int k = (unsigned int)key;
    Struct_80009BD8* cur = unk0[(k >> 2) & (unk8 - 1)];
    while (cur != 0) {
        int d = (unsigned int)cur->unkC - k;
        if (d == 0) {
            return cur;
        }
        if (d > 0) {
            return 0;
        }
        cur = cur->Struct_800098DC::unk0;
    }
    return 0;
}
