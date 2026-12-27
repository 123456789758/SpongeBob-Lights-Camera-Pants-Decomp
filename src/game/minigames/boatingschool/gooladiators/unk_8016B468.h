#ifndef GAME_UNK_8016B468_H
#define GAME_UNK_8016B468_H

#include "engine/unk_types.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/objects/unk_80126BF0.h"

// Goo-ladiators: The goo launcher (unk_8016B468.cpp): a part that stretches out of its object like
// a spring, looks for what it hits along the way, and pulls back again. The names are made up.

class Struct_8002A578;

// What the launcher is made from: how fast it extends, how far it reaches, the bone it comes out
// of, and the names of two curves that shape how it moves
struct Struct_8016B604_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x18];
    /* 0x78 */ const char* unk78;
    /* 0x7C */ const char* unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ const char* unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ const char* unkC4[2];
};

// A spot on the floor, or a way along it
struct Struct_8016BE50_Pair {
    Struct_8016BE50_Pair() {}
    Struct_8016BE50_Pair(float x, float z) {
        unk0 = x;
        unk4 = z;
    }

    Struct_8016BE50_Pair operator-() const { return Struct_8016BE50_Pair(-unk0, -unk4); }
    Struct_8016BE50_Pair operator+(const Struct_8016BE50_Pair& o) const {
        return Struct_8016BE50_Pair(unk0 + o.unk0, unk4 + o.unk4);
    }
    Struct_8016BE50_Pair operator-(const Struct_8016BE50_Pair& o) const {
        return Struct_8016BE50_Pair(unk0 - o.unk0, unk4 - o.unk4);
    }
    Struct_8016BE50_Pair operator*(float f) const {
        return Struct_8016BE50_Pair(unk0 * f, unk4 * f);
    }
    Struct_8016BE50_Pair& operator+=(const Struct_8016BE50_Pair& o) {
        unk0 += o.unk0;
        unk4 += o.unk4;
        return *this;
    }
    Struct_8016BE50_Pair& operator*=(float f) {
        unk0 *= f;
        unk4 *= f;
        return *this;
    }
    float fn_lengthSq() const { return unk0 * unk0 + unk4 * unk4; }

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

// The launcher's part: its state (0 idle, 1 extending, 2 holding out, 3 pulling back), where it
// was, how far it moved in the last step, and the object it's made for and the one it hit last
class Struct_8016B468 : public Struct_80126BF0 {
public:
    Struct_8016B468();
    virtual ~Struct_8016B468();
    // Steps it on (there is nothing to do: fn_8016C26C is called by its object's owner)
    virtual void fn_vt2C(float dt);
    // Switches it on: finds its bone
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();

    // Whether it's out (extending or holding)
    bool fn_8016B780();
    // Whether it's doing anything
    bool fn_8016B7A0();
    // Starts it, to reach x (at speed y, z is how far it goes)
    void fn_8016B7B4(float x, float y, float z, int a, bool b);
    // Starts its animations anew. Inlined everywhere, so the name is ours
    void fn_restartAnims();
    // Looks for what it hits between its last place and now
    void fn_8016B87C(Struct_80026CAC* hit);
    // Whether the pinball moving by step is still moving after t (of the step) has gone
    bool fn_8016BCB0(const Struct_800059D4* step, float t);
    // Stops extending and starts pulling back, t of the way
    void fn_8016BCFC(float t);
    // Where it is and where it's going to be, on the floor
    void fn_8016BE50(Struct_8016BE50_Pair* pos, Struct_8016BE50_Pair* step);
    // Where it is and which way it's going
    void fn_8016BEB0(Struct_800059D4* pos, Struct_800059D4* step);
    // Where its bone is (false if it has none, so it's where its object is)
    bool fn_8016BFE8(Struct_800059D4* pos);
    // Works out how fast it's moving
    void fn_8016C078(float dt);
    // Steps it on by dt
    void fn_8016C26C(float dt);
    // How long its animation is
    float fn_8016C5F8();
    // Moves its i'th animation by step (to at most limit)
    float fn_8016C620(int i, float step, float limit);
    // How far it goes in a time of t
    float fn_8016C650(float t);
    // How hard it pushes at t of the way
    Struct_8016BE50_Pair fn_8016C65C(float t);
    // Puts it out to its full length
    void fn_8016C9B0();
    // Where its object is, in the world
    Struct_800059D4 fn_8016CC44();
    // What its curve i gives at t (or half of that, up and down)
    float fn_8016CD68(int i, bool half, float t);

    // Has h be what rides it
    void fn_setRider(Struct_80026CAC h) { unk20C = h; }

    // The height of the point it reaches for
    float fn_endHeight() const { return unk1C8; }
    // How far it moved in the last step
    float fn_speed() const { return unk1A4; }

    // The object it's a part of
    Struct_80021F3C* fn_object() const { return Struct_80023F8C::unk4; }

    /* 0x1A0 */ float unk1A0;
    /* 0x1A4 */ float unk1A4;
    /* 0x1A8 */ Struct_800059D4 unk1A8;
    /* 0x1B4 */ Struct_800059D4 unk1B4;
    /* 0x1C0 */ int unk1C0;
    /* 0x1C4 */ float unk1C4;
    /* 0x1C8 */ float unk1C8;
    /* 0x1CC */ float unk1CC;
    /* 0x1D0 */ const char* unk1D0;
    /* 0x1D4 */ int unk1D4;
    /* 0x1D8 */ float unk1D8;
    /* 0x1DC */ bool unk1DC;
    /* 0x1E0 */ float unk1E0;
    /* 0x1E4 */ float unk1E4;
    /* 0x1E8 */ float unk1E8;
    /* 0x1EC */ float unk1EC;
    /* 0x1F0 */ float unk1F0;
    /* 0x1F4 */ float unk1F4;
    /* 0x1F8 */ float unk1F8;
    /* 0x1FC */ float unk1FC;
    /* 0x200 */ float unk200;
    /* 0x204 */ float unk204;
    /* 0x208 */ float unk208;
    /* 0x20C */ Struct_80026CAC unk20C;
    /* 0x210 */ Struct_80026CAC unk210;
    /* 0x214 */ float unk214;
    /* 0x218 */ float unk218;
    /* 0x21C */ float unk21C;
    /* 0x220 */ float unk220;
    /* 0x224 */ float unk224;
    /* 0x228 */ float unk228;
    /* 0x22C */ Struct_8002A578* unk22C[2];
};

// Makes the launcher's part for o from its data
Struct_8016B468* fn_8016B604(Struct_80021F3C* o, Struct_8016B604_Data* data);

#endif
