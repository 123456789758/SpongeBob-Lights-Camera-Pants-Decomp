#ifndef GAME_UNK_8017BBC0_H
#define GAME_UNK_8017BBC0_H

#include "engine/objects/unk_80021BB0.h"
#include "game/players/unk_800B608C.h"

// Jellyfish Jamboree: The net catcher, object type 0x52 (unk_8017BBC0.cpp), and the functions other
// units use its pole with. Placeholder names throughout.

class Struct_80187194;

// The net catcher: its pole can be extended, which stretches the bones at the net's end
class Struct_8017BBC0 : public Struct_800B73C8 {
public:
    Struct_8017BBC0(const Struct_80026CAC& h);
    virtual ~Struct_8017BBC0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt28();
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual void fn_vt10();
    // 0x8017C9BC
    virtual unsigned int fn_vt44() {
        return 0x52;
    }

    // Finds how far the pole can go before the net hits something
    void fn_8017C4BC(float step);
    bool fn_8017C6F0(const Struct_80007C74* start, const Struct_80007C74* move, float* dist);
    // Moves the bones at the end of the pole out
    void fn_8017C80C();
    // How far out the bones are
    float fn_8017C9A0();
    // The net's radius
    float fn_netRadius() const;

    /* 0x80 */ float unk80;  // how far out the pole should be
    /* 0x84 */ bool unk84;   // whether it's extended
    /* 0x88 */ float unk88;  // how far out the bones have been moved
    /* 0x8C */ bool unk8C;   // whether they have been
    /* 0x90 */ float unk90;  // the length the bones are still at
    /* 0x94 */ bool unk94;   // whether they lag behind
    /* 0x95 */ char unk95[3];
    /* 0x98 */ bool unk98;   // whether the bones have been moved this frame
    /* 0x99 */ bool unk99;
    /* 0x9C */ int unk9C;    // the pole's bone, the stretching one and the net's middle
    /* 0xA0 */ int unkA0;
    /* 0xA4 */ int unkA4;
    /* 0xA8 */ float unkA8;  // the pole's own length
};

// The catcher object's part
Struct_80187194* fn_8017BFB4(Struct_80021F3C* o);

// The catcher object's pole: drops it, stretches it by dist, extends it, its length, lets it go,
// its longest, and steps speed with it
void fn_8017BFBC(Struct_80021F3C* o);
void fn_8017C010(Struct_80021F3C* o, float dist);
void fn_8017C288(Struct_80021F3C* o);
float fn_8017C2D4(Struct_80021F3C* o);
void fn_8017C2F0(Struct_80021F3C* o);
float fn_8017C2FC(const Struct_80021F3C* o);
void fn_8017C330(Struct_80021F3C* o, float dt, float* speed);

#endif
