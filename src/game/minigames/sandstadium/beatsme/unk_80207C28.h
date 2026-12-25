#ifndef GAME_UNK_80207C28_H
#define GAME_UNK_80207C28_H

#include "game/minigames/sandstadium/beatsme/unk_80208D18.h"
#include "engine/memory/unk_8009597C.h"

class Struct_8020DAE8;

// Beats Me: A player's part of the beat match (unk_80207C28.cpp): it listens to a track, takes the
// player's presses against the events and keeps the last few of them. The names are made up.

// A press: what was pressed (0 primary, 1 secondary, 2 nothing) and when
struct Struct_80207C28_Beat {
    // Inline; only used by the player
    Struct_80207C28_Beat() : unk0(2), unk4(-3.40282347e+38f) {}
    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
};

// A press in the list of the last ones
struct Struct_80207C28_Node : public Struct_80207C28_Beat {

    /* 0x08 */ Struct_80207C28_Node* unk8;
    /* 0x0C */ Struct_80207C28_Node* unkC;
};

// The last presses (the first and the last)
struct Struct_80207C28_List {
    // Inline; only used by the player
    Struct_80207C28_List() : unk0(0), unk4(0) {}
    // Inline, in the player's destructor
    ~Struct_80207C28_List() { fn_clear(); }
    // Inline; frees them all
    void fn_clear() {
        Struct_80207C28_Node* n = unk0;
        while (n != 0) {
            Struct_80207C28_Node* next = n->unkC;
            n->~Struct_80207C28_Node();
            fn_80095A24(n);
            n = next;
        }
        unk4 = 0;
        unk0 = 0;
    }
    // Inline; how many there are
    unsigned int fn_count() const {
        unsigned int count = 0;
        for (Struct_80207C28_Node* n = unk0; n != 0; n = n->unkC) {
            count++;
        }
        return count;
    }
    // Inline; frees the oldest
    void fn_popFront() {
        if (unk4 != 0) {
            if (unk4 == unk0) {
                unk4->~Struct_80207C28_Node();
                fn_80095A24(unk4);
                unk0 = 0;
                unk4 = 0;
            } else {
                Struct_80207C28_Node* n = unk0;
                unk0 = n->unkC;
                unk0->unk8 = 0;
                n->~Struct_80207C28_Node();
                fn_80095A24(n);
            }
        }
    }
    // Inline; adds n at the end
    void fn_pushBack(Struct_80207C28_Node* n) {
        if (unk4 == 0) {
            unk4 = n;
            unk0 = n;
            n->unkC = 0;
            n->unk8 = 0;
        } else {
            unk4->unkC = n;
            n->unk8 = unk4;
            n->unkC = 0;
            unk4 = n;
        }
    }

    /* 0x00 */ Struct_80207C28_Node* unk0;
    /* 0x04 */ Struct_80207C28_Node* unk4;
};

// How early or late a press counts, and whether that's off
struct Struct_80207C28_Offset {
    // Inline; only used by the player
    Struct_80207C28_Offset() : unk0(0.0f), unk4(false) {}
    /* 0x00 */ float unk0;
    /* 0x04 */ bool unk4;
};

// The player
class Struct_80207C28 : public Struct_80208C28 {
public:
    Struct_80207C28();
    // 0x80208C74
    virtual ~Struct_80207C28() {}
    // Takes an event the track passed
    virtual void fn_vt08(Struct_80209784* e);

    void fn_80207CD8();
    void fn_80207CFC(int state);
    // Clears what was pressed
    void fn_80207D18();
    // Steps it on by dt
    void fn_80207D28(float dt);
    // Notes a press
    void fn_80207DC8();
    // Presses for the computer
    void fn_80207F38();
    bool fn_80208008(Struct_80209784* e, Struct_80207C28_Offset* offset, int mode);
    // Forgets how early or late it is, and picks again if b
    void fn_80208204(bool b);
    void fn_802083B4(bool b);
    // Forgets the events and the presses
    void fn_8020857C();
    // Presses the held event, a bit late
    void fn_802085E0();
    // How long until it should press for e
    float fn_80208654(Struct_80209784* e, Struct_80207C28_Offset* offset);
    // Presses for e, after delay
    void fn_802086E8(Struct_80209784* e, float delay);
    // How long the animation for a press takes, in beats
    float fn_80208A84(int type);
    bool fn_80208AF0();
    // How good the computer is (0 to 1)
    float fn_80208B18();
    // The partner's beat match
    Struct_80209CBC* fn_80208B64();
    // In unk_80208D18.cpp: sets the beat match's object, and gets the beat match
    void fn_80208B8C(const Struct_80026CAC& h);
    Struct_8020DAE8* fn_80208BD0() const;

    /* 0x04 */ int unk4;  // what it's doing
    /* 0x08 */ float unk8;  // how long it's been doing it
    /* 0x0C */ float unkC;
    /* 0x10 */ bool unk10;  // pressed primary
    /* 0x11 */ bool unk11;  // pressed secondary
    /* 0x14 */ int unk14;
    /* 0x18 */ Struct_80209784* unk18;  // an event still to be pressed
    /* 0x1C */ Struct_80209784* unk1C;  // the last event it took
    /* 0x20 */ Struct_80207C28_Beat unk20;  // the press it's going to make
    /* 0x28 */ bool unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ bool unk30;
    /* 0x34 */ Struct_80207C28_Offset unk34;
    /* 0x3C */ Struct_80207C28_Offset unk3C;
    /* 0x44 */ int unk44;
    /* 0x48 */ bool unk48;
    /* 0x4C */ Struct_80207C28_List unk4C;
    /* 0x54 */ Struct_80026CAC unk54;
    /* 0x58 */ float unk58;
    /* 0x5C */ float unk5C;
};

#endif
