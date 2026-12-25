#ifndef GAME_UNK_8011BED4_H
#define GAME_UNK_8011BED4_H

#include "engine/objects/unk_80021BB0.h"

class gmMachine;
class gmThread;

// Rubble Rabble: The rock conveyer (unk_8011BED4.cpp): the part of the objects of type 0x3E, with
// the rocks on it. The names are made up.

// A rock on the conveyer: the object, how fast it's going, how big it is, how much it's turned
// randomly, how long until it scores, whether it's jammed and whether it's on the belt
struct Struct_8011FA64_Rock {
    Struct_8011FA64_Rock() : unk4(0.0f, 0.0f, 0.0f), unk10(0.5f) {
        // NON-MATCHING: first draft
        unk0 = (Struct_80021F3C*)0;
        unk1C = false;
        unk1D = false;
        unk14 = 0.0f;
    }
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_80007C74 unk4;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ bool unk1C;
    /* 0x1D */ bool unk1D;
};

// What the conveyer part is made from (only what's read)
struct Struct_8011C0A4_Data {
    /* 0x00 */ char unk0[0x78];
    /* 0x78 */ const char* unk78;
    /* 0x7C */ const char* unk7C;
    /* 0x80 */ const char* unk80;
    /* 0x84 */ const char* unk84;
    /* 0x88 */ const char* unk88;
    /* 0x8C */ float unk8C;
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
};

// What the conveyer goes by: its players, the places it works with, and how fast things go on it
struct Struct_8011C0A4_Settings {
    Struct_8011C0A4_Settings() {
        // NON-MATCHING: first draft
        unk0 = 0;
        unk4[0] = unk4[1] = (Struct_80021F3C*)0;
        unkC = unk10 = unk14 = unk18 = unk1C = 0;
        unk24 = unk20 = unk28 = unk2C = unk30 = 1.0f;
        unk3C = 0.1f;
        unk40 = 0.25f;
    }
    // How many players there are, and their handles
    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_80026CAC unk4[2];
    // The names of the places it works with
    /* 0x0C */ const char* unkC;
    /* 0x10 */ const char* unk10;
    /* 0x14 */ const char* unk14;
    /* 0x18 */ const char* unk18;
    /* 0x1C */ const char* unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;
};

// The conveyer part (the mode part of the objects of type 0x3E): rocks come down it, the two players
// pick them up and throw them, and it keeps the rocks' speeds and where they land
class Struct_8011BED4 : public Struct_8002CE84 {
public:
    Struct_8011BED4() : Struct_8002CE84(0, 4, 0) {}
    virtual ~Struct_8011BED4();
    // Releases it
    virtual void fn_vt0C();
    // Switches it on (finds the places it works with)
    virtual bool fn_vt14();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);

    // Adds a player (there can be two)
    void fn_8011C440(Struct_80021F3C* o);
    // The other player than o
    Struct_80021F3C* fn_8011C490(Struct_80021F3C* o);
    // Moves the rocks on the belt, and the ones in the air
    void fn_8011C4FC(float dt);
    void fn_8011E0B8(float dt);
    void fn_8011E700(float dt);
    // The player o swings at the rocks on the belt
    void fn_8011EC18(Struct_80021F3C* o, float dt);
    // Whether a rock is near enough to o to grab
    bool fn_8011F564(Struct_80021F3C* o);
    // Whether o is at the end of the belt
    bool fn_8011F618(Struct_80021F3C* o);
    // Where o is, along the belt
    void fn_8011F658(Struct_80021F3C* o, Struct_80007C74* out);
    // Tells the script the jammed rock has been let go
    void fn_8011F680();
    // The rock that's best for o to go to (0 if none), and which way
    Struct_80021F3C* fn_8011F8F4(Struct_80021F3C* o, Struct_80021F3C* other, float* out, float f);

    // Its players and settings
    /* 0x28 */ Struct_8011C0A4_Settings unk28;
    // Where those places are
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    // All the rocks, the ones in the air, and the ones on the belt
    /* 0xB4 */ Struct_80009A94<Struct_8011FA64_Rock*> unkB4;
    /* 0xC4 */ Struct_80009A94<Struct_8011FA64_Rock*> unkC4;
    /* 0xD4 */ Struct_80009A94<Struct_8011FA64_Rock*> unkD4;
    // The jammed rock
    /* 0xE4 */ Struct_8011FA64_Rock* unkE4;
};

// Makes the conveyer part for o from its data
Struct_8011BED4* fn_8011C0A4(Struct_80021F3C* o, Struct_8011C0A4_Data* data);

// The scripts' functions for the conveyer
int fn_8011FA64(gmThread* a_thread);
int fn_8011FE6C(gmThread* a_thread);
int fn_8012032C(gmThread* a_thread);
int fn_80120544(gmThread* a_thread);
int fn_8012072C(gmThread* a_thread);
int fn_80120838(gmThread* a_thread);
int fn_80120A18(gmThread* a_thread);

// Makes the scripts' functions for the conveyer known to the machine
void fn_80120B24(gmMachine* a_machine);

#endif
