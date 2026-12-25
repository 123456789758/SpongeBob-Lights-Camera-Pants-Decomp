#ifndef ENGINE_UNK_80008514_H
#define ENGINE_UNK_80008514_H

#include "engine/physics/unk_80009DAC.h"
#include "engine/memory/unk_8009597C.h"

// The spatial index of collidable objects (unk_80008514.cpp) and its parts. Placeholder names
// throughout.

// Which objects a query wants: unk0 stamps the objects seen (so each is reported once), unk4 is a
// mask tested against one of the objects' masks, picked by unk8 and unk9
struct Struct_80009BF8 {
    unsigned int unk0;
    int unk4;
    bool unk8;
    bool unk9;
};

struct Struct_80009BD8;

// A link in a hash chain
struct Struct_800098DC {
    Struct_80009BD8* unk0;
};

// An object's entry: in a hash chain and in a tree node's list
struct Struct_80009BD8 : Struct_800098DC, Struct_80008A8C {
    Struct_80009DAC* fn_80009BD8() { return unkC; }
    Struct_80007C74* fn_80009BE0() { return &unkC->unk3C; }
    Struct_80007C74* fn_80009BEC() { return &unkC->unk30; }

    // Whether the object passes the filter (false if the query has already seen it)
    bool fn_80009BF8(const Struct_80009BF8* f) {
        // NON-MATCHING: the last mask test's and takes its operands in the other order (and so in
        // the box query, which inlines this)
        if (unkC->unk54 == f->unk0) {
            return false;
        }
        unkC->unk54 = f->unk0;
        if (f->unk9) {
            return (f->unk4 & unkC->unk58) > 0;
        }
        if (f->unk8) {
            return (f->unk4 & (unkC->unk5C | unkC->unk60)) > 0;
        }
        return (f->unk4 & unkC->unk5C) > 0;
    }

    Struct_80009DAC* unkC;
};

// An iterator over the entries in a list
struct Struct_80009A84 {
    Struct_80009A84() {
        unk0 = 0;
        unk4 = 0;
    }
    Struct_80009A84(Struct_80008A8C* head) {
        unk0 = static_cast<Struct_80009BD8*>(head->unk0);
        unk4 = head;
    }
    // Through a copy of this: the original takes the iterator's address somewhere here, which keeps
    // the queries' iterators on the stack
    Struct_80009A84& operator=(const Struct_80009A84& it) {
        Struct_80009A84* p = this;
        p->unk0 = it.unk0;
        p->unk4 = it.unk4;
        return *p;
    }
    bool fn_800099FC() { return unk4 != 0 && static_cast<Struct_80008A8C*>(unk0) != unk4; }
    void operator++() { unk0 = static_cast<Struct_80009BD8*>(unk0->Struct_80008A8C::unk0); }
    Struct_80009BD8* operator*() { return unk0; }

    Struct_80009BD8* unk0;
    Struct_80008A8C* unk4;
};

// A k-d tree node: split along axis unk0 (-1 for a leaf) at unk4, with the halves above (unk8) and
// below (unkC), and the entries that straddle the split
struct Struct_80009C98 {
    // Makes n (if any) an empty leaf
    static void fn_80009C98(Struct_80009C98* n) {
        if (n != 0) {
            n->unk10.unk0 = &n->unk10;
            n->unk10.unk4 = &n->unk10;
            n->unkC = 0;
            n->unk8 = 0;
            n->unk4 = 0.0f;
            n->unk0 = -1;
        }
    }

    void fn_80009C98_add(Struct_80009BD8* e) {
        e->Struct_80008A8C::unk4 = &unk10;
        e->Struct_80008A8C::unk0 = unk10.unk0;
        unk10.unk0->unk4 = e;
        unk10.unk0 = e;
    }

    int unk0;
    float unk4;
    Struct_80009C98* unk8;
    Struct_80009C98* unkC;
    Struct_80008A8C unk10;
};

// A query: a box (min, max) or a segment (start, end), the filter, and where the results go
struct Struct_80008888 {
    Struct_80007C74 unk0;
    Struct_80007C74 unkC;
    const Struct_80009BF8* unk18;
    Struct_80009A94<Struct_80009DAC*>* unk1C;
};

// The k-d tree
struct Struct_80008B68 {
    Struct_80008B68(const Struct_80007C74& min, const Struct_80007C74& max, int maxDepth,
                    float minSize);
    ~Struct_80008B68();
    bool fn_80008888(const Struct_80007C74* start, const Struct_80007C74* end,
                     const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out);
    bool fn_80008914(const Struct_80007C74* center, const Struct_80007C74* extent,
                     const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out);
    bool fn_800089B8(Struct_80009BD8* e);
    bool fn_80008A8C(Struct_80009BD8* e);
    bool fn_80008AAC(Struct_80009BD8* e);
    void fn_80008C3C(Struct_80009C98* node, const Struct_80007C74& min, const Struct_80007C74& max,
                     int depth, int maxDepth, float minSize);
    void fn_800090C4(Struct_80009C98* node, Struct_80008888* q);
    void fn_80009588(Struct_80009C98* node, Struct_80008888* q);

    // Puts entry e (center c, half extents ext) in the node it belongs in: the deepest one whose
    // split it straddles, or a leaf. Like fn_80008AAC, but it links e in through the list head.
    void fn_80008AAC_add(const Struct_80007C74& ext, const Struct_80007C74& c, Struct_80009BD8* e) {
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

    static void fn_80008A8C_unlink(Struct_80009BD8* e) {
        e->Struct_80008A8C::unk0->unk4 = e->Struct_80008A8C::unk4;
        e->Struct_80008A8C::unk4->unk0 = e->Struct_80008A8C::unk0;
    }

    Struct_80009C98* unk0;
    Struct_80095A70 unk4;
};

// A hash table of entries, keyed (and kept in order within each chain) by their object's address
struct Struct_80009818 {
    Struct_80009818(int size);
    ~Struct_80009818();
    Struct_80009BD8* fn_800098DC(Struct_80009BD8* e);
    Struct_80009BD8* fn_80009948(Struct_80009BD8* e);
    Struct_80009BD8* fn_800099A8(Struct_80009DAC* const& key);

    Struct_80009BD8** unk0;
    int unk4;
    unsigned int unk8;
};

// A free list over a pool of blocks of one size (a freed block's first word links it to the next):
// the spatial index's entries, the script parts (unk_80046EA8.cpp)
struct Struct_800087C8 {
    Struct_800087C8(int size, int count) : unk4(size, count) { unk0 = 0; }
    ~Struct_800087C8() {
        unk0 = 0;
        unk4.fn_80095B54();
    }

    void* fn_alloc() {
        void* p = unk0;
        if (p != 0) {
            unk0 = *(void**)p;
        } else {
            p = unk4.fn_80095BC8();
        }
        return p;
    }

    void fn_free(void* p) {
        if (p != 0) {
            *(void**)p = unk0;
            unk0 = p;
        }
    }

    void* unk0;
    Struct_80095A70 unk4;
};

// The spatial index (kept in the world's list through the link it starts with)
class Struct_80008514 : public Struct_80008A8C {
public:
    Struct_80008514(int unk30, const Struct_80007C74& min, const Struct_80007C74& max);
    virtual ~Struct_80008514();
    virtual void fn_80008644(Struct_80009DAC* o);
    virtual bool fn_800086C0(Struct_80009DAC* o);
    virtual bool fn_80008738(Struct_80009DAC* o);
    virtual bool fn_80008780(const Struct_80007C74* center, const Struct_80007C74* extent,
                             const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out);
    virtual bool fn_800087A4(const Struct_80007C74* start, const Struct_80007C74* end,
                             const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out);

    Struct_80009818 unkC;
    Struct_800087C8 unk18;
    int unk30;
    Struct_80008B68 unk34;
};

#endif
