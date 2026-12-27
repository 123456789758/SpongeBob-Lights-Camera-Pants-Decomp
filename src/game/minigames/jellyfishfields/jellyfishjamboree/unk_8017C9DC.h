#ifndef GAME_UNK_8017C9DC_H
#define GAME_UNK_8017C9DC_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "game/system/unk_800DA790.h"
#include "gmCallScript.h"

// Jellyfish Jamboree: The mode part of the jellyfish extractor's object (unk_8017C9DC.cpp).
// Placeholder names throughout.

class Struct_8018C3A0;
struct Struct_80022270;

// The jellyfish extractor: its arm turns towards the jellyfish it can take, grabs them when
// they're in reach, squeezes them into the jar and lets them go again
class Struct_8017C9BC : public Struct_8002CE84 {
public:
    Struct_8017C9BC();
    virtual ~Struct_8017C9BC();
    // Destroys it
    virtual void fn_vt0C();
    // Gives the model its animation controller
    virtual bool fn_vt14();
    virtual void fn_vt18();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);

    // Where the arm reaches to in dt
    Struct_80007C74 fn_8017CCAC(float dt, bool reach);
    // Takes a jellyfish into the jar
    bool fn_8017CD9C(Struct_80021F3C* o);
    // Changes what it's doing (0 idle, 1 holding one, 2 squeezing, 3 letting go)
    void fn_8017CE40(int state, bool force);
    void fn_8017D010(float dt);
    // Turns the arm towards the direction it wants to face
    void fn_8017D014(float dt);
    // Lets the jellyfish in the jar go
    void fn_8017D100();
    // Idle with jellyfish in the jar: starts squeezing
    void fn_8017D3B0(float dt);
    // Scrolls the jam
    void fn_8017D420(float dt);
    // Picks the jellyfish to deal with
    void fn_8017D48C();
    // Whether grabbing now would meet the jellyfish
    bool fn_8017D70C(Struct_80021F3C* j) const;
    // Goes back to idle
    void fn_8017DA14();
    // Turns towards a jellyfish, and grabs it when it's about to pass
    void fn_8017DA70(Struct_80021F3C* j);
    // Faces the angle (within the turn's limits)
    void fn_8017DDD4(float angle);
    // Takes hold of a jellyfish
    void fn_8017DE84(Struct_80021F3C* j);
    // Where the arm's end is
    Struct_80007C74 fn_8017DF08();
    // Whether a jellyfish ahead is within range (squared)
    bool fn_8017E12C(Struct_80021F3C* j, float range);
    float fn_8017E180();
    float fn_8017E1A4() const;
    // Reads its values from its script
    void fn_8017E1CC();
    // Measures where the arm's end is from the object
    void fn_8017E334();
    // Plays its animations
    void fn_8017E518(float dt);
    // Plays the grab (true once it's far enough on)
    bool fn_8017E7DC(float dt);
    float fn_8017E898();
    float fn_8017E8A0() const;
    // Keeps the jellyfish in the jar at the arm's end
    void fn_8017E8A8();
    // Where the arm's bone is
    Struct_80007C74 fn_8017EA0C();
    // Its object
    Struct_8018C3A0* fn_8017EB30();

    /* 0x28 */ Struct_8001C9D4 unk28[4];  // idle, grab, release and squeeze
    /* 0xE8 */ Struct_8001CAB8 unkE8;
    /* 0x1C0 */ int unk1C0;    // what it's doing
    /* 0x1C4 */ float unk1C4;
    /* 0x1C8 */ float unk1C8;  // how long it's been squeezing
    /* 0x1CC */ Struct_80009A94<Struct_80026CAC> unk1CC;  // the jellyfish in the jar
    /* 0x1DC */ bool unk1DC;   // the release animation has started
    /* 0x1DD */ bool unk1DD;   // grabbing this frame
    /* 0x1DE */ bool unk1DE;   // the squeeze animation has started
    /* 0x1E0 */ Struct_80007C74 unk1E0;  // the direction the arm is turning to (zero if none)
    /* 0x1EC */ float unk1EC;  // how fast it turns (degrees a second)
    /* 0x1F0 */ bool unk1F0;   // back at the jar
    /* 0x1F1 */ bool unk1F1;   // squeezed
    /* 0x1F2 */ bool unk1F2;   // the grab has to finish first
    /* 0x1F4 */ float unk1F4;  // the jam's scroll, its rate and where it wraps
    /* 0x1F8 */ float unk1F8;
    /* 0x1FC */ float unk1FC;
    /* 0x200 */ bool unk200;   // stopped by a script
    /* 0x204 */ Struct_80007C74 unk204;  // the arm's end from the object
    /* 0x210 */ bool unk210;   // whether it's been measured
    /* 0x214 */ float unk214;  // the arm's reach
    // The values from the script
    /* 0x218 */ float unk218;  // the jar's capacity
    /* 0x21C */ float unk21C;  // the turn speeds (idle, grabbing)
    /* 0x220 */ float unk220;
    /* 0x224 */ float unk224;  // the turn's limits
    /* 0x228 */ float unk228;
    /* 0x22C */ float unk22C;  // the player's range
    /* 0x230 */ float unk230;  // the jellyfish's range
    /* 0x234 */ float unk234;  // how long a squeeze takes
    /* 0x238 */ float unk238;  // the turn speed back to the jar
    /* 0x23C */ float unk23C;  // how early in the animation it grabs
};

// Makes the extractor's part for o
Struct_8002CE84* fn_8017CBFC(Struct_80021F3C* o, Struct_80022270* data);

// 0x8017EE1C
// Calls a script function of o with another object
inline void fn_8017EE1C(const Struct_80021F3C* o, const char* name, const Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x8017F09C
// Calls a script function of o with a number
inline void fn_8017F09C(const Struct_80021F3C* o, const char* name, const int& n) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(n);
        gmCallScript::End();
    }
}

#endif
