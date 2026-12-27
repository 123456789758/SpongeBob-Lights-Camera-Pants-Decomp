#ifndef ENGINE_UNK_8006E550_H
#define ENGINE_UNK_8006E550_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/math/unk_80093398.h"
#include "engine/physics/unk_8001EBCC.h"

struct RpClump;
class Struct_8005DF84;
class Struct_80021F3C;
class Struct_8000B700;
union Struct_80026CAC;

// An object a room keeps near it (lights): where it is, how far it reaches, and the object
struct Struct_8006F5D8 {
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ float unkC;
    /* 0x10 */ Struct_80021F3C* unk10;
};

// A room's data (a chunk of the level): its name, the rooms drawn with it, where it is, its
// resources (and which is its clump), its box and its portals
struct Struct_8006E550_Data : public Struct_80022270_Chunk {
    /* 0x08 */ const char* unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ int* unk10;
    // Its fog: whether it has any, its colour and how far
    /* 0x14 */ int unk14;
    /* 0x18 */ unsigned int unk18;
    /* 0x1C */ float unk1C;
    // The pack of resources it's made from
    /* 0x20 */ unsigned int unk20;
    /* 0x24 */ int unk24;
    /* 0x28 */ Struct_80007C74 unk28;
    /* 0x34 */ Struct_80007C74 unk34;
    /* 0x40 */ unsigned int unk40;
    /* 0x44 */ Struct_8001EBCC_Portal** unk44;
};

// A room: its resources, the objects in it, the portals out of it and its collision mesh
class Struct_8006E550 : public Struct_8006440C, public Struct_8006C9A0 {
public:
    Struct_8006E550(Struct_8005DF84* world, Struct_8006E550_Data* data);
    virtual ~Struct_8006E550();
    // Its resources have loaded
    virtual void fn_vt0C();
    // Frees it
    virtual void fn_vt20();
    // Loads it and unloads it
    virtual bool fn_vt24();
    virtual bool fn_vt28();
    // An object entering it and leaving it
    virtual bool fn_vt2C(Struct_80021F3C* o);
    virtual bool fn_vt30(Struct_80021F3C* o);
    // Draws it as seen through frustum (from the room from)
    virtual void fn_vt34(Struct_80093398* frustum, Struct_8006E550* from);
    // 0x800615E0
    // Whether it can be played in
    virtual bool fn_vt38() { return fn_vt3C(); }
    // Whether everything in it has loaded
    virtual bool fn_vt3C() const;
    virtual void fn_vt40();

    // Clears flags (letting its objects know it's no longer hidden)
    void fn_8006EC4C(unsigned int flags);
    // Adds a set of resources to it
    void fn_8006EE38(Struct_8006477C* r);
    void fn_8006F0F0(int x);
    // Shows its objects, and hides them
    void fn_8006F178();
    void fn_8006F208();
    // Collects the lights
    void fn_8006F360();
    // The objects near p (within r of them) into out (at most max of them)
    int fn_8006F4C0(float r, Struct_80021F3C** out, int max, const Struct_80007C74* p);
    // Updates where its objects near it are, adds one, takes one out, and updates one
    void fn_8006F570();
    void fn_8006F5D8(Struct_80021F3C* o);
    void fn_8006F674(Struct_80021F3C* o);
    void fn_8006F78C(Struct_8006F5D8* e);

    // What it is (loaded 4, hidden 8, ...)
    /* 0x24 */ unsigned int unk24;
    /* 0x28 */ Struct_8005DF84* unk28;
    /* 0x2C */ Struct_8006E550_Data* unk2C;
    /* 0x30 */ Struct_8000B700* unk30;
    /* 0x34 */ Struct_80009A94<Struct_80021F3C*> unk34;
    /* 0x44 */ RpClump* unk44;
    /* 0x48 */ RwSphere unk48;
    // Its fog (from its data)
    /* 0x58 */ int unk58;
    /* 0x5C */ unsigned int unk5C;
    /* 0x60 */ float unk60;
    // When it was last shown, and when it was last in a group being shown
    /* 0x64 */ unsigned int unk64;
    /* 0x68 */ unsigned int unk68;
    /* 0x6C */ Struct_80009A94<Struct_80026CAC> unk6C;
    /* 0x7C */ Struct_80009A94<Struct_8006F5D8> unk7C;
    /* 0x8C */ Struct_80009A94<Struct_8006440C*> unk8C;
};

#endif
