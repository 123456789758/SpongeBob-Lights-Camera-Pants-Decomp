#ifndef GAME_UNK_801C0A78_H
#define GAME_UNK_801C0A78_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_80009DAC.h"
#include "game/players/unk_800BE874.h"
#include "game/util/unk_801B81FC.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801B9DD4.h"
#include "game/system/unk_800DA790.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"

// Inflatable Pants: The inflating character's behaviour part (unk_801C0A78.cpp): a character that
// floats by being pumped up and is steered by where the air is let out. Placeholder names
// throughout.

class gmMachine;
class gmThread;
class Struct_80029550;
class Struct_800331EC;
class Struct_801B8A2C;
class Struct_800477D4;
struct Struct_8000DCDC;

// The character's settings, from its data
struct Struct_801C0D94_Params {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ const char* unk38;  // the name of the level's object
    /* 0x3C */ float unk3C[21];    // the movement's tuning
    /* 0x90 */ float unk90[6];     // the speed's and the hiss sound's tuning
    /* 0xA8 */ const char* unkA8;  // the hiss sound's name
};

// The data the part's made from
struct Struct_801C0D94_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ char unkC4[0xE8 - 0xC4];
    /* 0xE8 */ Struct_801C0D94_Params unkE8;
    /* 0x194 */ Struct_801B9994_Params unk194;
    /* 0x1C8 */ float unk1C8;
    /* 0x1CC */ unsigned char unk1CC;
};

// A value that may not be set yet
template <class T>
struct Struct_801C496C_Optional {
    Struct_801C496C_Optional() : unkSet(false) {}
    // Whether it's set to v
    bool operator==(const T& v) const { return unkSet && unk0 == v; }

    /* 0x00 */ T unk0;
    bool unkSet;  // after the value, at sizeof(T)
};

// A cooldown: it can go off once a frame, and only when its time's run out
struct Struct_801C14C4 {
    Struct_801C14C4() : unk0(0.0f), unk4(0.1f), unk8(true) {}
    bool fn_goOff() {
        if (unk8) {
            unk8 = false;
            bool ran = !(unk0 > 0.0f);
            unk0 = unk4;
            return ran;
        }
        return false;
    }

    // Steps it on by dt, for a new frame
    void fn_step(float dt) {
        unk8 = true;
        if (fn_left() > 0.0f) {
            unk0 -= dt;
        }
    }

    float fn_left() const {
        return unk0;
    }

    /* 0x00 */ float unk0;  // the time left
    /* 0x04 */ float unk4;  // the time between
    /* 0x08 */ bool unk8;   // whether it hasn't gone off this frame
};

// Something the character's way was blocked by
struct Struct_801C7A2C_Hit {
    Struct_801C7A2C_Hit()
        : unk0(0), unk4(0.0f, 0.0f, 0.0f), unk10(0.0f, 0.0f, 0.0f), unk1C(0.0f, 0.0f, 0.0f),
          unk28(-1.0f), unk2C(false) {}

    /* 0x00 */ Struct_80021F3C* unk0;  // the object (0 for the level)
    /* 0x04 */ Struct_80007C74 unk4;   // the point
    /* 0x10 */ Struct_80007C74 unk10;  // the normal
    /* 0x1C */ Struct_80007C74 unk1C;  // where the character was
    /* 0x28 */ float unk28;            // how far along the way (0-1)
    /* 0x2C */ bool unk2C;
};

// The inflating character's part
class Struct_801C0A78 : public Struct_800BE874 {
public:
    Struct_801C0A78();
    virtual ~Struct_801C0A78();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();
    virtual int fn_vt38(const char* name, const char* value);
    // 0x801CDD34
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 13;
        return unk39C;
    }
    // Names the animations
    virtual void fn_vt58();

    void fn_801C12FC(int state, bool force);
    void fn_801C13B0();
    void fn_801C13E8();
    void fn_801C1A2C(float dt);
    void fn_801C1C7C(float dt);
    Struct_80007C74 fn_801C236C(Struct_80007C74 v);
    bool fn_801C2460();
    void fn_801C2474(bool open);
    // Tells the scripts when it's blown up too far
    void fn_tellOverInflated();
    static bool fn_801C24BC(Struct_80021F3C* o, bool set, int mask58,
                            unsigned int mask5C);
    void fn_801C25EC(float dt, float x, float z);
    void fn_801C2AD8(float dt, Struct_80021F3C* camera, Struct_80029550* pad, Struct_800331EC* mover);
    bool fn_801C31D8();
    void fn_801C3274(float dt);
    void fn_801C3A20(bool off);
    void fn_801C3B8C(float dt);
    Struct_8001C9D4* fn_801C496C();
    bool fn_801C4998();
    void fn_801C49A0();
    void fn_801C4A68();
    float fn_801C4BB8();
    float fn_801C4D50();
    float fn_801C4DAC(const Struct_80007C74& p);
    float fn_801C4E20(const Struct_80007C74& p);
    void fn_801C4F1C(bool airborne);
    void fn_801C4F48(bool die);
    void fn_801C50B4(float dt);
    void fn_801C59FC();
    void fn_801C5BD4();
    void fn_801C5D54(float dt);
    float fn_801C6260();
    Struct_8000DCDC fn_801C62AC();
    Struct_8000DCDC fn_801C62F0();
    Struct_8000DCDC fn_801C6334();
    Struct_80021F3C* fn_801C6378();
    void fn_801C63B0(float angle, int axis);
    void fn_801C66E0(bool die);
    float fn_801C6764();
    void fn_801C6788(float dt);
    void fn_801C6DC4(Struct_80007C74* delta);
    bool fn_801C7060(const Struct_80007C74* from, const Struct_80007C74* to,
                     const Struct_80009A94<Struct_80026CAC>* list, Struct_801C7A2C_Hit* result);
    bool fn_801C7174(float radius, const Struct_80007C74* from, Struct_80009DAC* found,
                     const Struct_80009A94<Struct_80026CAC>* list, Struct_801C7A2C_Hit* result);
    bool fn_801C73DC(const Struct_80007C74* normal, Struct_801C7A2C_Hit* result);
    bool fn_801C7A2C(const Struct_80007C74* from, const Struct_8000A870* hit,
                     const Struct_80009A94<Struct_80026CAC>* list, Struct_801C7A2C_Hit* result,
                     bool* found);
    void fn_801C7BB0(Struct_80021F3C* other, const Struct_80007C74* point, Struct_80007C74 normal);
    void fn_801C8740(Struct_80021F3C* other, const Struct_80007C74* point, const Struct_80007C74* from,
                     const Struct_80007C74* pos);
    void fn_801C93A8(const Struct_801C7A2C_Hit* hit);
    void fn_801C9514(float speed, const Struct_80007C74* n, const Struct_80007C74* dir,
                     Struct_801C0A78* other);
    void fn_801C9868(const Struct_80007C74* v, bool limit);
    void fn_801CA0CC(float speed, int anim);
    float fn_801CA12C();
    float fn_801CA170();
    float fn_801CA204(float dt);
    bool fn_801CA374();
    void fn_801CA63C(bool jumping);
    bool fn_801CA85C();
    void fn_801CA864(float dt, float rate, const Struct_80007C74* dir);
    void fn_801CACEC(float dt);
    void fn_801CB24C();
    bool fn_isOnGround() { return unk659; }
    void fn_801CB418(float dt);
    Struct_801B8A2C* fn_801CBB44();
    Struct_80021F3C* fn_801CBB4C();
    void fn_801CBBF0(float dt);
    void fn_801CBF14(float dt);
    void fn_801CC1C4(float dt, Struct_800331EC* mover, Struct_8001DA18* anim);
    void fn_801CC6B0(bool on);
    float fn_801CCA9C();

    /* 0x39C */ Struct_8001C9D4 unk39C[13];  // the animations
    /* 0x60C */ int unk60C;                  // 0 in control, 1 starting again
    /* 0x610 */ Struct_80007C74 unk610;      // the velocity
    /* 0x61C */ Struct_80007C74 unk61C;      // the velocity before
    /* 0x628 */ Struct_80007C74 unk628;      // the velocity gravity's given
    /* 0x634 */ Struct_80007C74 unk634;      // the velocity gravity's given this frame
    /* 0x640 */ float unk640;                // until it can be pumped again
    /* 0x644 */ float unk644;                // since the last pump
    /* 0x648 */ bool unk648;
    /* 0x64C */ float unk64C;
    /* 0x650 */ bool unk650;  // whether gravity pulls on it
    /* 0x654 */ float unk654;
    /* 0x658 */ bool unk658;  // whether gravity is coming back
    /* 0x659 */ bool unk659;  // whether it's on the ground
    /* 0x65C */ Struct_80009A94<Struct_80026CAC> unk65C;  // what it's touching
    /* 0x66C */ bool unk66C;                              // whether it has burst
    /* 0x670 */ Struct_8001C9D4* unk670;
    /* 0x674 */ float unk674;  // the bump's strength
    /* 0x678 */ float unk678;  // the bump's time left
    /* 0x67C */ Struct_801C496C_Optional<int> unk67C;  // the bump's animation
    /* 0x684 */ float unk684;                          // how far it can still step up
    /* 0x688 */ bool unk688;                           // whether the valve is open
    /* 0x689 */ bool unk689;                           // whether scripts move it
    /* 0x68C */ Struct_801C496C_Optional<int> unk68C;  // the animation being played over
    /* 0x694 */ Struct_80007C74 unk694;
    /* 0x6A0 */ float unk6A0;
    /* 0x6A4 */ float unk6A4;
    /* 0x6A8 */ int unk6A8;
    /* 0x6AC */ int unk6AC;
    /* 0x6B0 */ bool unk6B0;
    /* 0x6B1 */ bool unk6B1;
    /* 0x6B2 */ bool unk6B2;  // whether it's jumping
    /* 0x6B3 */ bool unk6B3;
    /* 0x6B4 */ Struct_80007C74 unk6B4;  // the way it's turning to
    /* 0x6C0 */ unsigned char unk6C0;    // frames since it was pushed down
    /* 0x6C4 */ float unk6C4;
    /* 0x6C8 */ bool unk6C8;
    /* 0x6CC */ float unk6CC;
    /* 0x6D0 */ Struct_801C0D94_Params unk6D0;
    /* 0x77C */ char unk77C[0x784 - 0x77C];
    /* 0x784 */ Struct_80007C74 unk784;  // this frame's movement
    /* 0x790 */ Struct_801B9994 unk790;  // the air
    /* 0x7E8 */ Struct_801B81FC unk7E8;
    /* 0x800 */ Struct_801B81FC unk800;
    /* 0x818 */ Struct_801B81FC unk818;
    /* 0x830 */ Struct_801B9DD4* unk830;  // what steers it when no pad does
    /* 0x834 */ float unk834;             // how long it's been in its state
    /* 0x838 */ float unk838;
    /* 0x83C */ Struct_80007C74 unk83C;                             // the scripts' velocity
    /* 0x848 */ Struct_801C496C_Optional<Struct_80007C74> unk848;   // the ground below
    /* 0x858 */ Struct_801C496C_Optional<bool> unk858;              // whether gravity's off
    /* 0x85A */ bool unk85A;
    /* 0x85C */ int unk85C;
    /* 0x860 */ bool unk860;
    /* 0x864 */ float unk864;  // the stick across
    /* 0x868 */ Struct_80007C74 unk868;
    /* 0x874 */ Struct_801C14C4 unk874;  // the bump sound's cooldown
    /* 0x880 */ int unk880;              // how far it's got in dying
    /* 0x884 */ float unk884;
    /* 0x888 */ bool unk888;  // whether it's crossed the finish
    /* 0x88C */ float unk88C;
    /* 0x890 */ bool unk890;
    /* 0x894 */ float unk894;
    /* 0x898 */ bool unk898;
    /* 0x899 */ bool unk899;
    /* 0x89A */ bool unk89A;  // whether it's Plankton
    /* 0x89B */ bool unk89B;
    /* 0x89C */ Struct_800477D4* unk89C;  // the hiss
    /* 0x8A0 */ float unk8A0;             // the hiss's fade
    /* 0x8A4 */ float unk8A4;
    /* 0x8A8 */ float unk8A8;
    /* 0x8AC */ Struct_80026CAC unk8AC;  // the level's object
};

// Makes the part for o from its data
Struct_801C0A78* fn_801C0D94(Struct_80021F3C* o, Struct_801C0D94_Data* data);

// 0x801CD510
// Calls o's script function name with a flag
inline void fn_801CD510(const Struct_80021F3C* o, const char* name, const bool& b) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(b ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x801CD788
// Calls o's script function name with another object, a vector and a number
inline void fn_801CD788(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other,
                        const Struct_80007C74& v, const float& f) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::AddParamUser(
            gmVector3_Create(gmCallScript::Thread()->GetMachine(), &v.x));
        gmCallScript::AddParamFloat(f);
        gmCallScript::End();
    }
}

// 0x801CDAB4
// Calls o's script function name with another object
inline void fn_801CDAB4(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(other->unk24->fn_8004724C());
        gmCallScript::End();
    }
}

#endif
