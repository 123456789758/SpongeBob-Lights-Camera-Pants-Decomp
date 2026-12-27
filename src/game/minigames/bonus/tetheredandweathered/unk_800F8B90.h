#ifndef GAME_UNK_800F8B90_H
#define GAME_UNK_800F8B90_H

#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F6150.h"

class Struct_800DC534;
class Struct_800A76D8;

// Tethered & Weathered: The kite's behaviour (unk_800F8B90.cpp): the part of the kite object (type
// 0x3B) that flies it along its rope, swings it, drops it when it crashes, and keeps its string of
// points trailing behind it. Placeholder names throughout.

// A point of the kite's string: where it is and how fast it's moving
struct Struct_800F8B90_Point {
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
};

// The kite's behaviour part
class Struct_800F8B90 : public Struct_800BE874 {
public:
    Struct_800F8B90();
    virtual ~Struct_800F8B90();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on: finds its string's effect and puts the string at the kite
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // 0x800FCF90
    // The array of animations the kite blends (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 8;
        return unk39C;
    }
    // Names the animations: idle, zapped, crash, run and the rest
    virtual void fn_vt58();

    // Moves the string's points on by dt
    void fn_800FAC40(float dt);
    // Steers it by the pad (or lets it choose)
    void fn_800FB2C4(bool* turn, float dt);
    // Chooses what to do without a pad
    void fn_800FB630(bool* turn, bool* fire, float* x, float* y, float dt);
    void fn_800FBA74(float* x, float* y, float dt);
    // Starts the kite flying away from the walker that has just let it go
    void fn_800FBAB4();
    // Tells the walker and the script it's dropped what it was carrying
    void fn_800FBBB8(bool landed);
    // The position of the i'th pair of the string's points, and the difference of its two points
    Struct_80007C74 fn_800FBF54(int i);
    Struct_80007C74 fn_800FBF84(int i);
    // Keeps the kite in its plane
    void fn_800FBFD4();
    // Goes to the walker when it's carried (true when it's got there)
    bool fn_800FC028();
    // Pushes the kite by v (not below the floor)
    void fn_800FC4BC(Struct_80007C74 v);
    // Plays the animations (while the script has it)
    void fn_800FC524(float dt);
    // How fast a wind takes it along
    float fn_windSpeed(float wind);

    /* 0x39C */ Struct_8001C9D4 unk39C[8];
    // The kite's drift: how long till it goes to another place, where it is and where it's going
    // (relative to where the wind and the rope put it)
    /* 0x51C */ float unk51C;
    /* 0x520 */ Struct_80007C74 unk520;
    /* 0x52C */ Struct_80007C74 unk52C;
    // How fast it climbs, how it's tilted up, which way it faces (-1 or 1) and is to face
    /* 0x538 */ float unk538;
    /* 0x53C */ float unk53C;
    /* 0x540 */ float unk540;
    /* 0x544 */ float unk544;
    // Whether the rope's (nearly) as long as it goes
    /* 0x548 */ bool unk548;
    // How fast it falls when it crashes, and flies off when it's let go
    /* 0x54C */ Struct_80007C74 unk54C;
    /* 0x558 */ float unk558;
    /* 0x55C */ bool unk55C;
    // Its state: 0 flies, 1 the script has it, 2 (still flying) zapped, 3 falls, 4 has crashed, 5 goes
    // back to the walker, 6 is carried by it, 7 flies off again, 8 goes back for the change over
    /* 0x560 */ int unk560;
    // How long it's been stunned
    /* 0x564 */ float unk564;
    /* 0x568 */ int unk568;
    // A push it was given, wearing off
    /* 0x56C */ Struct_80007C74 unk56C;
    // The bones the string's on and it's carried by
    /* 0x578 */ int unk578;
    /* 0x57C */ int unk57C;
    // The model of the kite, how fast it folds and unfolds, and how it's scaled
    /* 0x580 */ Struct_80026CAC unk580;
    /* 0x584 */ float unk584;
    /* 0x588 */ float unk588;
    /* 0x58C */ Struct_80007C74 unk58C;
    // Its warping: how far on each of its three waves is, how strong it is and is to be
    /* 0x598 */ float unk598;
    /* 0x59C */ float unk59C;
    /* 0x5A0 */ float unk5A0;
    /* 0x5A4 */ float unk5A4;
    /* 0x5A8 */ float unk5A8;
    /* 0x5B0 */ Struct_80104D88_Matrix unk5B0;
    // What its data gives it: how it's pitched when it flies, how far it tilts down and up and how
    // fast, how long the rope is, how fast the wind takes it (tilted, and always), and the rest
    /* 0x5F0 */ float unk5F0;
    /* 0x5F4 */ float unk5F4;
    /* 0x5F8 */ float unk5F8;
    /* 0x5FC */ float unk5FC;
    /* 0x600 */ float unk600;
    /* 0x604 */ float unk604;
    /* 0x608 */ float unk608;
    /* 0x60C */ float unk60C;
    /* 0x610 */ float unk610;
    /* 0x614 */ float unk614;
    /* 0x618 */ float unk618;
    /* 0x61C */ float unk61C;
    /* 0x620 */ float unk620;
    /* 0x624 */ float unk624;
    /* 0x628 */ float unk628;
    /* 0x62C */ float unk62C;
    /* 0x630 */ float unk630;
    /* 0x634 */ float unk634;
    /* 0x638 */ float unk638;
    /* 0x63C */ float unk63C;
    /* 0x640 */ float unk640;
    /* 0x644 */ float unk644;
    /* 0x648 */ float unk648;
    /* 0x64C */ int unk64C;
    /* 0x650 */ float unk650;
    /* 0x654 */ int unk654;
    // The string: its points, and the effect that draws it
    /* 0x658 */ Struct_80009A94<Struct_800F8B90_Point> unk658;
    /* 0x668 */ Struct_800A76D8* unk668;
    /* 0x66C */ int unk66C;
    /* 0x670 */ float unk670;
    /* 0x674 */ float unk674;
    /* 0x678 */ float unk678;
    /* 0x67C */ float unk67C;
    /* 0x680 */ const char* unk680;
    // Whether the change over's done
    /* 0x684 */ bool unk684;
    /* 0x688 */ float unk688;
    /* 0x68C */ float unk68C;
    /* 0x690 */ float unk690;
    /* 0x694 */ float unk694;
    /* 0x698 */ float unk698;
    /* 0x69C */ float unk69C;
    /* 0x6A0 */ float unk6A0;
    /* 0x6A4 */ float unk6A4;
};

// Draws the kite's string: the effect is put at each of its points in turn before the kite is drawn
void fn_800FBE2C(Struct_80042090* part);

// Makes the part for o from its data
Struct_800F8B90* fn_800F8DBC(Struct_80021F3C* o, Struct_80022270* data);

#endif
