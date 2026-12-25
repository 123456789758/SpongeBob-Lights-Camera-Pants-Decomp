#ifndef GAME_UNK_80253B00_H
#define GAME_UNK_80253B00_H

#include "engine/util/unk_8001FEB4.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "game/players/unk_800BE874.h"
#include "game/system/unk_800DA790.h"
#include "game/minigames/bonus/motherofpearl/unk_80244088.h"
#include "gmCallScript.h"
#include "gmThread.h"

// Jig on the Brig: The manager (unk_80253B00.cpp), with the helpers that call the objects' scripts.
// The names are made up.

class gmMachine;
class Struct_800477D4;
class Struct_801E8300;
class Struct_802578C4;

// Adds one value to the script call
inline void fn_addParam(float v) {
    // NON-MATCHING: first draft
    gmCallScript::AddParamFloat(v);
}

inline void fn_addParam(int v) {
    // NON-MATCHING: first draft
    gmCallScript::AddParamInt(v);
}

inline void fn_addParam(const Struct_8009A2A8& s) {
    // NON-MATCHING: first draft
    gmCallScript::AddParamString(s.fn_80069074());
}

// An object's user object (null if the handle is stale)
inline void fn_addParam(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        gmCallScript::AddParamUser(
            static_cast<Struct_8004729C*>(o->fn_80022D64())->fn_8004724C());
    } else {
        gmCallScript::AddParamNull();
    }
}

// 0x80257084
// Calls one of the functions of o's script with a value
template <class A>
inline void fn_80257084(Struct_80021F3C* o, const char* name, const A& a) {
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        gmCallScript::End();
    }
}

// 0x80257568
// Calls one of the functions of o's script with two values
template <class A, class B>
inline void fn_80257568(Struct_80021F3C* o, const char* name, const A& a, const B& b) {
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        fn_addParam(b);
        gmCallScript::End();
    }
}

// Where an arrow icon of one player's lane starts and ends
struct Struct_80253BD4 {
    Struct_80253BD4();
    /* 0x00 */ Struct_802466C0_Vec2 unk0;
    /* 0x08 */ Struct_802466C0_Vec2 unk8;
};

// One of the four places in the dance: the dancer that took it
struct Struct_80256D48 {
    /* 0x00 */ Struct_80026CAC unk0;  // the dancer's object
    /* 0x04 */ float unk4;            // the rumble strength
    /* 0x08 */ bool unk8;             // whether the computer plays it
};

// An event of the dance's timeline: when, what, and its arguments
struct Struct_80254D8C {
    Struct_80254D8C() {
        // NON-MATCHING: first draft
        unk0 = 0.0f;
        unk4 = "";
        unk8 = "";
        unkC = -1;
        unk10 = -1;
        unk14 = -1;
    }
    /* 0x00 */ float unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
    /* 0x08 */ Struct_8009A2A8 unk8;
    /* 0x0C */ int unkC;   // the button
    /* 0x10 */ int unk10;  // the dance move
    /* 0x14 */ int unk14;  // the icon
};

// One of the arrow icons that scroll across a lane
struct Struct_802562B4 {
    /* 0x00 */ bool unk0;  // in use
    /* 0x01 */ bool unk1;  // scrolling
    /* 0x04 */ Struct_801E8300* unk4;
    /* 0x08 */ float unk8;  // when it started
    /* 0x0C */ int unkC;    // its lane
};

// A combo length and the bonus it gives
struct Struct_80256708 {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
};

// What the manager's part is made from
struct Struct_80253CE8_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;  // the dance's file
    /* 0xC8 */ const char* unkC8;  // the icons' names
    /* 0xCC */ Struct_80253BD4 unkCC[4];
    /* 0x10C */ int unk10C;  // the points for a small, medium and large move
    /* 0x110 */ int unk110;
    /* 0x114 */ int unk114;
    /* 0x118 */ Struct_80256708 unk118[2];
    /* 0x128 */ float unk128;  // the turn's time
    /* 0x12C */ float unk12C;
    /* 0x130 */ float unk130;
};

// The dance manager: reads the dance's file, runs its timeline, shows the arrows and keeps the
// score
class Struct_80253BD8 : public Struct_800BE874 {
public:
    Struct_80253BD8() {
        // NON-MATCHING: first draft
        unk400 = false;
        unk3DC = false;
        unk3E0 = 0;
        unk6F0 = 0;
        for (int i = 0; i < 4; i++) {
            unk610[i] = 0;
        }
        unk60C = 0;
        unk468 = 1.0f;
        unk46C = 1.0f;
        unk470 = 1;
        unk3FC = -1;
    }
    virtual ~Struct_80253BD8();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual Struct_8001C9D4* fn_vt54(int* count);
    virtual void fn_vt58();
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);

    // Reads the dance's file
    void fn_80254030();
    void fn_80254254(int state);
    // Waits for the music, and runs the timeline
    void fn_802542D0();
    void fn_80254344(float dt);
    // Puts a dancer in a free place
    void fn_80254D30(const Struct_80026CAC& h, int player, bool cpu, float strength);
    // Adds an event to the timeline, keeping it in order
    void fn_80254D8C(Struct_80254D8C e);
    // Makes the timeline of the set that starts at event i
    void fn_802552AC(unsigned int i);
    // The dancer in place p (0 if there isn't one)
    Struct_802578C4* fn_80256234(int p);
    // The music's callback
    static void fn_80256288(Struct_800477D4* s, void* data, int x);
    // The name of icon i's widget
    const char* fn_802562B4(int i);
    void fn_findIcons();
    // Takes a free icon for a lane (-1 if none)
    int fn_802562F0(int lane, float time);
    void fn_8025648C(int i);
    // Moves the scrolling icons on, and hides them all
    void fn_80256530();
    void fn_80256680();
    // Counts a press towards a player's combo; the points it's worth
    int fn_80256708(int player, bool hit, int* bonus);

    /* 0x39C */ int unk39C;  // state
    /* 0x3A0 */ Struct_80256D48 unk3A0[4];
    /* 0x3D0 */ const char* unk3D0;  // the dance's file
    /* 0x3D4 */ float unk3D4;        // the turn's time
    /* 0x3D8 */ Struct_8009A2A8 unk3D8;  // the music
    /* 0x3DC */ bool unk3DC;             // the music has started
    /* 0x3E0 */ Struct_800477D4* unk3E0;  // the music
    /* 0x3E4 */ Struct_8001FEB4<Struct_80254D8C> unk3E4;  // the file's events
    /* 0x3F4 */ unsigned int unk3F4;                      // the next one
    /* 0x3F8 */ float unk3F8;                             // the time
    /* 0x3FC */ int unk3FC;                               // the last move
    /* 0x400 */ bool unk400;                              // a set is running
    /* 0x404 */ Struct_8001FEB4<Struct_80254D8C> unk404;  // the set's timeline
    /* 0x414 */ unsigned int unk414;                      // the next one
    /* 0x418 */ Struct_80009A94<int> unk418;              // the set's buttons
    /* 0x428 */ Struct_80009A94<int> unk428[4];           // each player's icons
    /* 0x468 */ float unk468;                             // how long an icon scrolls
    /* 0x46C */ float unk46C;                             // the time between buttons
    /* 0x470 */ int unk470;                               // the buttons in a set
    /* 0x474 */ float unk474;                             // the time a press may be off by
    /* 0x478 */ float unk478;                             // when the player's signal comes
    /* 0x47C */ const char* unk47C;                       // the icons' names
    /* 0x480 */ Struct_80253BD4 unk480[4];
    /* 0x4C0 */ Struct_802562B4 unk4C0[20];
    /* 0x600 */ int unk600;
    /* 0x604 */ int unk604;
    /* 0x608 */ int unk608;
    /* 0x60C */ int unk60C;  // the current move's points
    /* 0x610 */ int unk610[4];
    /* 0x620 */ Struct_80256708 unk620[2];
    /* 0x630 */ Struct_8001C9D4 unk630[4];
    /* 0x6F0 */ int unk6F0;  // the animation playing
};

// Makes a dance manager's part from its data
Struct_80253BD8* fn_80253CE8(Struct_80021F3C* o, Struct_80022270* data);
// A random move from min to max that isn't avoid
int fn_80253B00(int min, int max, int avoid);
// Registers the manager's script functions
void fn_80256C70(gmMachine* a_machine);

#endif
