#ifndef ENGINE_UNK_80008B68_H
#define ENGINE_UNK_80008B68_H

#include "engine/physics/unk_80009BD8.h"
#include "engine/physics/unk_80009A84.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_800A61E8.h"

bool fn_80007518(const Struct_80007C74* center, const Struct_80007C74* extent,
                 const Struct_80007C74* p0, const Struct_80007C74* p1);

// A k-d tree node: split along axis unk0 (-1 for a leaf) at unk4, with the halves above (unk8) and
// below (unkC), and the entries that straddle the split
struct Struct_80009C98 {
    Struct_80009C98() {
        unk10.unk0 = &unk10;
        unk10.unk4 = &unk10;
        unkC = 0;
        unk8 = 0;
        unk4 = 0.0f;
        unk0 = -1;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ Struct_80009C98* unk8;
    /* 0x0C */ Struct_80009C98* unkC;
    /* 0x10 */ Struct_80008A8C unk10;
};

// A query: a box (min, max) or a segment (start, end), the filter, and where the results go
struct Struct_80008888 {
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ const Struct_80009BF8* unk18;
    /* 0x1C */ Struct_80009A94<Struct_80009DAC*>* unk1C;
};

// The k-d tree
template <class T>
struct Struct_80008B68 {
    Struct_80008B68(const Struct_80007C74& min, const Struct_80007C74& max, int maxDepth,
                    float minSize);
    ~Struct_80008B68();
    bool fn_80008AAC(T* e);
    bool fn_80008A8C(T* e);
    bool fn_800089B8(T* e);
    bool fn_80008914(const Struct_80007C74* center, const Struct_80007C74* extent,
                     const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out);
    bool fn_80008888(const Struct_80007C74* start, const Struct_80007C74* end,
                     const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out);
    void fn_80008C3C(Struct_80009C98* node, const Struct_80007C74& min, const Struct_80007C74& max,
                     int depth, int maxDepth, float minSize);
    void fn_80009588(Struct_80009C98* node, Struct_80008888* q);
    void fn_800090C4(Struct_80009C98* node, Struct_80008888* q);

    // Puts entry e (center c, half extents ext) in the node it belongs in: the deepest one whose
    // split it straddles, or a leaf. Like fn_80008AAC, but it links e in through the list head.
    void fn_80008AAC_add(const Struct_80007C74& ext, const Struct_80007C74& c, T* e) {
        Struct_80009C98* n = unk0;
        for (;;) {
            bool below = c[n->unk0] - ext[n->unk0] < n->unk4;
            bool above = c[n->unk0] + ext[n->unk0] >= n->unk4;
            if (n->unk0 == -1 || (below && above)) {
                Struct_80008A8C* head = &n->unk10;
                e->Struct_80008A8C::unk4 = head;
                e->Struct_80008A8C::unk0 = head->unk0;
                head->unk0->unk4 = e;
                head->unk0 = e;
                return;
            }
            n = above ? n->unk8 : n->unkC;
        }
    }

    // Puts entry e at the front of n's list
    static void fn_link(Struct_80009C98* n, T* e) {
        e->Struct_80008A8C::unk4 = &n->unk10;
        e->Struct_80008A8C::unk0 = n->unk10.unk0;
        n->unk10.unk0->unk4 = e;
        n->unk10.unk0 = e;
    }

    static void fn_80008A8C_unlink(T* e) {
        e->Struct_80008A8C::unk0->unk4 = e->Struct_80008A8C::unk4;
        e->Struct_80008A8C::unk4->unk0 = e->Struct_80008A8C::unk0;
    }

    /* 0x00 */ Struct_80009C98* unk0;
    /* 0x04 */ Struct_80095A70 unk4;
};

// 0x80008830
template <class T>
Struct_80008B68<T>::~Struct_80008B68() {}

// 0x80008888
template <class T>
bool Struct_80008B68<T>::fn_80008888(const Struct_80007C74* start, const Struct_80007C74* end,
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

// 0x80008914
template <class T>
bool Struct_80008B68<T>::fn_80008914(const Struct_80007C74* center, const Struct_80007C74* extent,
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

// 0x800089B8
template <class T>
bool Struct_80008B68<T>::fn_800089B8(T* e) {
    fn_80008A8C_unlink(e);
    fn_80008AAC_add(*e->fn_80009BE0(), *e->fn_80009BEC(), e);
    return true;
}

// 0x80008A8C
template <class T>
bool Struct_80008B68<T>::fn_80008A8C(T* e) {
    fn_80008A8C_unlink(e);
    return true;
}

// 0x80008AAC
// Puts entry e in the node it belongs in
template <class T>
bool Struct_80008B68<T>::fn_80008AAC(T* e) {
    const Struct_80007C74* c = e->fn_80009BEC();
    const Struct_80007C74* ext = e->fn_80009BE0();
    Struct_80009C98* n = unk0;
    for (;;) {
        float mid = (*c)[n->unk0];
        float half = (*ext)[n->unk0];
        bool below = mid - half < n->unk4;
        bool above = mid + half >= n->unk4;
        if (n->unk0 == -1 || (below && above)) {
            fn_link(n, e);
            return true;
        }
        n = above ? n->unk8 : n->unkC;
    }
}

// 0x80008B68
template <class T>
Struct_80008B68<T>::Struct_80008B68(const Struct_80007C74& min, const Struct_80007C74& max,
                                    int maxDepth, float minSize)
    : unk4(sizeof(Struct_80009C98), 0x40) {
    unk0 = (Struct_80009C98*)unk4.fn_80095BC8();
    fn_construct(unk0);
    fn_80008C3C(unk0, min, max, 1, maxDepth, minSize);
}

// 0x80008C3C
// Splits node (covering min to max) across its longest axis, down to maxDepth levels or cells
// minSize across
template <class T>
void Struct_80008B68<T>::fn_80008C3C(Struct_80009C98* node, const Struct_80007C74& min,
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
    fn_construct(node->unkC);
    fn_80008C3C(node->unkC, lo, hi, depth + 1, maxDepth, minSize);
    lo = min;
    hi = max;
    lo[axis] = node->unk4;
    node->unk8 = (Struct_80009C98*)unk4.fn_80095BC8();
    fn_construct(node->unk8);
    fn_80008C3C(node->unk8, lo, hi, depth + 1, maxDepth, minSize);
}

// 0x800090C4
// Collects the objects passing the filter touching the segment, from node down
template <class T>
void Struct_80008B68<T>::fn_800090C4(Struct_80009C98* node, Struct_80008888* q) {
    while (node != 0) {
        Struct_80009A84<T> it;
        Struct_80009A84<T> first(&node->unk10);
        for (it = first; it.fn_800099FC(); ++it) {
            T* e = *it;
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
inline bool fn_80009588_overlap(Struct_80009DAC* o, Struct_80008888* q) {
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

// 0x80009588
// Collects the objects passing the filter in the box, from node down
template <class T>
void Struct_80008B68<T>::fn_80009588(Struct_80009C98* node, Struct_80008888* q) {
    Struct_80009A84<T> it;
    for (it = Struct_80009A84<T>(&node->unk10); it.fn_800099FC(); ++it) {
        T* e = *it;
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

#endif
