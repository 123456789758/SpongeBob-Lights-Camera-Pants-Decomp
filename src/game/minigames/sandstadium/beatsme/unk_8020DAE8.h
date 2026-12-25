#ifndef GAME_UNK_8020DAE8_H
#define GAME_UNK_8020DAE8_H

#include "game/players/unk_800BE874.h"
#include "game/minigames/sandstadium/beatsme/unk_80208D18.h"
#include "game/minigames/sandstadium/beatsme/unk_80207C28.h"
#include "game/minigames/sandstadium/beatsme/unk_80209A88.h"
#include "game/minigames/sandstadium/beatsme/unk_80209CBC.h"
#include <new>

class gmMachine;
class Struct_800477D4;

// Beats Me: The band members' behaviour part (unk_8020DAE8.cpp): a player of the beat match, who
// plays instrument animations for the hits, keeps the notes near the time it's on and poses towards
// the others when they're to play together. The names are made up.

// What it's made from (the object type's data)
struct Struct_8020DAE8_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ const char* unkD4;  // the director object's name
    /* 0xD8 */ bool unkD8;         // whether a player plays it
};

// How far ahead the hit of one kind is (worked out the first time)
struct Struct_8020FA18 {
    Struct_8020FA18();

    /* 0x00 */ float unk0;
    /* 0x04 */ bool unk4;
};

// A note that's been passed, in the list of them
struct Struct_8020DAE8_Node {

    /* 0x00 */ Struct_80209784* unk0;
    /* 0x04 */ Struct_8020DAE8_Node* unk4;  // the one before
    /* 0x08 */ Struct_8020DAE8_Node* unk8;  // the one after
};

// The notes passed (the first and the last)
struct Struct_8020DAE8_List {
    // Inline; only used by the player
    Struct_8020DAE8_List() : unk0(0), unk4(0) {}
    // Inline, in the player's destructor
    ~Struct_8020DAE8_List() { fn_clear(); }
    // Inline; frees them all
    void fn_clear() {
        Struct_8020DAE8_Node* n = unk0;
        while (n != 0) {
            Struct_8020DAE8_Node* next = n->unk8;
            n->~Struct_8020DAE8_Node();
            fn_80095A24(n);
            n = next;
        }
        unk4 = 0;
        unk0 = 0;
    }
    // Inline; adds a note at the end
    void fn_pushBack(Struct_80209784* e) {
        Struct_8020DAE8_Node* n = (Struct_8020DAE8_Node*)fn_800959F4(sizeof(Struct_8020DAE8_Node), 0);
        new (n) Struct_8020DAE8_Node;
        n->unk0 = e;
        if (unk4 == 0) {
            unk4 = n;
            unk0 = n;
            n->unk8 = 0;
            n->unk4 = 0;
        } else {
            unk4->unk8 = n;
            n->unk4 = unk4;
            n->unk8 = 0;
            unk4 = n;
        }
    }
    // Inline; frees the oldest
    void fn_popFront() {
        if (unk4 != 0) {
            if (unk4 == unk0) {
                unk4->~Struct_8020DAE8_Node();
                fn_80095A24(unk4);
                unk0 = 0;
                unk4 = 0;
            } else {
                Struct_8020DAE8_Node* n = unk0;
                unk0 = n->unk8;
                unk0->unk4 = 0;
                n->~Struct_8020DAE8_Node();
                fn_80095A24(n);
            }
        }
    }

    /* 0x00 */ Struct_8020DAE8_Node* unk0;
    /* 0x04 */ Struct_8020DAE8_Node* unk4;
};

// Whom it's turning to
struct Struct_8020DAE8_Turn {
    // Inline; only used by the player
    Struct_8020DAE8_Turn() : unk4(false) {}

    /* 0x00 */ int unk0;   // the players' bits
    /* 0x04 */ bool unk4;  // whether it's turning
};

// The band member
class Struct_8020DAE8 : public Struct_800BE874, public Struct_80208C28 {
public:
    Struct_8020DAE8();
    virtual ~Struct_8020DAE8();
    // Releases it
    virtual void fn_vt0C();
    // Switches it on
    virtual bool fn_vt14();
    virtual void fn_vt18();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count);
    // Sets up its animations
    virtual void fn_vt58();
    // Takes the events its animations pass
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);
    // Takes a note the track passed
    virtual void fn_vt08(Struct_80209784* e);
    virtual void fn_vt0C(Struct_80209784* e);

    // The phrase the beat match is on
    Struct_80209014* fn_8020E014();
    // Starts and stops playing a phrase
    void fn_8020E03C(Struct_80209014* phrase, bool playing);
    // Speeds its animations up so that a fits in the time
    void fn_8020E1B8(Struct_8001C9D4* a, float time);
    // Takes a press: 0 none, 1 primary, 2 secondary
    void fn_8020E238(int hit);
    // The note type for an instrument (false if it has none)
    static bool fn_8020E38C(int type, int* out);
    // Marks a note of the phrase hit (false if there's none near)
    bool fn_8020E3CC(Struct_80209014* phrase, int hit);
    // How far back it still takes a note
    float fn_8020E62C();
    // Drops the notes that are too old
    void fn_8020E67C();
    // Whether the phrase is over
    bool fn_8020E770();
    // Whether it's touched the instrument as often as the phrase has notes
    bool fn_8020E7D4();
    // Counts a hit or a miss in a row
    void fn_8020E824(bool good);
    // Forgets the notes
    void fn_8020E880();
    // Takes a note out, and tells it who hit it
    void fn_8020E90C(Struct_80209784* n);
    // Tells the scripts it missed
    void fn_8020EA04(int type);
    // The animation for a press (false if none)
    static bool fn_8020EA40(int hit, int* anim);
    // How long into its animation the press of the kind touches the instrument
    float fn_8020EA80(int hit);
    // Finds when the animation touches the instrument
    bool fn_8020EB78(Struct_8001C9D4* a, float* out);
    void fn_8020EED0();
    // Changes what it's doing
    void fn_8020EEEC(int state, bool force);
    void fn_8020EFCC(float dt);
    // Takes the presses of the pad or the computer
    void fn_8020F018(float dt);
    // Plays its animations
    void fn_8020F260(float dt);
    // Turns towards the players in the list
    void fn_8020F524(const Struct_80009A94<Struct_80026CAC>* players);

    // Whether it's turned towards others
    bool fn_8020F690();
    // Sets whether its area is highlighted
    void fn_8020F6A4(bool on);
    // The director object (0 if there's none)
    Struct_80208D18* fn_8020F6F0();
    float fn_8020F72C();
    float fn_8020F758();

    /* 0x3A0 */ Struct_8001C9D4 unk3A0[0x15];  // [1..15] turning to players, then idle and playing
    /* 0x790 */ int unk790;                    // what it's doing
    /* 0x794 */ float unk794;                  // how long it's been doing it
    /* 0x798 */ float unk798;
    /* 0x79C */ bool unk79C;  // set by the scripts
    /* 0x7A0 */ int unk7A0;   // the last press
    /* 0x7A4 */ bool unk7A4;
    /* 0x7A8 */ int unk7A8;  // the animation playing the press
    /* 0x7AC */ bool unk7AC;
    /* 0x7B0 */ Struct_800477D4* unk7B0;
    /* 0x7B4 */ float unk7B4;
    /* 0x7B8 */ bool unk7B8;
    /* 0x7BC */ Struct_80009A94<Struct_80026CAC> unk7BC;  // the players it turns to
    /* 0x7CC */ Struct_8020DAE8_Turn unk7CC;              // whom it's turning to
    /* 0x7D4 */ bool unk7D4;
    /* 0x7D5 */ bool unk7D5;  // its area is highlighted
    /* 0x7D8 */ float unk7D8;  // how fast it plays
    /* 0x7DC */ unsigned int unk7DC;
    /* 0x7E0 */ int unk7E0;  // hits (or misses, below 0) in a row
    /* 0x7E4 */ Struct_80207C28* unk7E4;  // the computer's beat match
    /* 0x7E8 */ float unk7E8;
    /* 0x7EC */ float unk7EC;
    /* 0x7F0 */ const char* unk7F0;  // the director object's name
    /* 0x7F4 */ bool unk7F4;         // a player plays it
    /* 0x7F8 */ int unk7F8;          // how often it's touched the instrument
    /* 0x7FC */ bool unk7FC;         // playing a phrase
    /* 0x800 */ int unk800;            // the players' bits
    /* 0x804 */ Struct_8020FA18 unk804[3];
    /* 0x81C */ int unk81C;  // the player's number (-1 until found)
    /* 0x820 */ Struct_80009A94<Struct_80209784*> unk820;  // notes hit
    /* 0x830 */ Struct_8020DAE8_List unk830;               // notes passed
    /* 0x838 */ float unk838;
    /* 0x83C */ float unk83C;
    /* 0x840 */ Struct_80009A94<Struct_80209784*> unk840[2];
};

// Makes a band member for o
Struct_8020DAE8* fn_8020DDA8(Struct_80021F3C* o, Struct_8020DAE8_Data* data);

// The band member's script calls

// Registers the band member's script functions
void fn_8020F93C(gmMachine* m);

// Calls a function of o's script, if it has one, with the values
void fn_8020FA24(const Struct_80021F3C* o, const char* name, const int& a);
void fn_8020FC90(const Struct_80021F3C* o, const char* name, const bool& a, const bool& b);
void fn_8020FF58(const Struct_80021F3C* o, const char* name, const bool& a);

#endif
