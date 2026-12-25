#ifndef ENGINE_UNK_8006E550_H
#define ENGINE_UNK_8006E550_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/math/unk_80093398.h"
#include "engine/physics/unk_8001EBCC.h"

class Struct_8005DF84;
class Struct_80021F3C;
class Struct_8000B700;
union Struct_80026CAC;

// An object a room keeps near it (lights): where it is, how far it reaches, and the object
struct Struct_8006F5D8 {
    Struct_80007C74 unk0;
    float unkC;
    Struct_80021F3C* unk10;
};

// A room's data (a chunk of the level): its name, the rooms drawn with it, where it is, its
// resources (and which is its clump), its box and its portals
struct Struct_8006E550_Data : public Struct_80022270_Chunk {
    const char* unk8;
    unsigned int unkC;
    int* unk10;
    // Its fog: whether it has any, its colour and how far
    int unk14;
    unsigned int unk18;
    float unk1C;
    // The pack of resources it's made from
    unsigned int unk20;
    int unk24;
    Struct_80007C74 unk28;
    Struct_80007C74 unk34;
    unsigned int unk40;
    Struct_8001EBCC_Portal** unk44;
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
    unsigned int unk24;
    Struct_8005DF84* unk28;
    Struct_8006E550_Data* unk2C;
    Struct_8000B700* unk30;
    Struct_80009A94<Struct_80021F3C*> unk34;
    void* unk44;
    RwSphere unk48;
    // Its fog (from its data)
    int unk58;
    unsigned int unk5C;
    float unk60;
    // When it was last shown, and when it was last in a group being shown
    unsigned int unk64;
    unsigned int unk68;
    Struct_80009A94<Struct_80026CAC> unk6C;
    Struct_80009A94<Struct_8006F5D8> unk7C;
    Struct_80009A94<Struct_8006440C*> unk8C;
};

#endif
