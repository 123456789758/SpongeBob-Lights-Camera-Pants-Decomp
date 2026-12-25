#ifndef GAME_UNK_801DC55C_H
#define GAME_UNK_801DC55C_H

// The Bouncers: The object spawner (unk_801DC55C.cpp): the part that spawns the objects of a
// spawner object, and its script functions. Placeholder names throughout.

#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D8428.h"

class gmThread;
class Struct_801E00A8;
class gmMachine;

// A spawn time on a path: which path it's on, when, and which slot of the path
struct Struct_801DC55C {
    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ int unk8;
};

// The part that spawns a spawner object's objects
class Struct_801DC5E8 : public Struct_8002CE84 {
public:
    // Makes a new one for o
    static Struct_801DC5E8* fn_801DC5E8(Struct_80021F3C* o, Struct_80022270* data);
    Struct_801DC5E8() : Struct_8002CE84(0, 0x10, 0) {
        // NON-MATCHING: first draft
        unk38 = 0.0f;
        unk3C = 100.0f;
        unk40 = false;
        unk54 = 0.0f;
        unk58 = 0.0f;
        unk5C = false;
        memset(unk44, 0, sizeof(unk44));
        memset(unk4C, 0, sizeof(unk4C));
        unk28.unk0 = 0;
        unk2C.unk0 = 0;
        unk30.unk0 = 0;
    }
    virtual ~Struct_801DC5E8();
    virtual void fn_vt0C();
    virtual bool fn_vt14();
    virtual void fn_vt18();
    virtual void fn_vt2C(float dt);

    // Runs the object's script function with the given name, with up to two objects
    void fn_801DC97C(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b);
    // The same, with three flags
    void fn_801DCC60(const Struct_8009A2A8& name, bool a, bool b, bool c);
    // The path's part (0 if it's gone)
    Struct_801E00A8* fn_801DCF44();
    void fn_801DCF90(const Struct_80026CAC& h);
    // Where the object at one end of the path is
    Struct_80007C74 fn_801DCF9C(bool front);
    Struct_80007C74 fn_801DD02C(int i);
    int fn_801DD134(int i);
    Struct_801DC55C* fn_801DD144(int i);
    // Makes it ready to spawn
    void fn_801DD154();
    // Lists the spawn times on the other paths
    void fn_801DD160();
    void fn_801DD308(int list, Struct_801DC55C& s);
    void fn_801DD344(int list);
    void fn_801DD380(int list);
    // Spawns on the paths that are far enough from the others
    void fn_801DD394(float dt, float gap);

    /* 0x28 */ Struct_80026CAC unk28;  // the first path's camera
    /* 0x2C */ Struct_80026CAC unk2C;
    /* 0x30 */ Struct_80026CAC unk30;
    /* 0x34 */ Struct_80026CAC unk34;
    /* 0x38 */ float unk38;  // how long it has run
    /* 0x3C */ float unk3C;  // how long since it last spawned
    /* 0x40 */ bool unk40;   // whether the script has set it up
    /* 0x44 */ Struct_801DC55C* unk44[2];
    /* 0x4C */ int unk4C[2];
    /* 0x54 */ float unk54;  // the wait between spawns
    /* 0x58 */ float unk58;  // the gap kept between objects
    /* 0x5C */ bool unk5C;
};

// The script functions
int fn_801DD77C(gmThread* a_thread);
int fn_801DD880(gmThread* a_thread);
int fn_801DD940(gmThread* a_thread);
int fn_801DDA00(gmThread* a_thread);
int fn_801DDAF8(gmThread* a_thread);
int fn_801DDC08(gmThread* a_thread);
void fn_801DDC80(gmMachine* a_machine);

#endif
