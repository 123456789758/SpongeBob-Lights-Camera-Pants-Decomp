#ifndef ENGINE_UNK_80042FC0_H
#define ENGINE_UNK_80042FC0_H

#include "engine/objects/parts/unk_80042014.h"
#include "game/effects/unk_800A6FC4.h"

class gmMachine;
class gmThread;

// An object's effect part (unk_800431AC.cpp).
// Placeholder names throughout.

// What the effect part keeps for its effect: its type, and for a beam the objects at its ends (and
// where on them), and for a mesh whether it plays once
struct Struct_800432BC_Data {
    Struct_800432BC_Data(int type) { unk0 = type; }

    /* 0x00 */ int unk0;
};

struct Struct_800432BC_Beam : public Struct_800432BC_Data {
    Struct_800432BC_Beam() : Struct_800432BC_Data(1) {}

    /* 0x04 */ Struct_80026CAC unk4[2];
    /* 0x0C */ RwV3d unkC;
    /* 0x18 */ RwV3d unk18;
    /* 0x24 */ const char* unk24;
    /* 0x28 */ const char* unk28;
};

struct Struct_800432BC_Mesh : public Struct_800432BC_Data {
    Struct_800432BC_Mesh() : Struct_800432BC_Data(2) {}

    /* 0x04 */ bool unk4;
    /* 0x08 */ float unk8;
};

// A change to a beam's width over time: what it goes to, how fast, and which end (1 start, 2 end)
struct Struct_80043FD0_Key {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ int unk8;
};

// An object's effect part (type 3): it plays an effect (a beam between two objects, or a mesh
// where the object is), drawn when it's in view, with keys changing the beam's width
class Struct_80043244 : public Struct_80042090 {
public:
    Struct_80043244(Struct_80021F3C* o);
    // 0x800448F4
    virtual ~Struct_80043244() {}
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    // 0x80044994
    virtual int fn_vt40() { return 3; }
    virtual bool fn_vt44();
    virtual void fn_vt4C(bool on, unsigned char* rgba);
    // Stops the effect
    virtual void fn_vt18();

    // Sets it up for o from data
    bool fn_800432BC(Struct_80021F3C* o, Struct_80024768* data);
    // Moves the effect on (false once it's done)
    bool fn_80043930(float dt);
    // Changes the beam's width at its end, and at its start, over time
    void fn_80043FD0(float width, float time);
    Struct_80043FD0_Key& fn_newKey() {
        if (unk60.unk4 >= unk60.unk8) {
            unk60.fn_80009B00(unk60.unk4 + 1, false);
        }
        return unk60.unk0[unk60.unk4++];
    }
    void fn_widthStart(float width, float time) {
        if (unk40->fn_vt10() == 1) {
            Struct_800A76D8* beam = static_cast<Struct_800A76D8*>(unk40);
            Struct_80043FD0_Key& k = fn_newKey();
            k.unk8 = 1;
            k.unk0 = width;
            k.unk4 = (width - beam->unk6C) / time;
        }
    }
    // Sets the beam's ends
    void fn_8004409C(const char* from, const char* to, const RwV3d* a, const RwV3d* b);

    // The effect's resource (-1 for none), and the effect
    /* 0x3C */ int unk3C;
    /* 0x40 */ Struct_800A62A4* unk40;
    // How long it's played
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;
    // Its bounding sphere
    /* 0x4C */ Struct_80042090_Sphere unk4C;
    /* 0x5C */ Struct_800432BC_Data* unk5C;
    /* 0x60 */ Struct_80009A94<Struct_80043FD0_Key> unk60;
};

// IFxP2PSetParams
int fn_800446B4(gmThread* a_thread);

#endif
