#ifndef GAME_UNK_8024A39C_H
#define GAME_UNK_8024A39C_H

#include <new>
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "game/players/unk_800BE874.h"
#include "game/minigames/bonus/motherofpearl/unk_80244088.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/animation/unk_8001BE4C.h"

// Jellyfish Swish: The player (unk_8024A39C.cpp): the mode part of the object of type 0x7C, which
// runs around catching jellyfish in its net and jumps to sling them into the bins. The names are
// made up.

class gmMachine;
class gmThread;
class Struct_800A76D8;

// What the player's part is made from: only what's read is named
struct Struct_8024A420_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ const char* unkC8;
    /* 0xCC */ const char* unkCC;
    /* 0xD0 */ const char* unkD0;
    /* 0xD4 */ const char* unkD4;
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
    /* 0x10C */ const char* unk10C;
    /* 0x110 */ const char* unk110;
    /* 0x114 */ const char* unk114;
    /* 0x118 */ const char* unk118;
    /* 0x11C */ float unk11C;
    /* 0x120 */ float unk120;
    /* 0x124 */ float unk124;
    /* 0x128 */ float unk128;
    /* 0x12C */ float unk12C;
};

inline void fn_zero(Struct_80007C74& v) {
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
}

// Where the player is in its jump and sling
struct Struct_8024E0BC_Jump {
    Struct_8024E0BC_Jump() {
        unk0 = 0;
        fn_zero(unk4);
        fn_zero(unk10);
        fn_zero(unk1C);
        unk28 = 0.0f;
        unk30 = 0.0f;
        unk38 = 0.0f;
        unk40 = -1;
        unk44 = static_cast<Struct_80021F3C*>(0);
        unk48 = false;
        unk49 = false;
        unk4A = false;
        unk4B = false;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_80007C74 unk4;
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ Struct_80007C74 unk1C;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ int unk40;
    /* 0x44 */ Struct_80026CAC unk44;
    /* 0x48 */ bool unk48;
    /* 0x49 */ bool unk49;
    /* 0x4A */ bool unk4A;
    /* 0x4B */ bool unk4B;
};

// The places it walks and jumps between, how it moves, and what it holds
struct Struct_8024E0BC_Course {
    Struct_8024E0BC_Course() {
        fn_zero(unk10);
        fn_zero(unk34);
        unk84 = static_cast<Struct_80021F3C*>(0);
        unk98 = -1.0f;
        unkD4 = -1;
        unkD0 = 0;
    }

    /* 0x00 */ const char* unk0;
    /* 0x04 */ const char* unk4;
    /* 0x08 */ const char* unk8;
    /* 0x0C */ const char* unkC;
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ Struct_80007C74 unk1C;
    /* 0x28 */ Struct_80007C74 unk28;
    /* 0x34 */ Struct_80007C74 unk34;
    // Where it starts
    /* 0x40 */ Struct_80104D88_Matrix unk40;
    /* 0x80 */ const char* unk80;
    /* 0x84 */ Struct_80026CAC unk84;
    /* 0x88 */ const char* unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ const char* unkC0;
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ const char* unkC8;
    /* 0xCC */ const char* unkCC;
    // The net's beam, and the hand's bone
    /* 0xD0 */ Struct_800A76D8* unkD0;
    /* 0xD4 */ int unkD4;
    /* 0xD8 */ Struct_80007C74 unkD8;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ int unkF8[2];
};

// The jellyfish the AI is after
struct Struct_8024E0BC_Target {
    Struct_8024E0BC_Target() {
        unk0 = static_cast<Struct_80021F3C*>(0);
        fn_zero(unk4);
    }

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_80007C74 unk4;
};

// The player's part
class Struct_8024E0BC : public Struct_800BE874 {
public:
    Struct_8024E0BC() {
        // NON-MATCHING: first draft
    }
    virtual ~Struct_8024E0BC();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();
    virtual Struct_8001C9D4* fn_vt54(int* count);
    virtual void fn_vt58();

    // Switches between playing (0) and being moved by the scripts (1)
    void fn_setScripted(int state) {
        // NON-MATCHING: first draft
        if (state != unk39C) {
            switch (unk39C) {
                case 0:
                    break;
                case 1: {
                    Struct_800331EC* mover =
                        static_cast<Struct_800331EC*>(fn_object()->unk28);
                    mover->fn_vt64(0x409);
                    mover->fn_vt98(0.0f);
                    mover->fn_vt54(0);
                    break;
                }
            }
            switch (state) {
                case 0:
                    break;
                case 1: {
                    Struct_800331EC* mover =
                        static_cast<Struct_800331EC*>(fn_object()->unk28);
                    mover->fn_vt64(0x400);
                    mover->fn_vt98(unk3EC[2].unk0 != 0 ? unk3EC[2].unk0->unk14 : 0.0f);
                    mover->fn_vt54(0);
                    break;
                }
            }
            unk39C = state;
        }
    }
    // Plays one animation, fading to it as usual (fn_start: almost at once)
    void fn_play(Struct_8001C9D4& s, Struct_8001DA18* e) {
        // NON-MATCHING: first draft
        unk68.fn_8001CE00(e);
        s.unkC = 1.0f;
        unk68.fn_8001CE54();
    }
    void fn_start(Struct_8001C9D4& s, Struct_8001DA18* e) {
        // NON-MATCHING: first draft
        unk68.fn_8001CE00(e);
        unk68.fn_8001D09C(0.01f);
        s.unkC = 1.0f;
        unk68.fn_8001CE54();
    }
    // Walks the player: from its pad, or by itself
    void fn_8024AE30(float dt);
    // Plays the walking animations only (scripted)
    void fn_8024B7B0(float dt);
    // The jump and sling
    void fn_8024B818(float dt);
    // Starts the jump if the player is near the edge
    void fn_8024D1C8();
    // Blends the walking animations for the mover's speed
    void fn_8024D3B4(Struct_800331EC* mover, Struct_8001DA18* e);
    // Whether the player is near the edge it can jump from
    void fn_8024D5D4(float dt);
    // The AI's walking
    void fn_8024D614(float dt);
    // Calls the object's script function
    void fn_8024DC2C(const char* name);
    // Turns a matrix about its x axis
    // 0x8024E204
    static void fn_8024E204(RwMatrix* m, float angle) {
        // NON-MATCHING: first draft
        float s = sinf(angle);
        float c = cosf(angle);
        float x = m->unk10.x;
        m->unk10.x = x * c + m->unk20.x * s;
        m->unk20.x = x * -s + m->unk20.x * c;
        float y = m->unk10.y;
        m->unk10.y = y * c + m->unk20.y * s;
        m->unk20.y = y * -s + m->unk20.y * c;
        float z = m->unk10.z;
        m->unk10.z = z * c + m->unk20.z * s;
        m->unk20.z = z * -s + m->unk20.z * c;
    }

    /* 0x39C */ int unk39C;
    // Which part of the jump it's in
    /* 0x3A0 */ Struct_8024E0BC_Jump unk3A0;
    /* 0x3EC */ Struct_8001C9D4 unk3EC[13];
    /* 0x65C */ int unk65C;
    // The names of the objects marking where it walks and jumps, and where they are
    /* 0x660 */ Struct_8024E0BC_Course unk660;
    // The AI's jellyfish
    /* 0x760 */ Struct_8024E0BC_Target unk760;
};

// Makes the player's part from its data
Struct_8024E0BC* fn_8024A420(Struct_80021F3C* o, Struct_8024A420_Data* data);
// Constructs a part in the given memory
Struct_8024E0BC* fn_8024E0BC(void* p);
// Draws the net's beam
void fn_8024A828(Struct_80042090* model);
// The script function, and its registration
int fn_8024DE5C(gmThread* a_thread);
void fn_8024E070(gmMachine* a_machine);

#endif
