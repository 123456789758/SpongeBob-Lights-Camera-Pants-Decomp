#ifndef GAME_UNK_800B962C_H
#define GAME_UNK_800B962C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/unk_types.h"

// RenderWare's particle emitters (only the parts used): where each part of an emitter is is found
// through its class's property table
struct RpAtomic;
class gmMachine;
struct RpClump;

struct RpPrtStdEmitterClass {
    /* 0x00 */ int unk0[4];
    /* 0x10 */ void* unk10;
};

struct RpPrtStdEmitter {
    /* 0x00 */ int unk0[3];
    /* 0x0C */ RpPrtStdEmitterClass* unkC;
    /* 0x10 */ int unk10;
    // How many particles it can have
    /* 0x14 */ int unk14;
};

// An emitter's standard settings
struct RpPrtStdEmitterStandard {
    /* 0x00 */ int unk0;
    // How many particles it can have
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8[2];
    // The force on the particles
    /* 0x10 */ RwV3d unk10;
    /* 0x1C */ int unk1C[3];
    /* 0x28 */ RwV3d unk28;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ int unk3C[2];
    /* 0x44 */ int unk44;
    /* 0x48 */ int unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50;
    /* 0x54 */ float unk54;
    /* 0x58 */ float unk58;
};

// The sizes of an emitter's particles: when they start and when they end, each with how much it
// varies
struct RpPrtStdEmitterPrtSize {
    /* 0x00 */ RwV2d unk0;
    /* 0x08 */ RwV2d unk8;
    /* 0x10 */ RwV2d unk10;
    /* 0x18 */ RwV2d unk18;
};

// An emitter's particle tank
struct RpPrtStdEmitterPTank {
    /* 0x00 */ int unk0[3];
    // How many particles it can have
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10[2];
    /* 0x18 */ RpAtomic* unk18;
};

// What a particle tank's atomic keeps: which of its parts have changed, how it's blended, and the
// size of its particles when they're all the same
struct RpPTankData {
    /* 0x00 */ int unk0[16];
    /* 0x40 */ int unk40;
    /* 0x44 */ int unk44[24];
    /* 0xA4 */ int unkA4;
    /* 0xA8 */ int unkA8;
    /* 0xAC */ int unkAC;
    /* 0xB0 */ int unkB0[2];
    /* 0xB8 */ RwV2d unkB8;
};

extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
// The atomic's emitter (0 if it has none), and where a property is in an emitter (-1 if it isn't)
RpPrtStdEmitter* fn_80342E30(RpAtomic* atomic);
int fn_8033E8E8(void* props, int id);
extern int _rpPTankAtomicDataOffset;
}

// An emitter's standard settings, its particle tank, and what the tank's atomic keeps
inline RpPrtStdEmitterStandard* fn_emitterStandard(RpPrtStdEmitter* e) {
    // NON-MATCHING: first draft
    return (RpPrtStdEmitterStandard*)((char*)e + fn_8033E8E8(e->unkC->unk10, 1));
}
inline RpPrtStdEmitterPTank* fn_emitterPTank(RpPrtStdEmitter* e) {
    // NON-MATCHING: first draft
    return (RpPrtStdEmitterPTank*)((char*)e + fn_8033E8E8(e->unkC->unk10, 6));
}
inline RpPTankData* fn_ptankData(RpAtomic* ptank) {
    // NON-MATCHING: first draft
    return *(RpPTankData**)((char*)ptank + _rpPTankAtomicDataOffset);
}

// The part the scrolling text object has: it moves the text on each step and tells the script
// when it's done (its step is in unk_800B852C.cpp). The names are made up.
class Struct_800B9494 : public Struct_8002CE84 {
public:
    Struct_800B9494(Struct_80021F3C* o) : Struct_8002CE84(o, 4, 0) {}
    virtual ~Struct_800B9494();
    // Scrolls the text on by dt
    virtual void fn_vt2C(float dt);
    // Releases it
    virtual void fn_vt0C();
};

class Struct_800B962C;
struct Struct_80024768;
// What an object of type 0x27 is made from: a flag for whether it has a particle effect, and the
// settings that are copied to the object
struct Struct_800B962C_Data : public Struct_80022270 {
    // Whether it has a particle effect (the effect's own data is the object's part's)
    /* 0x60 */ Struct_80024768* unk60;
    /* 0x64 */ char unk64[0x44];
};

// An object that lets a particle effect (RenderWare particle emitters in a model) follow another
// object (found by name), with the emitters' settings made from its own: it drifts the effect with
// that object's wind
class Struct_800B962C : public Struct_80021F3C {
public:
    Struct_800B962C(const Struct_80026CAC& h, int type);
    virtual ~Struct_800B962C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Finds the object it follows, and sets the emitters up
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();

    // The emitters' settings (copied from the data)
    /* 0x70 */ float unk70;
    // How many particles come in a second, and how far above the camera's player it is
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    // How many particles it can have
    /* 0x7C */ int unk7C;
    // The particles' width and height, each with how much it varies
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ int unk98;
    /* 0x9C */ int unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    // The name of the object it follows, and that object
    /* 0xB0 */ const char* unkB0;
    /* 0xB4 */ Struct_80021F3C* unkB4;
};

// The particle effect part of the object (made by fn_800B9AE0): it keeps the clump's emitters and the
// object it belongs to
class Struct_800B9AE0 : public Struct_80044C10 {
public:
    Struct_800B9AE0() : Struct_80044C10(0) {}
    virtual ~Struct_800B9AE0();
    // Sets it up for o from data, and keeps o
    virtual bool fn_vt78(Struct_80021F3C* o, Struct_80024768* data);
    // Gets it ready (puts the emitters where the object is, and warms them up)
    virtual bool fn_vt44();

    /* 0x68 */ Struct_80009A94<RpPrtStdEmitter*> unk68;
    /* 0x78 */ Struct_800B962C* unk78;
};

// Makes the particle effect part for o
Struct_800B9AE0* fn_800B9AE0(Struct_800B962C* o, Struct_80024768* data);
// Moves the effect's emitters to where they should be (the camera's player, plus the wind)
void fn_800B9BF4(Struct_800B9AE0* part);

// The callbacks that go through the particle effect's atomics: collect the emitters' particle tanks
// (into a Struct_80009A94<RpAtomic*>), make the frames' matrices orthonormal again, and collect the
// emitters (into a Struct_80009A94<RpPrtStdEmitter*>)
RpAtomic* fn_800BA010(RpAtomic* atomic, void* data);
RpAtomic* fn_800BA0AC(RpAtomic* atomic, void* data);
RpAtomic* fn_800BA104(RpAtomic* atomic, void* data);

// Registers the functions for objects (SetWind and GetWind of the particle follower and of the wind)
void fn_800BA2F0(gmMachine* a_machine);

#endif
