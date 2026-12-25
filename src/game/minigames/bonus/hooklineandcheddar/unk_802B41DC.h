#ifndef GAME_UNK_802B41DC_H
#define GAME_UNK_802B41DC_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"

// Hook, Line & Cheddar: The stretching arm's part (unk_802B41DC.cpp). The names are made up.

struct Struct_802B4108_Data;
class Struct_802840BC;

// Its part: moves the object to a character's hand and plays the arm stretching towards it, or
// retracting
class Struct_802B426C : public Struct_8002CE84 {
public:
    Struct_802B426C() : Struct_8002CE84(0, 0x10, 0), unk164(0.0f), unk168(false), unk169(false) {
        // NON-MATCHING: first draft
        unk160.unk0 = 0;
        unk28.fn_8001CC78(0.1f, 0.1f);
        unk28.unk24 = (Struct_8001D32C*)this;
        unk28.unk1C = fn_802B467C;
        for (int i = 0; i < 2; i++) {
            unk28.fn_8001CCD4(&unk100[i]);
        }
        unk28.fn_8001CC84();
    }
    virtual ~Struct_802B426C();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // Names the controller's two animations
    static void fn_802B467C(void* data);
    // The character it's on, and that character's part
    Struct_80021F3C* fn_802B46F0();
    class Struct_802840BC* fn_802B4728();
    // Starts it stretching from o's hand
    void fn_802B4774(Struct_80021F3C* o, float height);
    // Starts it retracting
    void fn_802B48EC();

    /* 0x28 */ Struct_8001CAB8 unk28;
    /* 0x100 */ Struct_8001C9D4 unk100[2];  // stretching and retracting
    /* 0x160 */ Struct_80026CAC unk160;     // the character
    /* 0x164 */ float unk164;               // the height it started at
    /* 0x168 */ bool unk168;                // whether it's stretching
    /* 0x169 */ bool unk169;                // or retracting
};

// Makes the arm's part for o
Struct_802B426C* fn_802B426C(Struct_80021F3C* o, Struct_802B4108_Data* data);

#endif
