#ifndef GAME_UNK_802B8354_H
#define GAME_UNK_802B8354_H

#include "engine/objects/parts/unk_80032EE0.h"
#include "game/objects/unk_80126BF0.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_802B9E6C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "game/system/unk_800DA790.h"
#include "gmCallScript.h"

// The Tide Piper: King Jellyfish's part (unk_802B8354.cpp), with its scripts' functions. The names
// are made up.

// King Jellyfish's part: hovers, wanders, zaps and saves
class Struct_802B83BC : public Struct_80126BF0 {
public:
    Struct_802B83BC();
    virtual ~Struct_802B83BC();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // Its owner
    Struct_802B9E6C* fn_owner() { return (Struct_802B9E6C*)Struct_80023F8C::unk4; }
    // Bobs up and down
    void fn_802B88D0(float dt, Struct_800331EC* mover);
    // Picks a random place in the area it hovers over. Inlined everywhere, so the name is ours
    void fn_randomPlace(float* x, float* z);
    // Wanders, or goes for the best target
    void fn_802B8994(float dt, Struct_800331EC* mover);
    // Zaps target
    void fn_802B9650(Struct_802B9E6C* o, Struct_80021F3C* target);
    // Does nothing while the scripts have it
    void fn_802B96F0(float dt);
    // Where the object called name is (false if there's none)
    bool fn_802B96F4(RwV3d* out, const char* name);

    /* 0x1A0 */ Struct_80026CAC unk1A0;  // the target
    /* 0x1A4 */ Struct_80007C74 unk1A4;  // where it's going
    /* 0x1B0 */ RwV3d unk1B0;  // where it starts
    /* 0x1BC */ RwV3d unk1BC;  // where the sentinel hover ends
    /* 0x1C8 */ float unk1C8;  // where it wanders
    /* 0x1CC */ float unk1CC;
    /* 0x1D0 */ float unk1D0;
    /* 0x1D4 */ float unk1D4;
    /* 0x1D8 */ float unk1D8;  // the bob's angle
    /* 0x1DC */ float unk1DC;  // the time since it picked a place
    /* 0x1E0 */ float unk1E0;  // the time since it zapped
    /* 0x1E4 */ float unk1E4;  // how long it still stays
    /* 0x1E8 */ int unk1E8;
    /* 0x1EC */ bool unk1EC;  // whether the scripts have it
    /* 0x1ED */ bool unk1ED;  // whether it's on the sentinel hover
    /* 0x1EE */ bool unk1EE;  // whether it's coming back from it
    /* 0x1EF */ bool unk1EF;  // whether it can zap
    /* 0x1F0 */ bool unk1F0;  // whether it's zapping
};

// Makes King Jellyfish's part on o
Struct_802B83BC* fn_802B83BC(Struct_80021F3C* o, Struct_80022270* data);

int fn_802B975C(gmThread* a_thread);
int fn_802B9860(gmThread* a_thread);

extern gmFunctionEntry lbl_803A22B0[];

// 0x802B9BEC
// Calls the script function name of o's with other as its argument
inline void fn_802B9BEC(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other)
{
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

// Registers the scripts' functions for King Jellyfish
void fn_802B9BA4(gmMachine* a_machine);

int fn_802B9A00(gmThread* a_thread);
int fn_802B9AD4(gmThread* a_thread);

#endif
