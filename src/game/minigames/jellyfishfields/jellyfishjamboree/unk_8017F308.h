#ifndef GAME_UNK_8017F308_H
#define GAME_UNK_8017F308_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "game/system/unk_800DA9D0.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_800DB18C.h"
#include "game/objects/unk_800DC2D4.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017B4CC.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017C9DC.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "engine/math/unk_80007C74.h"

// Jellyfish Jamboree: The jellyfish's behaviour part (unk_8017F308.cpp), and helpers that it and
// the units after it use. Placeholder names throughout.

class gmMachine;
class gmThread;
class Struct_8018507C;
class Struct_80187194;

// The object handle is for (0 if there isn't one)
inline Struct_80021F3C* fn_lookUp(const Struct_80026CAC& handle) {
    Struct_80026CAC h(handle);
    Struct_80021F3C* o = fn_findObject(h);
    return o != 0 ? o : 0;
}

// The i'th handle in a list
inline const Struct_80026CAC& fn_item(const Struct_80009A94<Struct_80026CAC>& list, int i) {
    return list.unk0[i];
}

// A number from o's script
inline float fn_scriptFloat(const Struct_80021F3C* o, const char* key, const float& def) {
    return o->unk24->fn_8004766C(key, def);
}

// What a push on the jellyfish keeps
struct Struct_8017F308_Push {
    /* 0x00 */ bool unk0;
    /* 0x04 */ Struct_80007C74 unk4;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
};

// The jellyfish's behaviour part: it wanders, chases, dances, is netted, launched from the net,
// taken up by the extractor and zaps characters that come near
class Struct_8017F308 : public Struct_800DB18C {
public:
    Struct_8017F308();
    virtual ~Struct_8017F308();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    // 0x80184E2C
    virtual bool fn_vt40() { return false; }
    // Starts it wandering
    virtual void fn_vt44();
    // Does nothing when switched off
    virtual void fn_vt18();

    // Whether it's been out of sight for t and can be taken out
    bool fn_8017F5C4(float t);
    // Whether it was drawn this frame
    bool fn_8017F630();
    // Takes it out of the world when nothing can see it any more
    bool fn_8017F654();
    // Lets it out of the extractor
    void fn_8017F918(const Struct_80007C74& at);
    // Puts it in a net, or lets it out
    void fn_8017FA4C(Struct_80021F3C* o, bool captured);
    // Changes what it's doing
    void fn_8017FAB4(int state, bool force);
    // Reads its values from its script
    void fn_8017FDC0();
    // Whether it's inside the zone the manager tests
    bool fn_801800A0();
    void fn_801805D4(float dt);
    void fn_80180614(float dt);
    // Stops it where it hits the scenery
    void fn_801806C8();
    // How much longer it zaps for
    float fn_801808C0();
    void fn_801808F4(float dt);
    void fn_80180C70(float dt);
    void fn_80180D34(float dt);
    void fn_801811A4(float dt);
    // Turns a jellyfish aimed at a target towards it
    bool fn_80181584(const Struct_80026CAC& h);
    // Puts its movement part's speeds back
    void fn_801816F0();
    // Aims it from a character's net
    bool fn_80181784(Struct_80021F3C* player, const Struct_80007C74* pos, Struct_80007C74* dir);
    void fn_80181B54(float dt);
    void fn_80181C84(float dt);
    void fn_80182400(float dt);
    void fn_801824F8(float dt);
    void fn_80182604(float dt);
    void fn_80182810(float dt);
    // Pushes it
    void fn_801828C4(const Struct_80007C74* v, float a, float b);
    // Stops it chasing
    void fn_80182A34();
    // Whether it can be netted
    bool fn_80182AD4();
    float fn_80182B10();
    // Its size
    float fn_80182B1C();
    // Starts it dancing with another
    void fn_80182B48(Struct_80021F3C* other);
    // Whether it can start dancing
    bool fn_80182B98();
    // Puts it at pos facing dir
    void fn_80182C20(const Struct_80007C74& pos, Struct_80007C74 dir);
    float fn_80182E68();
    float fn_80182E70();
    // Launches it from a net
    void fn_80182E78(float speed, Struct_80021F3C* launcher, const Struct_80007C74& pos,
                     Struct_80007C74 dir, Struct_80021F3C* target);
    bool fn_801830EC();
    void fn_8018310C(Struct_80021F3C* o);
    bool fn_80183118(Struct_80021F3C* o);
    bool fn_80183144(Struct_80021F3C* o);
    // The extractor takes it
    void fn_801831A0(Struct_80021F3C* o);
    // Reaches the extractor
    void fn_80183250();
    Struct_80021F3C* fn_801833C8();
    // The manager's object
    Struct_80021F3C* fn_801833D0();
    bool fn_801834A0();
    // Asks its script what to do about a character or a net coming near
    void fn_80183590(Struct_80021F3C* o, const char* name);
    void fn_80183844(float dist, Struct_80021F3C* o);
    void fn_80183880(float dist, Struct_80021F3C* o);
    // Starts it chasing o
    void fn_801838BC(Struct_80021F3C* o);
    // Speeds it up
    void fn_80183948(float mult);
    // A whirlpool catches it
    bool fn_801839FC(Struct_80021F3C* o, bool onlyIfIdle, float dt);
    bool fn_80183BFC(Struct_80021F3C* o);
    // Where it'll be after dt
    Struct_80007C74 fn_80183C30(float dt);

    Struct_800DC534* fn_mover() const {
        return static_cast<Struct_800DC534*>(Struct_80023F8C::unk4->unk28);
    }
    Struct_8017B4CC* fn_object() {
        return static_cast<Struct_8017B4CC*>(fn_801833C8());
    }

    // What it's doing
    /* 0x54 */ int unk54;
    // Moved by a script
    /* 0x58 */ bool unk58;
    // How long it's been doing it
    /* 0x5C */ float unk5C;
    // Frames since it was switched on
    /* 0x60 */ unsigned int unk60;
    /* 0x64 */ float unk64;
    // Its dance partner
    /* 0x68 */ Struct_80026CAC unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ bool unk70;
    // Where the extractor let it out to
    /* 0x74 */ Struct_80007C74 unk74;
    /* 0x80 */ bool unk80;
    // Whether it's chasing, and who
    /* 0x81 */ bool unk81;
    /* 0x84 */ Struct_80026CAC unk84;
    /* 0x88 */ Struct_8019D108 unk88;
    // Who it's zapping, the extractor, what it's launched at, who launched it, who netted it
    /* 0xA8 */ Struct_80026CAC unkA8;
    /* 0xAC */ Struct_80026CAC unkAC;
    /* 0xB0 */ Struct_80026CAC unkB0;
    /* 0xB4 */ Struct_80026CAC unkB4;
    /* 0xB8 */ Struct_80026CAC unkB8;
    // Its distance from the net
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ bool unkCC;
    /* 0xCD */ bool unkCD;
    // Where it was last frame, whether that's set, and its velocity
    /* 0xD0 */ Struct_80007C74 unkD0;
    /* 0xDC */ bool unkDC;
    /* 0xE0 */ Struct_80007C74 unkE0;
    /* 0xEC */ Struct_8017F308_Push unkEC;
    // Its distance from the extractor
    /* 0x104 */ float unk104;
    /* 0x108 */ float unk108;
    // Values from its script
    /* 0x10C */ float unk10C;
    /* 0x110 */ float unk110;
    /* 0x114 */ float unk114;
    /* 0x118 */ float unk118;
    /* 0x11C */ float unk11C;
    /* 0x120 */ float unk120;
    /* 0x124 */ float unk124;
    /* 0x128 */ float unk128;
    /* 0x12C */ float unk12C;
    /* 0x130 */ float unk130;
    /* 0x134 */ float unk134;
    /* 0x138 */ float unk138;
    /* 0x13C */ float unk13C;
    /* 0x140 */ float unk140;
    /* 0x144 */ float unk144;
    /* 0x148 */ float unk148;
    /* 0x14C */ float unk14C;
    /* 0x150 */ float unk150;
    /* 0x154 */ float unk154;
    /* 0x158 */ float unk158;
    /* 0x15C */ float unk15C;
    // The movement part's speeds before anything changed them
    /* 0x160 */ float unk160;
    /* 0x164 */ float unk164;
    /* 0x168 */ float unk168;
    /* 0x16C */ float unk16C;
    // How much faster it's going
    /* 0x170 */ float unk170;
    /* 0x174 */ float unk174;
    // The manager's object
    /* 0x178 */ Struct_80026CAC unk178;
};

// 0x80185048
// b - a, wrapped into (-period/2, period/2]
template <class T>
T fn_80185048(T a, T b, T period) {
    T d = b - a;
    if (d > period / 2.0f) {
        return d - period;
    }
    if (d < -period / 2.0f) {
        return d + period;
    }
    return d;
}

// 0x80184E34
// Where the object will be after dt at its movement part's speed
template <class T>
Struct_80007C74 fn_80184E34(Struct_80021F3C* o, T* mover, float dt) {
    Struct_80007C74 p(0.0f, 0.0f, 0.0f);
    if (o != 0) {
        p = reinterpret_cast<const Struct_80007C74&>(o->fn_matrix().pos);
        if (mover != 0) {
            float speed = mover->fn_vtA0();
            Struct_80007C74 n = fn_facing(o);
            fn_normalize(n);
            p += n * speed * dt;
        }
    }
    return p;
}

// Makes the jellyfish's part for o from its data
Struct_8017F308* fn_8017F4FC(Struct_80021F3C* o, Struct_800DC068_Data* data);
// Registers the scripts' functions for it
void fn_80183DFC(gmMachine* a_machine);
// The scripts' functions
int fn_80183C64(gmThread* a_thread);
int fn_80183D3C(gmThread* a_thread);

#endif
