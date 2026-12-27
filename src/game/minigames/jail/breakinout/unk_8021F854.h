#ifndef GAME_UNK_8021F854_H
#define GAME_UNK_8021F854_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"

// Breakin' Out: The computer player (unk_8021F854.cpp). The names are made up.

class Struct_802384A8;
struct Struct_80009DAC;

// A square wave the computer player's random choices are kept for: what it last was, and whether
// it's to act
struct Struct_8021F854 {
    Struct_8021F854();

    /* 0x00 */ float unk0;  // when it last acted
    /* 0x04 */ int unk4;    // which half of the wave it was in
    /* 0x08 */ bool unk8;
};

// A player's computer player: it moves the player about, collects inmates and takes them to the
// springpads, and dodges the watch lights
struct Struct_8021F870 {
    Struct_8021F870();
    virtual ~Struct_8021F870();

    // Sets up the list of its opponents
    void fn_8021F9D4();
    // Steps it on by dt
    void fn_8021FAE0(float dt);
    // Its player's object and mode part
    Struct_80021F3C* fn_8021FDA4() const;
    Struct_802384A8* fn_8021FDF8() const;
    // How fast it moves, and which way (0 if it doesn't)
    float fn_8021FE50();
    const Struct_80007C74* fn_8021FF94();
    // Tells all the computer players that a round has started or ended
    static void fn_8021FFD4();
    static void fn_802200A8();
    void fn_8022017C();
    void fn_80220188();
    void fn_802201A0();
    void fn_802201D8();
    // Whether it may walk, and whether it has just given way
    bool fn_80220210() const;
    bool fn_80220304() const;
    float fn_8022052C() const;
    void fn_8022053C(Struct_8021F870* other);
    // Keeps it apart from the other computer players near it
    void fn_80220334();
    // Picks what to do, and does it
    void fn_80220548(float dt);
    void fn_802206C0();
    void fn_80220754(float dt);
    void fn_80220C14(float dt);
    // Whether the dock its player is near is the one the object is at
    bool fn_802210C8(Struct_80021F3C* o);
    // Heads for a springpad or a point
    void fn_80221224(Struct_80021F3C* o);
    void fn_80221324(const Struct_80007C74& target);
    void fn_802215D4();
    void fn_802215E4();
    // Winds up a dash at the object (or, if it's 0, towards an object the manager names)
    void fn_802215F4(Struct_80021F3C* o);
    bool fn_80221920() const;
    const Struct_80007C74* fn_80221A60() const;
    void fn_80221ABC(bool full);
    void fn_80221AF4(float dt);
    void fn_80222220(float dt);
    // Dodges a watch light; whether it has to
    bool fn_802226E8(const Struct_80021F3C* light, bool flip);
    // Moves away from the player nearest it
    void fn_80222DA0();
    // Dashes at a player
    void fn_802234B4(const Struct_80026CAC* h);
    // Keeps its dodge inside the yard
    void fn_80223864();
    float fn_80223E04();
    // The inmate to go for, and how far along the yard its player is
    Struct_80026CAC fn_80223E74(float* best);
    float fn_80224070() const;
    // Changes what it's doing
    bool fn_80224B4C();
    void fn_80224BE8(int state);
    // Sets when it next thinks
    void fn_80224CD0(float t);
    // Random choices weighted by its skill
    bool fn_80224D84();
    bool fn_80224DAC();
    bool fn_80224DD4(float y, bool b);
    float fn_80224E18();
    bool fn_80224EAC(float dt, float period, float offTime, float chance, int i);
    // Takes over the player
    void fn_80225024(const Struct_80026CAC* h);

    /* 0x04 */ int unk4;    // 1 collecting inmates, 2 taking them to a springpad
    /* 0x08 */ int unk8;    // how it's dodging (1 a light, 2 a player)
    /* 0x0C */ float unkC;  // when it next looks for lights
    /* 0x10 */ float unk10;  // when it next picks where to go
    /* 0x14 */ float unk14;  // the distance to the light it's dodging
    /* 0x18 */ float unk18;  // the time
    /* 0x1C */ float unk1C;  // when it next thinks
    /* 0x20 */ float unk20;  // when it last gave way
    /* 0x24 */ float unk24;  // the time in this state
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ Struct_80007C74 unk34;  // the move it wants
    /* 0x40 */ Struct_80007C74 unk40;  // the move, smoothed
    /* 0x4C */ Struct_80007C74 unk4C;  // the dodge
    /* 0x58 */ Struct_80007C74 unk58;  // the way to the light it's in
    /* 0x64 */ Struct_80026CAC unk64;  // the springpad it's going for
    /* 0x68 */ Struct_80026CAC unk68;  // the inmate it's going for
    /* 0x6C */ Struct_80026CAC unk6C;  // what it last dashed at
    /* 0x70 */ bool unk70;
    /* 0x74 */ int unk74;           // the buttons it wants held
    /* 0x78 */ unsigned int unk78;  // how many it may carry
    /* 0x7C */ Struct_8021F854 unk7C[5];
    /* 0xB8 */ Struct_80026CAC unkB8;  // its player's object
    /* 0xBC */ Struct_80009A94<Struct_80026CAC> unkBC;  // its opponents
};

// Where o will be in t seconds
class Struct_800331EC;
Struct_80007C74 fn_8022511C(float t, Struct_80021F3C* o, Struct_800331EC* mover);

#endif
