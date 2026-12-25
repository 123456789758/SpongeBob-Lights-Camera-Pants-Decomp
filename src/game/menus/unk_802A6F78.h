#ifndef GAME_UNK_802A6F78_H
#define GAME_UNK_802A6F78_H

#include "engine/objects/unk_80027A14.h"
#include "game/ui/widgets/unk_801EB138.h"

// The collection browser (trading cards, figurines and the developers' figurines): its mode part
// and data (unk_802A6F78.cpp). Names are made up.

class gmThread;
class gmMachine;
class Struct_801E1A2C;
class Struct_801F377C;
class Struct_801F65A4;
class Struct_800477D4;

// What the browser's object is made from
struct Struct_802AA500_Data : public Struct_80027AC4 {
    /* 0x78 */ int unk78;  // which collection it shows
};

// An entry of the browser: the object that shows it
struct Struct_802A91F4_Entry {
    Struct_802A91F4_Entry() : unk4(false) {}

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ bool unk4;  // whether it's unlocked
};

// An entry's mini game and which of its three awards it is
struct Struct_802A9B5C_Item {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ int unk4;
};

// The browser's mode part
class Struct_802A6F78 : public Struct_8002CE84 {
public:
    Struct_802A6F78();
    virtual ~Struct_802A6F78();
    // Releases it
    virtual void fn_vt0C();
    // Switches it on
    virtual bool fn_vt14();
    // Moves about the collection, and zooms on an entry
    virtual void fn_vt2C(float dt);

    void fn_802A723C();
    void fn_802A8F08();
    void fn_802A9124();
    Struct_802A91F4_Entry* fn_802A91F4(int i);
    int fn_802A9750();
    int fn_802A982C();
    void fn_802A98F0(const Struct_80007C74* pos);
    void fn_802A9B5C();
    void fn_802A9C98();
    void fn_802A9DD8();
    int fn_802A9EB0(int i);
    bool fn_802AA024(int i);
    void fn_802AA0A8();
    // The number shown for entry i (99 while it's locked)
    int fn_number(int i) const { return unk2C.unk0[i]->unk4 ? i + 1 + unk23C : 0x63; }
    // How many entries there are
    int fn_numEntries() const { return unk2C.unk4; }

    /* 0x28 */ int unk28;  // the collection (0 cards, 1 figurines, 2 developers)
    /* 0x2C */ Struct_80009A94<Struct_802A91F4_Entry*> unk2C;
    /* 0x3C */ Struct_802A9B5C_Item unk3C[28];
    /* 0x11C */ Struct_802A9B5C_Item unk11C[27];
    /* 0x1F4 */ int unk1F4;  // the entry that's selected
    /* 0x1F8 */ int unk1F8;  // the first one that's unlocked
    /* 0x1FC */ float unk1FC;  // how long a move takes
    /* 0x200 */ bool unk200;   // whether it's moving
    /* 0x204 */ float unk204;  // for how long
    /* 0x208 */ bool unk208;   // whether it's zoomed in
    /* 0x209 */ bool unk209;   // whether it can be left
    /* 0x20A */ bool unk20A;   // zooming in
    /* 0x20B */ bool unk20B;   // zooming out
    /* 0x20C */ float unk20C;
    /* 0x210 */ float unk210;
    /* 0x214 */ float unk214;
    /* 0x218 */ float unk218;
    /* 0x21C */ float unk21C;
    /* 0x220 */ float unk220;
    /* 0x224 */ float unk224;  // the zoom's time
    /* 0x228 */ float unk228;  // and how far it's got
    /* 0x22C */ Struct_801F377C* unk22C;  // the title
    /* 0x230 */ Struct_801F377C* unk230;  // the entry's number
    /* 0x234 */ Struct_80021F3C* unk234;  // the object that's turned
    /* 0x238 */ bool unk238;              // whether the pad is turning it
    /* 0x23C */ int unk23C;               // the number of the first entry less one
    /* 0x240 */ Struct_80021F3C* unk240;  // the spotlight
    /* 0x244 */ bool unk244;
    /* 0x248 */ Struct_801E1A2C* unk248;  // the screen
    /* 0x24C */ Struct_801F65A4* unk24C;  // the HUD
    /* 0x250 */ Struct_800477D4* unk250;  // the turning sound
    /* 0x254 */ bool unk254;              // whether it turns by itself
    /* 0x258 */ Struct_801F_Color unk258;
    /* 0x25C */ Struct_801F_Color unk25C;
    /* 0x260 */ float unk260;  // the angle it's been turned by
    /* 0x264 */ float unk264;  // the step that turns it back
    /* 0x268 */ bool unk268;   // whether input is on
    /* 0x269 */ bool unk269;
};

// Makes the browser's mode part for o and registers its script functions
Struct_802A6F78* fn_802A7128(Struct_80021F3C* o, Struct_802AA500_Data* data);
// The browser's script functions, and their registration
int fn_802AA1AC(gmThread* a_thread);
int fn_802AA250(gmThread* a_thread);
int fn_802AA338(gmThread* a_thread);
void fn_802AA3E0(gmMachine* m);

#endif
