#ifndef GAME_UNK_80187194_H
#define GAME_UNK_80187194_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "game/players/unk_800BE874.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BBC0.h"

// Jellyfish Jamboree: The net catcher's part (unk_80187194.cpp). Placeholder names throughout.

class Struct_8017BBC0;
class gmMachine;
class gmThread;
class Struct_801AB790;

class Struct_800331EC;

// Whether the computer steers the camera, and how long before it starts
struct Struct_80187194_Auto {
    /* 0x00 */ bool unk0;
    /* 0x04 */ float unk4;
};

// The net catcher's part: a character with a net on a pole that catches jellyfish and slings them
// out again, steered by a pad or by the computer
class Struct_80187194 : public Struct_800BE874 {
public:
    Struct_80187194();
    virtual ~Struct_80187194();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual int fn_vt38(const char* name, const char* value);
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // 0x8018C390
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 12;
        return unk39C;
    }
    // Names the animations
    virtual void fn_vt58();

    // Reads its values from its script
    void fn_8018756C();
    // Finds where the "freeze here" event is in the whirlpool animation
    void fn_8018782C();
    // Changes what it's doing
    void fn_80187AD4(int state, bool force);
    // Steers it from the pad
    void fn_80187E68(Struct_80023FF8* camera, Struct_80029550* pad, Struct_800331EC* mover);
    // Keeps it off the things it has bumped into
    void fn_80188550(Struct_80007C74* dir);
    // Reads the pad and works the net
    void fn_80188800(float dt);
    bool fn_80188AF4();
    // Lets every jellyfish out of the net
    void fn_80188B08();
    Struct_80021F3C* fn_80188BC8(const Struct_80007C74* dir);
    // Unused (stripped from the game)
    void fn_extractorReturn();
    // Lets the last jellyfish in the list out
    Struct_80021F3C* fn_80188C04(Struct_80009A94<Struct_80026CAC>* list, const Struct_80007C74* dir);
    // A whirlpool catches it
    bool fn_80188D4C(Struct_80021F3C* o, bool on, float dt);
    bool fn_80188E20(Struct_8017C9BC* part);
    bool fn_80188EC0();
    void fn_80188ED4(float dt);
    void fn_80188F58();
    // Nets the jellyfish the net passes
    void fn_80188F5C();
    // How long the pole is
    float fn_8018958C(bool b);
    Struct_8017BBC0* fn_801895F0();
    // The manager's object
    Struct_80021F3C* fn_801895F8();
    // The net's radius squared
    float fn_801896C0();
    float fn_80189704(unsigned int i);
    // Lets go of the sling
    void fn_80189734();
    // Extends the pole (1) or swipes the net (0)
    void fn_80189ADC(int mode);
    // How far the sling is pulled
    float fn_80189C38();
    // Ends the swipe or releases the pole
    void fn_80189CA4();
    void fn_80189E14(float dt);
    // Lets the computer work the net
    void fn_80189E18(float dt);
    // Whether it can't do anything
    unsigned char fn_80189F98();
    // Picks the animations
    void fn_8018A18C(float dt, Struct_800331EC* mover, Struct_8001DA18* anim);
    // Plays the whirlpool animation
    bool fn_8018A6A4(float dt);
    // Whether it's swiping
    bool fn_8018A788();
    // Plays the net's animations
    bool fn_8018A79C(float dt);
    float fn_8018AAF0();
    // A random number from min to max
    float fn_random(float min, float max) {
        return fn_lerp(min, max, fn_8018AAF0());
    }
    // How many more jellyfish the net has room for
    unsigned int fn_room() const { return 5 - unk5E0.unk4; }
    // Whether the pole is telescopic
    bool fn_8018AB1C(bool save);
    // Gives it a powerup
    void fn_8018AB5C(int powerup, float time);
    // Where the extractor is
    Struct_80007C74 fn_8018AEB8();
    // Where the net is
    Struct_80007C74 fn_8018AF2C();
    // The extractor's object
    Struct_80021F3C* fn_8018AFB8();

    Struct_8017BBC0* fn_player() {
        return fn_801895F0();
    }

    /* 0x39C */ Struct_8001C9D4 unk39C[12];
    // What it's doing
    /* 0x5DC */ int unk5DC;
    // The jellyfish in its net
    /* 0x5E0 */ Struct_80009A94<Struct_80026CAC> unk5E0;
    // What the net is doing, and for how long
    /* 0x5F0 */ int unk5F0;
    /* 0x5F4 */ float unk5F4;
    /* 0x5F8 */ bool unk5F8;
    /* 0x5F9 */ bool unk5F9;
    /* 0x5FA */ bool unk5FA;
    /* 0x5FB */ bool unk5FB;
    /* 0x5FC */ bool unk5FC;
    /* 0x5FD */ bool unk5FD;
    // Where the net was, and whether that's set
    /* 0x600 */ Struct_80007C74 unk600;
    /* 0x60C */ bool unk60C;
    /* 0x610 */ Struct_8019D108 unk610;
    // Its powerup, and how long it lasts
    /* 0x630 */ int unk630;
    /* 0x634 */ float unk634;
    // Where it was, whether that's set, and its velocity
    /* 0x638 */ Struct_80007C74 unk638;
    /* 0x644 */ bool unk644;
    /* 0x648 */ Struct_80007C74 unk648;
    // Time until it can swipe again
    /* 0x654 */ float unk654;
    /* 0x658 */ float unk658;
    /* 0x65C */ float unk65C;
    /* 0x660 */ float unk660;
    /* 0x664 */ bool unk664;
    // The directions it has bumped into
    /* 0x668 */ Struct_80007C74 unk668[5];
    /* 0x6A4 */ unsigned int unk6A4;
    // Values from its script
    /* 0x6A8 */ float unk6A8;
    /* 0x6AC */ float unk6AC;
    /* 0x6B0 */ float unk6B0;
    /* 0x6B4 */ float unk6B4;
    /* 0x6B8 */ float unk6B8;
    /* 0x6BC */ float unk6BC;
    /* 0x6C0 */ float unk6C0;
    /* 0x6C4 */ float unk6C4;
    /* 0x6C8 */ float unk6C8;
    /* 0x6CC */ float unk6CC;
    /* 0x6D0 */ float unk6D0;
    /* 0x6D4 */ float unk6D4;
    /* 0x6D8 */ float unk6D8;
    /* 0x6DC */ float unk6DC;
    /* 0x6E0 */ float unk6E0;
    /* 0x6E4 */ float unk6E4;
    /* 0x6E8 */ float unk6E8;
    // The extractor's object
    /* 0x6EC */ Struct_80026CAC unk6EC;
    /* 0x6F0 */ Struct_80187194_Auto unk6F0;
    // The computer player
    /* 0x6F8 */ Struct_801AB790* unk6F8;
    // The manager's object
    /* 0x6FC */ Struct_80026CAC unk6FC;
};

// Makes the catcher's part for o from its data
Struct_80187194* fn_801873F8(Struct_80021F3C* o, Struct_800BEBE8_Data* data);
// Registers the scripts' functions for the catcher
void fn_8018B7D8(gmMachine* m);
// The scripts' functions
int fn_8018B00C(gmThread* a_thread);
int fn_8018B2E8(gmThread* a_thread);
int fn_8018B3D0(gmThread* a_thread);
int fn_8018B608(gmThread* a_thread);

#endif
