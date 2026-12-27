#ifndef GAME_UNK_8029A7D0_H
#define GAME_UNK_8029A7D0_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/unk_80027A14.h"

// Seahorse Stampede: The ball game (unk_8029A7D0.cpp): the mode part of the ball's object, which
// moves the ball, tracks who has it, passes and shoots it, and scores goals. The names are made up.

class gmMachine;
class gmThread;

class Struct_800331EC;

// A goal's transform: the matrix with its flags cleared. That it's a class of its own is a guess from
// where its constructor stands, right after the last function of unk_8029A7D0.cpp
struct Struct_802A07B4 : public Struct_800331EC_Matrix {
    Struct_802A07B4();
    using Struct_800331EC_Matrix::operator=;
};

// What the objects of the ball's type are made from
struct Struct_8029A838_Data : public Struct_80027AC4 {
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    // The ball's radius, gravity, how much it bounces, loses per bounce, and its friction
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    // How hard it's kicked away, passed (and dribbled), and shot
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    // The names of the goal posts, and the distance a shot needs to be clear by
    /* 0xB4 */ const char* unkB4;
    /* 0xB8 */ const char* unkB8;
    /* 0xBC */ const char* unkBC;
    /* 0xC0 */ const char* unkC0;
    /* 0xC4 */ float unkC4;
    // The names of the goal keepers, how long they wait, and the names of the goal areas
    /* 0xC8 */ const char* unkC8;
    /* 0xCC */ const char* unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ const char* unkD4;
    /* 0xD8 */ const char* unkD8;
};

// The players, the goals and the goal keepers
struct Struct_8029A7D0_Teams {
    Struct_8029A7D0_Teams() {
        unk0 = 0;
        unk166 = false;
        unk14C = 0.0f;
        unk150[0] = unk150[1] = unk150[2] = unk150[3] = -1.0f;
        unk164[0] = unk164[1] = true;
        unk167 = false;
        unk168 = 0;
    }

    // The players, their handles and teams
    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_80026CAC unk4[4];
    /* 0x14 */ int unk14[4];
    // The goals' transforms, and the goal areas'
    /* 0x30 */ Struct_802A07B4 unk30[2];
    /* 0xB0 */ Struct_802A07B4 unkB0[2];
    // Where the ball started
    /* 0x130 */ Struct_80007C74 unk130;
    // The goal keepers and their speeds
    /* 0x13C */ Struct_80026CAC unk13C[2];
    /* 0x144 */ float unk144[2];
    // How long the keepers have waited
    /* 0x14C */ float unk14C;
    // How long each player is knocked over for
    /* 0x150 */ float unk150[4];
    // Whether each player has the ball
    /* 0x160 */ bool unk160[4];
    /* 0x164 */ bool unk164[2];
    // Whether a goal was scored
    /* 0x166 */ bool unk166;
    /* 0x167 */ bool unk167;
    // The last player with the ball
    /* 0x168 */ Struct_80026CAC unk168;
    // How hard the ball is kicked away
    /* 0x16C */ float unk16C;
};

// How the ball moves and who has it
struct Struct_8029A7D0_Ball {
    Struct_8029A7D0_Ball() {
        unk0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk18 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk24 = 0.0f;
        unk28 = 0;
        unk2C = 0;
        unk30 = false;
        unk31 = true;
        unk32 = false;
        unk33 = false;
    }

    // Its velocity, one it's to be given, and the sum (and count) of this frame's pushes
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_80007C74 unk18;
    /* 0x24 */ float unk24;
    // The player holding it (dribbling), and the team that last had it
    /* 0x28 */ Struct_80026CAC unk28;
    /* 0x2C */ int unk2C;
    // Whether it was just kicked, is simulated, is shot at a goal, and will be scored
    /* 0x30 */ bool unk30;
    /* 0x31 */ bool unk31;
    /* 0x32 */ bool unk32;
    /* 0x33 */ bool unk33;
};

// The mode part of the ball: the game itself
class Struct_8029A7D0 : public Struct_8002CE84 {
public:
    Struct_8029A7D0() : Struct_8002CE84(0, 4, 0) {}
    virtual ~Struct_8029A7D0();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // Adds a player to a team, and finds another player of the team
    void fn_8029B41C(Struct_80021F3C* o, int team);
    Struct_80021F3C* fn_8029B498(Struct_80021F3C* o, int team);
    // Moves the ball, watches the goals and runs the goal keepers
    void fn_8029B504(float dt);
    void fn_8029C910(float dt);
    void fn_8029CDC8(float dt);
    // Kicks the ball away from a point
    void fn_8029DF30(Struct_80007C74* pos, float);
    // Pushes the ball this frame
    void fn_8029E108(Struct_80007C74* v);
    // Whether the ball is within r of a point
    bool fn_8029E164(Struct_80007C74* pos, float r);
    // Passes it to a team mate, and shoots it at a goal
    void fn_8029E294(Struct_80021F3C* o, int team, float cosAngle, float x);
    void fn_8029EA0C(float aim, Struct_80021F3C* o, int team);
    // Gives it to a player or takes it away
    void fn_8029EC74(Struct_80021F3C* o, bool has);
    // Whether a player has it, can take it, how many have it, and whether anyone does
    bool fn_8029EE50(Struct_80021F3C* o);
    bool fn_8029EEC0(Struct_80021F3C* o);
    int fn_8029EF48();
    bool fn_8029EF84();
    // Sets and gets a player's team
    void fn_8029F000(Struct_80021F3C* o, int team);
    int fn_8029F064(Struct_80021F3C* o);
    // Whether a player is the one holding it
    bool fn_8029F0D8(Struct_80021F3C* o);
    // The position of a goal
    void fn_8029F11C(int goal, RwV3d* out);
    // Whether an opponent is in the way from a point to another, and by how much
    bool fn_8029F140(float width, int team, const Struct_80007C74* from, const Struct_80007C74* to, float* out);
    // Call its script's functions
    void fn_8029F3B8(const char* name, int v);
    void fn_8029F610(const char* name, float v);
    void fn_8029F888(const char* name, Struct_80021F3C* other);
    void fn_8029FB48(const char* name, Struct_80021F3C* other, int v);
    void fn_8029FE48(const char* name, Struct_80021F3C* a, Struct_80021F3C* b);

    // A team's goal keeper (0 if it's gone)
    Struct_80021F3C* fn_goal(int team) const {
        Struct_80026CAC h = unk30.unk13C[team];
        return fn_getObject(h);
    }

    // Stops the ball and takes it from whoever holds it
    void fn_stop() {
        unk204.unk0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk204.unk28 = 0;
        unk204.unk32 = false;
        unk204.unk33 = false;
        unk204.unk18 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk204.unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
    }

    /* 0x30 */ Struct_8029A7D0_Teams unk30;
    /* 0x1A0 */ float unk1A0;
    /* 0x1A4 */ float unk1A4;
    /* 0x1A8 */ float unk1A8;
    /* 0x1AC */ float unk1AC;
    /* 0x1B0 */ float unk1B0;
    /* 0x1B4 */ float unk1B4;
    /* 0x1B8 */ float unk1B8;
    /* 0x1BC */ float unk1BC;
    /* 0x1C0 */ float unk1C0;
    /* 0x1C4 */ const char* unk1C4;
    /* 0x1C8 */ const char* unk1C8;
    /* 0x1CC */ const char* unk1CC;
    /* 0x1D0 */ const char* unk1D0;
    /* 0x1D4 */ float unk1D4;
    /* 0x1D8 */ const char* unk1D8;
    /* 0x1DC */ const char* unk1DC;
    /* 0x1E0 */ float unk1E0;
    /* 0x1E4 */ const char* unk1E4;
    /* 0x1E8 */ const char* unk1E8;
    /* 0x1EC */ int unk1EC;
    // The ball's radius, gravity, bounce, bounce loss and friction
    /* 0x1F0 */ float unk1F0;
    /* 0x1F4 */ float unk1F4;
    /* 0x1F8 */ float unk1F8;
    /* 0x1FC */ float unk1FC;
    /* 0x200 */ float unk200;
    /* 0x204 */ Struct_8029A7D0_Ball unk204;
};

// Makes the game from the ball's data
Struct_8002CE84* fn_8029A838(Struct_80021F3C* o, Struct_8029A838_Data* data);
// The scripts' functions
int fn_802A01B0(gmThread* a_thread);
int fn_802A0350(gmThread* a_thread);
int fn_802A03E4(gmThread* a_thread);
int fn_802A0478(gmThread* a_thread);
int fn_802A0658(gmThread* a_thread);
// Registers them
void fn_802A0784(gmMachine* a_machine);

#endif
