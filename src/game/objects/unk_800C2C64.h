#ifndef GAME_UNK_800C2C64_H
#define GAME_UNK_800C2C64_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/util/unk_8001FEB4.h"
#include "engine/physics/unk_80011A9C.h"
#include "game/objects/unk_800C4A4C.h"

// The rope part (unk_800C2C64.cpp, with its helper in unk_800C4A4C.cpp): a rope hanging from an
// object that something climbs up and down and swings on. Placeholder names throughout.

class gmThread;
class gmMachine;
class Struct_800A76D8;

// Sets up the six animations
void fn_800C3674(void* part);

// An object with a rope part: the parts of the object's own type that the part and its scripts use
struct Struct_800C2C64_Object : public Struct_80021F3C {
    /* 0x70 */ int unk70;
    // The rope's mesh, and the object it hangs from (by name)
    /* 0x74 */ const char* unk74;
    /* 0x78 */ const char* unk78;
    /* 0x7C */ int unk7C;
    // Which pad moves the climber, whether no pad does, and the stick it's given in its place
    /* 0x80 */ int unk80;
    /* 0x84 */ bool unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
};

// An object the rope's tracking: the name of the script function to call when it touches the
// climber, its handle, and how far from the climber it has to be
struct Struct_800C3E30 {
    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ Struct_80026CAC unk4;
    /* 0x08 */ Struct_80007C74 unk8;
};

// The part: a rope (Verlet integration) with a mesh drawn through it, a climber moving along it, six
// animations to play on the object, and a list of objects whose touching the climber the script is
// told about
class Struct_800C2C64 : public Struct_8002CE84 {
public:
    Struct_800C2C64()
        : Struct_8002CE84(0, 4, 0) {
        unk28 = false;
        unk2C = 0;
        unk30 = 0;
        unk34 = 0;
        unk38 = 0.0f;
        unk3C = 0.0f;
        unk40.fn_8001CC78(0.25f, 0.25f);
        unk40.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
        unk40.unk1C = fn_800C3674;
        for (int i = 0; i < 6; i++) {
            unk40.fn_8001CCD4(&unk118[i]);
        }
        unk40.fn_8001CC84();
    }
    virtual ~Struct_800C2C64();
    // Steps the rope and the climber on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // Lets go of the mesh
    virtual void fn_vt18();

    // The object it's a part of
    Struct_80021F3C* fn_object() const { return Struct_80023F8C::unk4; }

    // Finds the object the rope hangs from, and lays the rope out down from it
    bool fn_800C3744();
    // Tells the script of the tracked objects touching the climber, and stops tracking them
    void fn_800C38F4();
    // Takes out the i'th tracked object
    void fn_removeTrack(int i) {
        if (i < unk238.unk4) {
            if (--unk238.unk4 != i) {
                unk238.unk0[i] = unk238.unk0[unk238.unk4];
            }
            unk238.unk0[unk238.unk4].~Struct_800C3E30();
        }
    }

    /* 0x28 */ bool unk28;
    /* 0x2C */ Struct_800C4A4C* unk2C;
    /* 0x30 */ Struct_80011A9C* unk30;
    /* 0x34 */ Struct_800A76D8* unk34;
    // How long a link of the rope is, and how long the rope is
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    // The animations the climber's object plays
    /* 0x40 */ Struct_8001CAB8 unk40;
    /* 0x118 */ Struct_8001C9D4 unk118[6];
    /* 0x238 */ Struct_8001FEB4<Struct_800C3E30> unk238;
};

// What the part's made from (the object type's data)
struct Struct_800C2D28_Data {
    /* 0x00 */ char unk0[0x8C];
    /* 0x8C */ Struct_80007C74 unk8C;
    /* 0x98 */ int unk98;
    /* 0x9C */ int unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
};

// Makes the part for o from its data
Struct_8002CE84* fn_800C2D28(Struct_80021F3C* o, Struct_800C2D28_Data* data);
// Copies the rope's points into its mesh
void fn_800C3D80(Struct_8002CE84* part);

// The scripts' functions
int fn_800C3E30(gmThread* a_thread);
int fn_800C40DC(gmThread* a_thread);
int fn_800C4250(gmThread* a_thread);
int fn_800C42C8(gmThread* a_thread);
int fn_800C43CC(gmThread* a_thread);
int fn_800C4438(gmThread* a_thread);
int fn_800C4560(gmThread* a_thread);
int fn_800C4608(gmThread* a_thread);
int fn_800C46AC(gmThread* a_thread);
int fn_800C4758(gmThread* a_thread);

struct gmFunctionEntry;
extern gmFunctionEntry lbl_803973A0[];

// Registers the scripts' functions for objects with a rope part
void fn_800C4834(gmMachine* a_machine);

#endif
