#ifndef ENGINE_UNK_80013D40_H
#define ENGINE_UNK_80013D40_H

#include "engine/physics/unk_80008514.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_8000B398.h"
#include "engine/physics/unk_8000BE94.h"

// The collision world (unk_80013D40.cpp) and the hash table it keys its spatial indexes by.
// Placeholder names throughout.

// Room for a table's node
static inline void* fn_nodeAlloc(unsigned int size) { return fn_800959F4(size, 0); }

// A hash table: a power-of-two number of buckets, each a chain of nodes from the engine heap kept in
// key order
template <class K, class V>
struct Struct_8001B084 {
    struct Node {
        /* 0x00 */ K unk0;
        V unk4;
        Node* unk8;
    };

    Struct_8001B084(unsigned int size);
    ~Struct_8001B084();
    // The value stored under key (0 if none)
    V* fn_8001B14C(const K& key);
    // Takes out the node for key (false if there is none)
    bool fn_8001B1A8(const K& key);
    // Adds a node for key (false if there is one already)
    bool fn_8001B238(const K& key, const V& value);
    // Frees every node
    void fn_8001B308();

    /* 0x00 */ Node** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
};

// 0x8001B084
template <class K, class V>
Struct_8001B084<K, V>::Struct_8001B084(unsigned int size) {
    unk8 = size;
    unk0 = new Node*[size];
    int i = unk8;
    while (i-- != 0) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x8001B0F4
template <class K, class V>
Struct_8001B084<K, V>::~Struct_8001B084() {
    fn_8001B308();
    delete[] unk0;
}

// 0x8001B14C
template <class K, class V>
V* Struct_8001B084<K, V>::fn_8001B14C(const K& key) {
    Node** p = &unk0[(unk8 - 1) & key];
    Node* cur;
    while ((cur = *p) != 0) {
        int d = cur->unk0 - key;
        if (d == 0) {
            return &cur->unk4;
        }
        if (d > 0) {
            return 0;
        }
        p = &cur->unk8;
    }
    return 0;
}

// 0x8001B1A8
template <class K, class V>
bool Struct_8001B084<K, V>::fn_8001B1A8(const K& key) {
    Node** p = &unk0[(unk8 - 1) & key];
    Node* cur;
    while ((cur = *p) != 0) {
        int d = cur->unk0 - key;
        if (d == 0) {
            unk4--;
            cur = *p;
            *p = cur->unk8;
            fn_80095A24(cur);
            return true;
        }
        if (d > 0) {
            return false;
        }
        p = &cur->unk8;
    }
    return false;
}

// 0x8001B238
template <class K, class V>
bool Struct_8001B084<K, V>::fn_8001B238(const K& key, const V& value) {
    Node** p = &unk0[(unk8 - 1) & key];
    Node* cur;
    while ((cur = *p) != 0) {
        int d = key - cur->unk0;
        if (d == 0) {
            return false;
        }
        if (d < 0) {
            break;
        }
        p = &cur->unk8;
    }
    Node* n = (Node*)fn_nodeAlloc(sizeof(Node));
    n->unk0 = key;
    n->unk4 = value;
    n->unk8 = *p;
    *p = n;
    unk4++;
    return true;
}

// 0x8001B308
template <class K, class V>
void Struct_8001B084<K, V>::fn_8001B308() {
    int i = unk8;
    while (i-- != 0) {
        Node* n = unk0[i];
        while (n != 0) {
            Node* next = n->unk8;
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}

// A list head (empty while it points at itself)
struct Struct_80013D40 : Struct_80008A8C {
    Struct_80013D40() {
        unk0 = this;
        unk4 = this;
    }
    // Adds l at the end
    void fn_append(Struct_80008A8C* l) {
        l->unk4 = unk4;
        l->unk0 = this;
        unk4->unk0 = l;
        unk4 = l;
    }
};

// The collision world: spatial indexes (each under a key), the objects in them, and the queries and
// moves against them. A game class derives from it and picks which indexes a query searches.
class Struct_800146B8 {
public:
    Struct_800146B8();

    // Runs a frame's collisions (only while locked)
    virtual bool fn_80016304();
    // Collects (in unk48) the indexes under key for a segment and for a box
    virtual bool fn_8001F04C(unsigned int key, const Struct_80007C74* p0, const Struct_80007C74* p1) = 0;
    virtual bool fn_8001F248(unsigned int key, const Struct_80007C74* center,
                         const Struct_80007C74* extent) = 0;
    // Whether o (moved from old) needs new indexes: if so, gives their keys and how many
    virtual bool fn_8001F3D0(unsigned int key, const Struct_80007C74* old,
                         const Struct_80007C74* center, const Struct_80007C74* extent,
                         unsigned int* keys, int* count) = 0;
    // Told that o was added (added true) or placed
    virtual bool fn_8001F720(Struct_80009DAC* o, bool added) = 0;
    // 0x8001B080
    virtual void fn_8001B080() {}
    // Moves o the way its mode (unk10) says
    virtual bool fn_80016474(Struct_80009DAC* o, int mode);
    virtual ~Struct_800146B8() = 0;

    // Unlocks and locks the world (objects and indexes change only while it's unlocked)
    bool fn_80014060();
    bool fn_80014084();
    // Adds an index under key covering min to max, and takes it out
    bool fn_800140A8(unsigned int key, const Struct_80007C74& min, const Struct_80007C74& max);
    bool fn_80014184(unsigned int key);
    // Adds o to the indexes under key (only that one if direct)
    bool fn_80014234(Struct_80009DAC* o, unsigned int key, bool direct);
    // Adds o, moved to a free spot first if it's a sphere or a box (pad grows it while looking)
    bool fn_80014390(Struct_80009DAC* o, const Struct_80007C74* pad, unsigned int key);
    // Forgets what an object stands on
    void fn_clearGround();
    // Takes o out
    bool fn_800145E8(Struct_80009DAC* o);
    // Tells the world that o moved (it's added to the moved list for its kind, once a frame)
    void fn_800146B8(Struct_80009DAC* o);
    // Takes o out of the moved lists
    void fn_800147D0(Struct_80009DAC* o);
    // Clears the indexes to search
    void fn_80014990();
    // Adds the index under key to those to search
    Struct_80008514* fn_800149DC(unsigned int key);

    // The objects passing mask in the box (center, half extents), added to out
    bool fn_80014A6C(const Struct_80007C74* center, const Struct_80007C74* extent,
                     Struct_80009A94<Struct_80009DAC*>* out, int mask, unsigned int key, bool b9,
                     bool b8);
    bool fn_segmentQuery(const Struct_80007C74* p0, const Struct_80007C74* p1,
                         Struct_80009A94<Struct_80009DAC*>* out, int mask, unsigned int key, bool b9,
                         bool b8);
    // Whether anything passing mask touches the point (with a radius) or the box; the second
    // forms also give what it was
    bool fn_80014B50(float radius, const Struct_80007C74* p, int mask, unsigned int key);
    bool fn_80014C88(float radius, const Struct_80007C74* p, int mask, unsigned int key,
                     Struct_80009DAC** hit);
    bool fn_80014DC8(const Struct_80007C74* center, const Struct_80007C74* extent, int mask,
                     unsigned int key);
    bool fn_80014EEC(const Struct_80007C74* center, const Struct_80007C74* extent, int mask,
                     unsigned int key, Struct_80009DAC** hit);
    // The first hit along a segment, a swept sphere and a swept box
    bool fn_80015018(const Struct_80007C74* p0, const Struct_80007C74* p1, Struct_8000A870* hit,
                     int mask, unsigned int key);
    bool fn_80015144(float radius, const Struct_80007C74* p0, const Struct_80007C74* p1,
                     Struct_8000A870* hit, int mask, unsigned int key);
    bool fn_800153B4(const Struct_80007C74* p0, const Struct_80007C74* p1,
                     const Struct_80007C74* extent, Struct_8000A870* hit, int mask,
                     unsigned int key);
    // The tests behind those, over the objects found
    bool fn_80015610(float radius, const Struct_80007C74* p, Struct_80009A94<Struct_80009DAC*>* in);
    bool fn_800156C0(float radius, const Struct_80007C74* p, Struct_80009A94<Struct_80009DAC*>* in,
                     Struct_80009DAC** hit);
    bool fn_8001576C(const Struct_80007C74* center, const Struct_80007C74* extent,
                     Struct_80009A94<Struct_80009DAC*>* in);
    bool fn_800157FC(const Struct_80007C74* center, const Struct_80007C74* extent,
                     Struct_80009A94<Struct_80009DAC*>* in, Struct_80009DAC** hit);
    bool fn_800158A0(const Struct_80007C74* p0, const Struct_80007C74* p1, Struct_8000A870* hit,
                     Struct_80009A94<Struct_80009DAC*>* in);
    bool fn_800159A8(float radius, const Struct_80007C74* p0, const Struct_80007C74* p1,
                     Struct_8000A870* hit, Struct_80009A94<Struct_80009DAC*>* in);
    bool fn_80015AE0(const Struct_80007C74* p0, const Struct_80007C74* p1,
                     const Struct_80007C74* extent, Struct_8000A870* hit,
                     Struct_80009A94<Struct_80009DAC*>* in);
    // Finds a free spot near p for a box of half extents extent (grown by pad), ignoring o
    bool fn_80015C08(Struct_80007C74* p, const Struct_80007C74* extent, const Struct_80007C74* pad,
                     int mask, unsigned int key, Struct_80009DAC* o);
    bool fn_80015EA8(Struct_80007C74* p, const Struct_80007C74* extent, const Struct_80007C74* pad,
                     Struct_80009A94<Struct_80009DAC*>* in);
    // The moves: from (a box's center or a sphere's) toward to, which is set to where it ends up.
    // Stop at the first hit, bounce off what's hit, slide along it, and slide stepping up onto
    // low ledges. True if anything was hit.
    bool fn_800166D0(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                     Struct_80007C74* to, const Struct_80007C74* extent);
    bool fn_800169D8(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                     Struct_80007C74* to, const Struct_80007C74* extent);
    bool fn_80016F9C(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                     Struct_80007C74* to, const Struct_80007C74* extent);
    // The nearest of in's objects a box of half extents extent (or a sphere) meets on the way from
    // from to to, into hit (false if there is none)
    bool fn_findBox(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                    const Struct_80007C74* to, const Struct_80007C74* extent, Struct_8000A870* hit);
    bool fn_findSphere(Struct_80009A94<Struct_80009DAC*>* in, Struct_80007C74* from,
                       Struct_80007C74* to, float radius, Struct_8000A870* hit);
    // How far along the way from from to to a box of half extents extent (or a sphere) first meets
    // one of in's objects, into t (false if it meets none)
    bool fn_findBoxTime(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                        Struct_80007C74* to, const Struct_80007C74* extent, float* t);
    bool fn_findSphereTime(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                           Struct_80007C74* to, float radius, float* t);
    // The same, with the surface normal there into n
    bool fn_findBoxNormal(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                          Struct_80007C74* to, const Struct_80007C74* extent, float* t,
                          Struct_80007C74* n);
    bool fn_findSphereNormal(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                             Struct_80007C74* to, float radius, float* t, Struct_80007C74* n);
    bool fn_8001772C(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                     Struct_80007C74* to, const Struct_80007C74* extent);
    // The first of in's objects a box of half extents e meets on the way from top down to p: its
    // distance, normal, triangle and object (false if there is none)
    bool fn_findGround(Struct_80009A94<Struct_80009DAC*>* in, Struct_80007C74* top,
                       Struct_80007C74* p, const Struct_80007C74* e, float* t, Struct_80007C74* n,
                       int* tri, Struct_80009DAC** ground);
    bool fn_80017DA0(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                     Struct_80007C74* to, float radius);
    bool fn_80018540(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                     Struct_80007C74* to, float radius);
    bool fn_80018858(Struct_80009A94<Struct_80009DAC*>* in, const Struct_80007C74* from,
                     Struct_80007C74* to, float radius);
    // Attaches o to what it stands on (the ground found while moving, else what's just below)
    void fn_80018E2C(Struct_80009A94<Struct_80009DAC*>* in, Struct_80009DAC* o);
    // A frame's move of an object, a moving mesh (carrying what rides on it and pushing what's in
    // its way) and a trigger
    bool fn_80019118(Struct_80009DAC* o);
    bool fn_800194E4(Struct_8000B398* o);
    bool fn_80019868(Struct_8000BE94* t);
    // Moves o (a box) along with a moving mesh that moved by m (riding if it's attached), then out
    // of anything it ends up inside. False if it can't get out (it's crushed).
    bool fn_80019A2C(Struct_80009DAC* o, const Struct_80007BC8* m, bool riding);
    // Pushes o by d (always true)
    bool fn_8001A288(Struct_80009A94<Struct_80009DAC*>* in, Struct_80009DAC* o,
                     const Struct_80007C74* d);
    // Moves o to the indexes for where it is now (it was at old)
    bool fn_8001A4B0(const Struct_80007C74* old, Struct_80009DAC* o);
    // Adds o to the triggers in in it's now inside, and takes it out of those it left
    void fn_8001A5CC(Struct_80009A94<Struct_80009DAC*>* in, Struct_80009DAC* o);
    void fn_8001A6B0(Struct_80009DAC* o);
    // Adds the objects in in that are inside trigger t, and takes out those that left
    void fn_8001A744(Struct_80009A94<Struct_80009DAC*>* in, Struct_8000BE94* t);
    void fn_8001A820(Struct_8000BE94* t);
    // Adds the objects inside trigger t to it, and o to the triggers it's in
    void fn_8001A8B0(Struct_8000BE94* t);
    void fn_8001A9EC(Struct_80009DAC* o);
    // Whether a hit counts for the object being moved (unk44); a hit on something it collides
    // with is kept as a contact
    bool fn_8001AB74(Struct_8000A870* hit);
    // Hands out the contacts the moved object made, and calls both sides' callbacks
    bool fn_8001ACE0();

    /* 0x04 */ Struct_80009A94<Struct_80009DAC*> unk4;
    /* 0x14 */ Struct_80009A94<Struct_80009DAC*> unk14;
    /* 0x24 */ Struct_80009A94<Struct_80009DAC*> unk24;
    // What the object being moved (unk44) touched on its way
    /* 0x34 */ Struct_80009A94<Struct_8000A870> unk34;
    /* 0x44 */ Struct_80009DAC* unk44;
    /* 0x48 */ Struct_80009A94<Struct_80008514*> unk48;
    /* 0x58 */ Struct_80009A94<Struct_80009DAC*> unk58;
    /* 0x68 */ Struct_80009A94<Struct_80009DAC*> unk68;
    /* 0x78 */ Struct_80009A94<Struct_80009DAC*> unk78;
    /* 0x88 */ Struct_80009A94<Struct_80009DAC*> unk88;
    /* 0x98 */ Struct_80009A94<Struct_80009DAC*> unk98;
    /* 0xA8 */ Struct_80009A94<Struct_80009DAC*> unkA8;
    /* 0xB8 */ Struct_80009A94<Struct_80009DAC*> unkB8;
    /* 0xC8 */ Struct_80009A94<Struct_80009DAC*> unkC8;
    /* 0xD8 */ Struct_80009A94<int> unkD8;
    /* 0xE8 */ Struct_8001B084<unsigned int, Struct_80008514*> unkE8;
    // The indexes
    /* 0xF4 */ Struct_80013D40 unkF4;
    /* 0xFC */ Struct_80095A70 unkFC;
    /* 0x110 */ bool unk110;
    /* 0x114 */ unsigned int unk114;
    /* 0x118 */ unsigned int unk118;
    /* 0x11C */ unsigned int unk11C;
    /* 0x120 */ Struct_80009DAC* unk120;
    /* 0x124 */ short unk124;
    /* 0x128 */ Struct_80007C74 unk128;
    /* 0x134 */ Struct_80007C74 unk134;
};

#endif
