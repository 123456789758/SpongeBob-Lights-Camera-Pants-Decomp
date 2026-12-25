#ifndef GAME_UNK_802384A8_H
#define GAME_UNK_802384A8_H

#include "engine/files/unk_80063AFC.h"
#include "game/players/unk_800BE874.h"
#include "game/minigames/jail/breakinout/unk_802350B4.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/jail/breakinout/unk_8021F854.h"

// Breakin' Out: The mode part of a player (unk_802384A8.cpp). Placeholder names throughout.

class Struct_8023009C;
class Struct_800331EC;
class Struct_800477D4;
class Struct_80225C48;

// An inmate the player carries: where it sits in the trolley, where it goes when let out, and itself
struct Struct_802384A8_Slot {
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_80026CAC unk18;
};

// Whether the walking animation can be used again, and how long until it can
struct Struct_802384A8_Steer {
    /* 0x00 */ bool unk0;
    /* 0x04 */ float unk4;
};

// The data the part is made from
struct Struct_802384A8_Data : public Struct_800BEBE8_Data {
    /* 0x0C4 */ float unkC4;
    /* 0x0C8 */ float unkC8;
    /* 0x0CC */ float unkCC;
    /* 0x0D0 */ float unkD0;
    /* 0x0D4 */ float unkD4;
    /* 0x0D8 */ float unkD8;
    /* 0x0DC */ float unkDC;
    /* 0x0E0 */ float unkE0;
    /* 0x0E4 */ float unkE4;
    /* 0x0E8 */ float unkE8;
    /* 0x0EC */ float unkEC;
    /* 0x0F0 */ float unkF0;
    /* 0x0F4 */ float unkF4;
    /* 0x0F8 */ float unkF8;
    /* 0x0FC */ float unkFC;
    /* 0x100 */ float unk100;
    /* 0x104 */ const char* unk104;
    /* 0x108 */ const char* unk108;
    /* 0x10C */ float unk10C;
    /* 0x110 */ float unk110;
    /* 0x114 */ float unk114;
    /* 0x118 */ float unk118;
    /* 0x11C */ float unk11C;
    /* 0x120 */ float unk120;
};

// The player: it pushes a laundry trolley about, collects inmates in it, lets them go at the
// springpads, and bumps into the other players
class Struct_802384A8 : public Struct_800BE874 {
public:
    Struct_802384A8();
    virtual ~Struct_802384A8();
    virtual void fn_vt0C();
    virtual bool fn_vt14();
    virtual void fn_vt18();
    virtual void fn_vt2C(float dt);
    // 0x80242408
    // Its animations
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 15;
        return unk5D8;
    }
    virtual void fn_vt58();

    // Whether o's player can be interacted with
    bool fn_80238C94(Struct_8023009C* light);
    // Grabs the player (or lets it go with the given speed, when h is 0)
    void fn_8023944C(const Struct_80026CAC* h, float speed);
    // Where it is held while grabbed
    Struct_80007C74 fn_80239548();
    // Where it is
    Struct_80007C74 fn_802396E8();
    // Whether it can be grabbed
    bool fn_8023970C();
    // Takes a containment spot for it, and gives it back
    Struct_80007C74 fn_80239764();
    void fn_80239810();
    // Adds or takes out an object of the ones it's at
    void fn_80239864(Struct_8023009C* light, bool add);
    // Whether it has been at one long enough
    bool fn_80239A50();
    // Where the trolley is, on it and in the world
    Struct_80007C74 fn_80239AA0();
    Struct_80007C74 fn_80239ABC();
    // Whether it has inmates in the air, and whether it's docked
    bool fn_80239B40();
    bool fn_80239B54();
    // Turns its collision with the walls off, or back on
    void fn_80239B5C(bool off);
    // The rumble's strength
    float fn_80239BF0();
    // Sets the animations' speeds from the data (once)
    void fn_80239C1C();
    // How long it has been at the object
    float fn_80239CF8();
    // Whether it can be taken out of the game
    bool fn_80239D08();
    // Where the trolley's bone is
    Struct_80031DC8_Matrix fn_80239EBC(bool keepLocal);
    // Lets its inmates out (how: 0 all spilled, 1 all put away)
    void fn_8023A0DC(int how);
    bool fn_8023A3C0();
    bool fn_8023A3EC(const Struct_80026CAC* h);
    bool fn_8023A418();
    void fn_8023A440(int state, bool force);
    // Moves it: by the player, and by the pad
    void fn_8023A64C(float dt);
    void fn_8023A8CC(float dt);
    // Docks at a sheet rope
    void fn_8023B12C(float dt);
    void fn_8023B6B0(float dt, bool force, const Struct_80007C74* pos,
                     const Struct_802350B4_Home* dock);
    void fn_8023BAB8(float dt);
    void fn_8023BB78(float dt);
    void fn_8023BB7C(float dt);
    // Climbs onto the ground it's beside
    void fn_8023BBD4(float dt);
    void fn_8023BE34(float dt);
    void fn_8023C054(float dt);
    void fn_8023C21C();
    // The primary button
    void fn_8023C3A4();
    void fn_8023C5DC(float dt, bool held);
    void fn_8023C818(bool dashing);
    // How far the wind up has got
    float fn_8023C89C();
    bool fn_8023C8D0();
    void fn_8023C8E8(const Struct_802350B4_Home* dock, int reason);
    bool fn_8023C970();
    bool fn_8023CDF4(Struct_80021F3C* o);
    unsigned int fn_8023CF0C();
    void fn_8023D27C(float dt, const Struct_80007C74* dir);
    // Bumps into what it touches
    void fn_8023D660(float dt);
    Struct_80007C74 fn_8023D860();
    float fn_8023D8FC();
    void fn_8023D948(float dt, Struct_80021F3C* o);
    void fn_8023E3A4(float dt, Struct_80021F3C* o);
    void fn_8023E9BC(float dt, Struct_80021F3C* o);
    void fn_8023EA80(float dt, float speed, Struct_80021F3C* o, const Struct_80007C74* pos,
                     const Struct_80007C74* dir);
    void fn_8023F1FC(float speed, const Struct_80007C74* dir, const Struct_80007C74* fwd,
                     bool dashing, Struct_802384A8* other, bool otherDashing);
    void fn_8023F738(const Struct_80007C74* vel, bool otherDashing, const Struct_80007C74* push);
    float fn_8024005C(float speed, float scale, float add);
    void fn_80240098();
    void fn_802401E4(float angle, float spread);
    // The manager
    Struct_80225C48* fn_802403B4();
    void fn_80240458(float dt, const Struct_80007C74* to);
    void fn_8024066C(float dt);
    void fn_8024093C(float dt);
    // Sets the animations' weights
    void fn_80240BDC();
    void fn_80240D08();
    // Plays an animation through
    void fn_80240F74(int anim);

    // The movement part
    Struct_800331EC* fn_mover() const;

    /* 0x39C */ int unk39C;                 // its state
    /* 0x3A0 */ int unk3A0;                 // the jump to the ground's progress
    /* 0x3A4 */ float unk3A4;               // how long it has been in its state
    /* 0x3A8 */ float unk3A8;               // how long it has been docking
    /* 0x3AC */ bool unk3AC;
    /* 0x3B0 */ Struct_80007C74 unk3B0;     // the push away from other players
    /* 0x3BC */ Struct_80007C74 unk3BC;     // the push before
    /* 0x3C8 */ Struct_80007C74 unk3C8;
    /* 0x3D4 */ Struct_80007C74 unk3D4;     // its velocity
    /* 0x3E0 */ Struct_80007C74 unk3E0;     // where the trolley is on it
    /* 0x3EC */ Struct_80009A94<Struct_80026CAC> unk3EC;  // what it touched this frame
    /* 0x3FC */ Struct_80009A94<Struct_80026CAC> unk3FC;  // the springpads it has touched
    /* 0x40C */ Struct_80026CAC unk40C;     // who grabbed it
    /* 0x410 */ Struct_802350B4_Home unk410;  // the dock it's near
    /* 0x424 */ bool unk424;                // near a dock
    /* 0x425 */ char unk425[3];
    /* 0x428 */ bool unk428;
    /* 0x42C */ Struct_80009A94<Struct_80026CAC> unk42C;  // the objects it's at
    /* 0x43C */ bool unk43C;                // dashing
    /* 0x440 */ float unk440;
    /* 0x444 */ Struct_80009A94<Struct_802384A8_Slot> unk444;  // its free places
    /* 0x454 */ Struct_80009A94<Struct_802384A8_Slot> unk454;  // its inmates
    /* 0x464 */ Struct_80009A94<Struct_802384A8_Slot> unk464;  // the ones on their way in
    /* 0x474 */ Struct_802350B4_Home unk474;  // the dock it's on
    /* 0x488 */ bool unk488;                // docked
    /* 0x489 */ char unk489[3];
    /* 0x48C */ bool unk48C;
    /* 0x490 */ float unk490;               // how hard it was bumped
    /* 0x494 */ float unk494;               // how much bump it can still take
    /* 0x498 */ float unk498;
    /* 0x49C */ float unk49C;
    /* 0x4A0 */ Struct_80007C74 unk4A0;     // the way it's steered
    /* 0x4B0 */ Struct_80104D88_Matrix unk4B0;  // the frame's matrix
    /* 0x4F0 */ Struct_80104D88_Matrix unk4F0;  // the movement since the last frame
    /* 0x530 */ unsigned int unk530;        // its collision object's masks
    /* 0x534 */ unsigned int unk534;
    /* 0x538 */ Struct_802350B4_Mark unk538;  // its containment spot
    /* 0x548 */ bool unk548;                // it has a spot
    /* 0x549 */ char unk549[3];
    /* 0x54C */ bool unk54C;
    /* 0x54D */ bool unk54D;
    /* 0x54E */ bool unk54E;                // it collides with the walls
    /* 0x550 */ int unk550;                 // the animation playing through
    /* 0x554 */ bool unk554;
    /* 0x555 */ char unk555[3];
    /* 0x558 */ bool unk558;
    /* 0x559 */ char unk559[3];
    /* 0x55C */ Struct_8009A2A8 unk55C;     // its running sound
    /* 0x560 */ float unk560;               // its time
    /* 0x564 */ float unk564;               // when it got to the object
    /* 0x568 */ float unk568;
    /* 0x56C */ float unk56C;
    /* 0x570 */ Struct_80026CAC unk570;     // the manager
    /* 0x574 */ float unk574;               // how near a dock is
    /* 0x578 */ float unk578;
    /* 0x57C */ float unk57C;
    /* 0x580 */ float unk580;               // the time to wind up
    /* 0x584 */ float unk584;               // the dash's speed
    /* 0x588 */ float unk588;               // the places' height
    /* 0x58C */ float unk58C;               // the places' radius, in and out
    /* 0x590 */ float unk590;
    /* 0x594 */ float unk594;
    /* 0x598 */ float unk598;               // the walking and running speeds
    /* 0x59C */ float unk59C;
    /* 0x5A0 */ float unk5A0;               // how long to be at an object
    /* 0x5A4 */ float unk5A4;
    /* 0x5A8 */ float unk5A8;               // the trolley's offset from its bone
    /* 0x5AC */ float unk5AC;
    /* 0x5B0 */ float unk5B0;
    /* 0x5B4 */ const char* unk5B4;         // the trolley's bone
    /* 0x5B8 */ const char* unk5B8;         // the manager's name
    /* 0x5BC */ float unk5BC;               // the speeds the running sound changes between
    /* 0x5C0 */ float unk5C0;
    /* 0x5C4 */ float unk5C4;
    /* 0x5C8 */ float unk5C8;
    /* 0x5CC */ float unk5CC;
    /* 0x5D0 */ float unk5D0;
    /* 0x5D4 */ int unk5D4;                 // the trolley's bone
    /* 0x5D8 */ Struct_8001C9D4 unk5D8[15];  // its animations
    /* 0x8A8 */ Struct_802384A8_Steer unk8A8;
    /* 0x8B0 */ Struct_8021F870* unk8B0;    // its computer player (0 if a person plays it)
    /* 0x8B4 */ Struct_800477D4* unk8B4;    // the running sound
    /* 0x8B8 */ Struct_8006C9A0 unk8B8;     // the signals scripts wait on
    /* 0x8C8 */ bool unk8C8;                // the speeds are set
};

// Makes a player's part for o from its data
Struct_802384A8* fn_802388D4(Struct_80021F3C* o, Struct_80022270* data);

// Script functions
int fn_80240F8C(gmThread* a_thread);
int fn_80241078(gmThread* a_thread);
int fn_80241144(gmThread* a_thread);
int fn_8024126C(gmThread* a_thread);
// Registers them
void fn_8024135C(gmMachine* a_machine);

// The handle in list nearest to pos
template <class T>
T fn_80242418(const Struct_80009A94<T>& list, const Struct_80007C74* pos,
              bool (*filter)(const T*, void*), void* context);

#endif
