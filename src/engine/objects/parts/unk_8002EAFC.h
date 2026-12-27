#ifndef ENGINE_UNK_8002EAFC_H
#define ENGINE_UNK_8002EAFC_H

#include "engine/util/unk_80030048.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/memory/unk_8009597C.h"

// Awareness (unk_8002EB70.cpp): objects' parts that publish themselves in some of 32 groups and
// look for the objects published in others (within a range and a view cone), and the manager
// keeping the groups. Placeholder names throughout.

class Struct_8002EB70;

// An object seen: the object, the group it's in (as a bit), how far it is, and how far it's off
// the way the looker faces (the cosine)
struct Struct_8002F3E8 {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
};

// What a part saw last (they're kept on the manager's free list between looks)
struct Struct_8002FBB4 {
    Struct_8002FBB4() { unk10 = 0; }
    ~Struct_8002FBB4() {}

    /* 0x00 */ Struct_80009A94<Struct_8002F3E8> unk0;
    /* 0x10 */ Struct_8002FBB4* unk10;
};

// A free list over a pool of blocks of T
template <class T>
struct Struct_8002EE6C_Pool {
    Struct_8002EE6C_Pool(int count) : unk4(sizeof(T), count) { unk0 = 0; }
    ~Struct_8002EE6C_Pool() {
        unk0 = 0;
        unk4.fn_80095B54();
    }
    T* fn_alloc() {
        T* p = unk0;
        if (p != 0) {
            unk0 = *(T**)p;
        } else {
            p = (T*)unk4.fn_80095BC8();
        }
        return p;
    }
    void fn_free(T* p) {
        if (p == 0) {
            return;
        }
        *(T**)p = unk0;
        unk0 = p;
    }

    /* 0x00 */ T* unk0;
    /* 0x04 */ Struct_80095A70 unk4;
};

typedef Struct_80030048<Struct_8002EB70*> Struct_8002EE6C_Tree;

// A list's head: empty, it points at itself
struct Struct_8002EE6C_List : public Struct_80008A8C {
    Struct_8002EE6C_List() {
        unk0 = this;
        unk4 = this;
    }
};

// The awareness manager: the 32 groups (a tree of the parts published in each), and the parts
// waiting to look (a couple from unk38 each frame, all of unk40)
class Struct_8002EE6C {
public:
    Struct_8002EE6C();
    virtual ~Struct_8002EE6C();

    // Lets each waiting part look
    void fn_8002F1D4();
    // Publishes p in its groups, and takes it out of them
    void fn_8002F2D4(Struct_8002EB70* p);
    void fn_8002F354(Struct_8002EB70* p);
    // Finds what p sees
    void fn_8002F3E8(Struct_8002EB70* p);
    // Takes p out of everything
    void fn_8002FAC4(Struct_8002EB70* p);
    // Gets and frees a list of what's seen
    Struct_8002FBB4* fn_8002FBB4();
    void fn_8002FC60(Struct_8002FBB4* r);
    // Gets and frees a node for p
    Struct_8002EE6C_Tree::Node* fn_8002FC70(Struct_8002EB70* p);
    void fn_8002FCE0(Struct_8002EE6C_Tree::Node* n);

    /* 0x04 */ Struct_8002EE6C_Pool<Struct_8002EE6C_Tree::Node> unk4;
    /* 0x1C */ Struct_8002EE6C_Pool<Struct_8002FBB4> unk1C;
    /* 0x34 */ Struct_8002FBB4* unk34;
    /* 0x38 */ Struct_8002EE6C_List unk38;
    /* 0x40 */ Struct_8002EE6C_List unk40;
    /* 0x48 */ Struct_8002EE6C_Tree unk48[32];
    /* 0x1C8 */ int unk1C8;
    /* 0x1CC */ int unk1CC;
};

// An object's awareness part: the groups it's published in (unk18) and the ones it looks in
// (unk1C), how far it sees, and its view cone (unk14) and the cone it's seen in (unk16), in degrees
class Struct_8002EB70 : public Struct_80023F8C, public Struct_80008A8C {
public:
    Struct_8002EB70() {
        Struct_80008A8C::unk4 = 0;
        Struct_80008A8C::unk0 = 0;
        unk20 = 0;
        unk24 = 0;
        unk18 = 0;
        unk1C = 0;
        unk14 = 360;
        unk16 = 360;
        unk10 = 1.0f;
        unk28 = false;
    }
    virtual ~Struct_8002EB70();
    virtual void fn_vt0C();
    // Published (shown) or not
    virtual void fn_vt1C(bool show);

    // Waits to look (with every frame's or with the few each frame)
    void fn_8002EDA4(bool every);
    // Looks now
    void fn_8002EE3C();
    // Puts it at the end of list
    void fn_pushBack(Struct_80008A8C* list) {
        Struct_80008A8C::unk4 = list->unk4;
        Struct_80008A8C::unk0 = list;
        list->unk4->unk0 = this;
        list->unk4 = this;
    }

    /* 0x10 */ float unk10;
    /* 0x14 */ short unk14;
    /* 0x16 */ short unk16;
    /* 0x18 */ unsigned int unk18;
    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ Struct_8002EE6C* unk20;
    /* 0x24 */ Struct_8002FBB4* unk24;
    /* 0x28 */ bool unk28;
};

#endif
