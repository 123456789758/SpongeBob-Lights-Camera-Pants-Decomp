#ifndef GAME_UNK_8024E434_H
#define GAME_UNK_8024E434_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/objects/unk_80126BF0.h"
#include "game/ui/widgets/unk_801EB138.h"

// Mother of Pearl: The Clamu's mode part (unk_8024E434.cpp), which runs the pearls in the arena,
// with a pearl and the scripts' functions. The names are made up.

class Struct_8024E2E4;
class gmMachine;
class gmThread;

// What the Clamu part is made from: only what's read is named
struct Struct_8024E77C_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x7C - 0x60];
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ int unk98;
    /* 0x9C */ int unk9C;
    /* 0xA0 */ int unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8_pad;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ int unkE4;
    /* 0xE8 */ const char* unkE8;
    /* 0xEC */ const char* unkEC;
};

// A pearl: where it's going, where it is, its object, and what has happened to it
struct Struct_8024F2A8_Pearl {
    Struct_8024F2A8_Pearl() {
        unk0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk18 = 0;
        unk1C = 1.0f;
        unk20 = false;
        unk21 = false;
        unk24 = 0.0f;
        unk28 = 0;
        unk2C = false;
        unk30 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk3C = false;
        unk3D = false;
        unk3E = false;
        unk3F = false;
        unk40 = 0.0f;
        unk44 = false;
        unk48 = 0.0f;
        unk4C = 0.0f;
        unk50 = 0.0f;
    }

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_80026CAC unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ bool unk20;
    /* 0x21 */ bool unk21;
    /* 0x24 */ float unk24;
    /* 0x28 */ Struct_80026CAC unk28;
    /* 0x2C */ bool unk2C;
    /* 0x30 */ Struct_80007C74 unk30;
    /* 0x3C */ bool unk3C;
    /* 0x3D */ bool unk3D;
    /* 0x3E */ bool unk3E;
    /* 0x3F */ bool unk3F;
    /* 0x40 */ float unk40;
    /* 0x44 */ bool unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50;
};

// Which player a point is at: the player's handle, and whether one is there
struct Struct_80245A44_Result;

// Whether a point is in a player's trench, and the player nearest it
struct Struct_80252098_Result {
    /* 0x00 */ bool unk0;
    /* 0x04 */ Struct_80026CAC unk4;
};

// The Clamu part: the arena, the pearls and the Clamu's jumps
class Struct_8024E434 : public Struct_80126BF0 {
public:
    Struct_8024E434();
    virtual ~Struct_8024E434();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // Switches between waiting (0) and playing (1)
    void fn_8024EA74(int state);
    // Sets up the animations' names and flags
    static void fn_8024EBBC(void* data);
    // The animation events' callback: does nothing
    static void fn_8024EC48(void* data, Struct_8001C9D4* s, const char* event);
    // Waiting for the next shot or jump
    void fn_8024EC4C(float dt);
    // Fires a pearl (a multi-shot's if multi)
    void fn_8024F2A8(bool multi);
    // Steps the pearls on, and takes out the finished ones
    void fn_8024F6E8(float dt);
    // Takes out every pearl
    void fn_8024F810();
    // Moves a pearl on by dt
    void fn_8024F8E0(float dt, Struct_8024F2A8_Pearl* pearl, Struct_80021F3C* o);
    // Bounces pearls off each other
    void fn_80250F90(Struct_8024F2A8_Pearl* pearl);
    // Reflects a pearl off the barrier
    void fn_80251160(Struct_8024F2A8_Pearl* pearl, Struct_80021F3C* o);
    // Reflects a pearl off a player
    void fn_80251478(Struct_8024F2A8_Pearl* pearl, Struct_80021F3C* o,
                     Struct_80245A44_Result owner);
    // Reflects a pearl off a wall
    void fn_80251C70(Struct_8024F2A8_Pearl* pearl, Struct_80021F3C* o);
    // The player at p
    Struct_80245A44_Result fn_80251FBC(const Struct_80007C74* p);
    // Whether p is in a player's trench, and the nearest player
    Struct_80252098_Result fn_80252098(const Struct_80007C74* p);
    // Puts the Clamu back at the arena's middle
    void fn_802523C8();
    // Call the object's script functions
    void fn_802524AC(const Struct_8009A2A8& name);
    void fn_802526DC(const Struct_8009A2A8& name, Struct_80021F3C* other);
    void fn_8025295C(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b);
    // 0x80248734
    // A copy of the pearls (for the players' AI)
    Struct_80009A94<Struct_8024F2A8_Pearl*> fn_80248734() {
        return unk218;
    }

    /* 0x1A0 */ float unk1A0;
    /* 0x1A4 */ float unk1A4;
    /* 0x1A8 */ float unk1A8;
    /* 0x1AC */ float unk1AC;
    /* 0x1B0 */ float unk1B0;
    /* 0x1B4 */ int unk1B4;
    /* 0x1B8 */ int unk1B8;
    /* 0x1BC */ float unk1BC;
    /* 0x1C0 */ float unk1C0;
    /* 0x1C4 */ float unk1C4;
    /* 0x1C8 */ float unk1C8;
    /* 0x1CC */ float unk1CC;
    /* 0x1D0 */ float unk1D0;
    /* 0x1D4 */ float unk1D4;
    /* 0x1D8 */ float unk1D8;
    /* 0x1DC */ float unk1DC;
    /* 0x1E0 */ float unk1E0;
    /* 0x1E4 */ float unk1E4;
    /* 0x1E8 */ float unk1E8;
    /* 0x1EC */ float unk1EC;
    /* 0x1F0 */ float unk1F0;
    /* 0x1F4 */ float unk1F4;
    /* 0x1F8 */ float unk1F8;
    /* 0x1FC */ float unk1FC;
    /* 0x200 */ float unk200;
    /* 0x204 */ float unk204;
    /* 0x208 */ const char* unk208;
    /* 0x20C */ const char* unk20C;
    /* 0x210 */ float unk210;
    /* 0x214 */ float unk214;
    /* 0x218 */ Struct_80009A94<Struct_8024F2A8_Pearl*> unk218;
    /* 0x228 */ Struct_801F_Size unk228[4];
    /* 0x248 */ Struct_80007C74 unk248;
    /* 0x254 */ float unk254;
    /* 0x258 */ bool unk258;
    /* 0x25C */ float unk25C;
    /* 0x260 */ float unk260;
    /* 0x264 */ float unk264;
    /* 0x268 */ float unk268;
    /* 0x26C */ float unk26C;
    /* 0x270 */ bool unk270;
    /* 0x271 */ bool unk271;
    /* 0x274 */ int unk274;
    /* 0x278 */ int unk278;
    /* 0x27C */ bool unk27C;
    /* 0x280 */ float unk280;
    /* 0x284 */ bool unk284;
    /* 0x288 */ float unk288;
    /* 0x28C */ float unk28C;
    /* 0x290 */ bool unk290;
    /* 0x291 */ bool unk291;
    /* 0x294 */ float unk294;
    /* 0x298 */ int unk298;
    /* 0x29C */ Struct_80007C74 unk29C;
    // The angles the Clamu jumps to, in a shuffled order
    /* 0x2A8 */ Struct_80009A94<float> unk2A8;
    /* 0x2B8 */ float unk2B8;
    /* 0x2BC */ float unk2BC;
    /* 0x2C0 */ int unk2C0;
    /* 0x2C4 */ int unk2C4;
};

// Makes the Clamu part from its data
Struct_8024E434* fn_8024E77C(Struct_8024E2E4* o, Struct_8024E77C_Data* data);

// The scripts' functions
int fn_80252C44(gmThread* a_thread);
int fn_80252DB4(gmThread* a_thread);
int fn_80252EA4(gmThread* a_thread);
int fn_80252FB4(gmThread* a_thread);
int fn_802530C4(gmThread* a_thread);
int fn_802531D4(gmThread* a_thread);
int fn_802533C0(gmThread* a_thread);
int fn_80253468(gmThread* a_thread);
int fn_80253510(gmThread* a_thread);
int fn_802535F0(gmThread* a_thread);
int fn_802536C8(gmThread* a_thread);
// Registers them
void fn_80253810(gmMachine* a_machine);

#endif
