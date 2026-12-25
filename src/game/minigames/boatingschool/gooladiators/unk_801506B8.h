#ifndef GAME_UNK_801506B8_H
#define GAME_UNK_801506B8_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/files/unk_80063AFC.h"
#include "game/players/unk_800BE874.h"

// Goo-ladiators: The part of the pinball rider, the type 0x48 object (unk_801506B8.cpp): it rides
// the pinball around the table, steers it by the pad, bumps it into other riders and the walls, can
// be picked up by the hook and carried back, and tells the scripts what happens. It is also what
// the computer player of unk_8016D018 steers, and what the goo launcher tells what it hit.
// Placeholder names throughout.

class gmMachine;
class Struct_80009DAC;
class Struct_800477D4;
class Struct_8014AAD8;
class Struct_8015C524;
class Struct_8016B468;
class Struct_8016D034;
struct Struct_8016BE50_Pair;

// What the rider's part is made from (the characters' data, and what the table needs on top)
struct Struct_8015099C_Data : public Struct_800BEBE8_Data {
    // The name of the table's object, and the bone the hook holds the rider by and the name of what
    // it's called, and how high the hook lets go of it
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ const char* unkC8;
    /* 0xCC */ const char* unkCC;
    /* 0xD0 */ float unkD0;
    // How hard the goo throws it, the name of the goo's object and how long it is
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ const char* unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ float unkF8;
    /* 0xFC */ float unkFC;
    /* 0x100 */ float unk100;
    /* 0x104 */ float unk104;
    /* 0x108 */ float unk108;
    /* 0x10C */ float unk10C;
    /* 0x110 */ float unk110;
    /* 0x114 */ float unk114;
    /* 0x118 */ float unk118;
    /* 0x11C */ float unk11C;
};

class Struct_800331EC;

// The numbers of a computer player, kept in its rider's part
struct Struct_801506B8_Skill {
    /* 0x00 */ bool unk0;
    /* 0x04 */ float unk4;
    // How far it keeps from the edge, how long it waits before it goes for an item, and how far it
    // looks for one
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    // How long it charges at its target, the longest it stops for and how often, how badly it
    // aims, and how long it takes to react at the start
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
};

// What a rider keeps of the last thing it was pushed by: which way, how much so far, who, what
// kind of thing it was (1 a wall, 2 another rider), when, and whether it was sent on by another
struct Struct_801506B8_Push {
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_80026CAC unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ unsigned int unk20;
    /* 0x24 */ bool unk24;
};

// The bump animation that's playing (-1 none), its weight and the longest it lasts
struct Struct_801506B8_Bump {
    Struct_801506B8_Bump() { fn_reset(); }
    void fn_reset() {
        unk8 = 0.0f;
        unk4 = 0.0f;
        unk0 = -1;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
};

// The rider's part: it rides the pinball
class Struct_801506B8 : public Struct_800BE874 {
public:
    Struct_801506B8();
    virtual ~Struct_801506B8();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on: finds the table and the goo
    virtual bool fn_vt14();
    // It has no properties
    virtual bool fn_vt38(const char* name, const char* value);
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // Its animations (and how many)
    // 0x8015B4A4
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 12;
        return unk39C;
    }
    // Gives each animation its name and how it's played
    virtual void fn_vt58();

    // The table it rides on
    Struct_8014AAD8* fn_80150D20();
    // Hooks it (or lets it go, and drops it at speed f)
    void fn_80150DA8(const Struct_80026CAC* hook, float f);
    // Moves it to a state (to the one it's in already, if force)
    void fn_80151034(int state, bool force);
    // Takes the control away from the pad (or gives it back)
    void fn_80151240(bool scripted);
    // Whether it can be picked up now
    bool fn_80151280() const;
    // Starts or stops it bumping into the other riders
    void fn_801512F4(bool on);
    // Steps the sound it makes riding on by dt
    void fn_801518C8(float dt);
    // The states: 3 (back on the table), 2 (hooked, in fn_80153C00), 1 (in the air), 0 (riding)
    void fn_80151B14(float dt);
    void fn_80151C64(float dt);
    void fn_80151D18(float dt);
    // Whether it's fallen far enough
    bool fn_80151D00() const;
    // How far from the middle its ball reaches
    float fn_80151EA4() const;
    // Whether it's gone off the edge of the table
    bool fn_80151FBC() const;
    // Moves it along its speed for dt, bouncing off what it hits (and how much of dt was left)
    float fn_80152300(Struct_80009A94<Struct_80009DAC*>* hits, bool all, float dt);
    // Whether its goo is out
    bool fn_80152810();
    // Lets go of its goo
    void fn_80152844();
    void fn_8015289C();
    // Sets the goo's numbers from how far it's charged, and throws it
    void fn_80152910(float f);
    void fn_801529B8(bool b);
    // Reads the numbers the script gives it
    void fn_80152BF0();
    // The goo's part
    Struct_8015C524* fn_80152E80();
    // Steers it by the pad (or the computer player) and moves it
    void fn_80152ED8(float dt);
    // Walks it to the point a script's given it
    void fn_8015324C(float dt);
    // How good a computer player it is (0 to 1)
    float fn_80153BD4();
    void fn_80153C00(float dt);
    void fn_80153C48();
    // Chooses the animations by how it's going
    void fn_80153CF8(Struct_800331EC* mover, Struct_8001DA18* anim, float dt);
    // Bumps it into another rider
    void fn_801544D0(Struct_80021F3C* other, const Struct_80007C74* p, const Struct_80007C74* n);
    // Shares out a bump along axis between it and the other rider
    void fn_80155254(const Struct_80007C74* axis, const Struct_80007C74* dir,
                     Struct_801506B8* other, float speed);
    // Pushes it by v: how (0 free, 1 a script, 2 another rider, 3 braking, 4 steering), and who
    // pushed it
    void fn_8015531C(const Struct_80007C74* v, int how, Struct_80021F3C* who);
    bool fn_80155CEC() const;
    // Stops or interrupts the charging of a throw
    void fn_80155CF4(bool reset);
    // Reads the pad
    void fn_80155D48(float dt);
    // Slows it down
    void fn_80156384(float dt);
    // Charges a throw while the button's held (and lets it go when it's let go)
    bool fn_801566A0(bool held, float dt);
    void fn_80156874();
    // How far its charge has gone (0 to 1)
    float fn_801568F4() const;
    // Told that the launcher p has touched it, or caught it
    void fn_80156920(Struct_8016B468* p);
    void fn_80156D20(Struct_8016B468* p);
    // Forgets what pushed it last
    void fn_80157620();
    // Tells the scripts it's been pushed by who
    void fn_801576B4(Struct_80021F3C* who);
    void fn_801577D8();
    // Remembers what pushed it
    void fn_80157804(int kind, const Struct_80026CAC* who, const Struct_801506B8_Push* push, float a,
                     float b);
    void fn_80157998(const Struct_801506B8_Push* push);
    // Whether it has to forget the push (and how long it keeps it)
    bool fn_80157A44(float* time);
    void fn_80157B44(const Struct_80007C74* n);
    bool fn_80157BC8(const Struct_80007C74* n);
    float fn_801580D0() const;
    // Sets its speed on the floor from v
    void fn_80158108(const Struct_8016BE50_Pair* v);
    // Sets which of its animations play for a bump along v
    void fn_80158138(const Struct_8016BE50_Pair* v);
    void fn_801588C4(int anim, float a, float b);
    // Runs its goo into another rider's
    void fn_8015899C(Struct_8016B468* ballA, Struct_801506B8* other, Struct_8016B468* ballB,
                     const Struct_800059D4& contact, float tA, float tB);
    // How far it takes to stop after t, and how fast it can go
    float fn_80158B80(float t) const;
    float fn_80158B94();
    // Gives the goo's numbers to the script (or takes them from it)
    void fn_80158BD8(bool set);
    // Finds the floor height under it
    void fn_80158D14(const Struct_80007C74* p) const;
    // Calls the script's function name with f, and without
    void fn_80159914(const char* name, float f);
    void fn_80159B8C(const char* name);
    // Steers it by the computer player's wishes
    void fn_80159DEC(float dt);

    // The object it's a part of
    Struct_80021F3C* fn_owner() const { return Struct_80023F8C::unk4; }

    // Its animations: idle, riding forward, back, left, right, ringing out, hanging from the line,
    // dropping, bumped forward, left, right, and launched by the goo
    /* 0x39C */ Struct_8001C9D4 unk39C[12];
    // The bump animation that's playing
    /* 0x5DC */ Struct_801506B8_Bump unk5DC;
    // The computer player's numbers
    /* 0x5E8 */ Struct_801506B8_Skill unk5E8;
    // The names of the table's object and the goo's object, and the numbers from its data
    /* 0x614 */ const char* unk614;
    /* 0x618 */ const char* unk618;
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
    // The table's object, what's holding it, the goo's object and the last thing it hit
    /* 0x644 */ Struct_80026CAC unk644;
    /* 0x648 */ Struct_80026CAC unk648;
    /* 0x64C */ Struct_80026CAC unk64C;
    /* 0x650 */ Struct_80026CAC unk650;
    // Its speed, what it's being steered towards, which way, and its speed when the goo threw it
    /* 0x654 */ Struct_80007C74 unk654;
    /* 0x660 */ Struct_80007C74 unk660;
    /* 0x66C */ Struct_80007C74 unk66C;
    /* 0x678 */ Struct_80007C74 unk678;
    /* 0x684 */ Struct_801506B8_Push unk684;
    // How long it's been since the push, and how far it's fallen
    /* 0x6AC */ float unk6AC;
    /* 0x6B0 */ float unk6B0;
    // 0 riding, 1 in the air, 2 hooked, 3 back on the table
    /* 0x6B4 */ int unk6B4;
    // The point a script walks it to
    /* 0x6B8 */ Struct_80007C74 unk6B8;
    /* 0x6C4 */ bool unk6C4;
    /* 0x6C5 */ char unk6C5[3];  // not used
    // Whether it's stopping first
    /* 0x6C8 */ bool unk6C8;
    // Which way the point was, and the way it turns to when it's there
    /* 0x6CC */ Struct_80007C74 unk6CC;
    /* 0x6D8 */ Struct_80007C74 unk6D8;
    // Whether a script has taken the control away
    /* 0x6E4 */ bool unk6E4;
    // The step its state's at
    /* 0x6E8 */ unsigned int unk6E8;
    /* 0x6EC */ bool unk6EC;
    /* 0x6ED */ bool unk6ED;
    // Whether the charge sound plays, whether it's charging, and whether the charge was interrupted
    /* 0x6EE */ bool unk6EE;
    /* 0x6EF */ bool unk6EF;
    /* 0x6F0 */ bool unk6F0;
    // How long it's been charging
    /* 0x6F4 */ float unk6F4;
    /* 0x6F8 */ int unk6F8;
    /* 0x6FC */ bool unk6FC;
    // The computer player (0 when a pad steers it)
    /* 0x700 */ Struct_8016D034* unk700;
    // The riding and charging sounds
    /* 0x704 */ Struct_800477D4* unk704;
    /* 0x708 */ Struct_800477D4* unk708;
    // How long before the ram sound may play again, how long it's been going, and when it was last
    // caught
    /* 0x70C */ float unk70C;
    /* 0x710 */ float unk710;
    /* 0x714 */ float unk714;
    // Signals the scripts waiting for it
    /* 0x718 */ Struct_8006C9A0 unk718;
    // The longest it charges before it's thrown itself, the charge sound's pitches
    /* 0x728 */ float unk728;
    /* 0x72C */ float unk72C;
    /* 0x730 */ float unk730;
    /* 0x734 */ float unk734;
    // The riding sound's speeds, volumes and pitches
    /* 0x738 */ float unk738;
    /* 0x73C */ float unk73C;
    /* 0x740 */ float unk740;
    /* 0x744 */ float unk744;
    /* 0x748 */ float unk748;
    /* 0x74C */ float unk74C;
    // The ram sound's speeds and volumes
    /* 0x750 */ float unk750;
    /* 0x754 */ float unk754;
    /* 0x758 */ float unk758;
    /* 0x75C */ float unk75C;
    // The goo's strengths and lengths
    /* 0x760 */ float unk760;
    /* 0x764 */ float unk764;
    /* 0x768 */ float unk768;
    /* 0x76C */ float unk76C;
    /* 0x770 */ const char* unk770;
    /* 0x774 */ bool unk774;
};

// The height of the floor under the table (3.4e38 until it's found)
extern float lbl_804E5978;

// Makes the part for o from data
Struct_801506B8* fn_8015099C(Struct_80021F3C* o, Struct_8015099C_Data* data);
// Gives the rider type's functions to the scripts
void fn_80159DBC(gmMachine* a_machine);

#endif
