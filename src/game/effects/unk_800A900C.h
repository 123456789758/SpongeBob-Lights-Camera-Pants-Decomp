#ifndef GAME_UNK_800A900C_H
#define GAME_UNK_800A900C_H

#include "engine/unk_types.h"
#include "game/rendering/unk_801771DC.h"  // RwEngineInstance

// The trail particles (unk_800A900C.cpp and unk_800A9E04.cpp): RenderWare
// particle emitters whose particles each keep a trail of their last positions, drawn as a ribbon
// facing the camera. Placeholder names throughout.

// RenderWare's particle emitters (only the parts used): where each part of an emitter or of a
// particle is is found through its class's property table
struct RpAtomic;

struct RpPrtStdEmitterClass {
    /* 0x00 */ int unk0[2];
    // How many hold it
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ void* unk10;
};

struct RpPrtStdParticleClass {
    /* 0x00 */ int unk0[2];
    // How many hold it
    /* 0x08 */ int unk8;
    // How many bytes a particle takes
    /* 0x0C */ int unkC;
    /* 0x10 */ void* unk10;
};

// The particles an emitter has made in one go: they follow it, starting at unk14
struct RpPrtStdParticleBatch {
    /* 0x00 */ RpPrtStdParticleBatch* unk0;
    /* 0x04 */ RpPrtStdParticleClass* unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
};

struct RpPrtStdEmitter {
    /* 0x00 */ int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ RpPrtStdEmitterClass* unkC;
    // How many batches it has
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
    /* 0x18 */ RpPrtStdParticleClass* unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ RpPrtStdParticleBatch* unk20;
};

// An emitter's particle tank
struct RpPrtStdEmitterPTank {
    /* 0x00 */ int unk0[2];
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ int unkC[3];
    /* 0x18 */ RpAtomic* unk18;
};

struct RpPTankLockStruct {
    /* 0x00 */ unsigned char* data;
    /* 0x04 */ int stride;
};

// A particle's colour (the same as RenderWare's RwRGBA, which not every file that uses this has)
struct Struct_800A8608_Colour {
    /* 0x00 */ unsigned char red;
    /* 0x01 */ unsigned char green;
    /* 0x02 */ unsigned char blue;
    /* 0x03 */ unsigned char alpha;
};

// One position a particle was at: where, its colour and how far it fades
struct Struct_800A8608_Trail {
    /* 0x00 */ RwV3d unk0;
    /* 0x0C */ Struct_800A8608_Colour unkC;
    /* 0x10 */ float unk10;
};

// The ids of the properties the trails add to an emitter: how many positions a trail keeps, a
// particle's trail, and where in it the newest is
enum {
    lbl_prop_trailLength = 0x3330,
    lbl_prop_trail = 0x3331,
    lbl_prop_trailHead = 0x3332
};

// What an emitter class calls back, one entry for each stage of an emitter and for each of its
// particles
struct RpPrtStdEmitterCallBacks {
    /* 0x00 */ void* unk0[11];
};
struct RpPrtStdParticleCallBacks {
    /* 0x00 */ void* unk0[7];
};

// RenderWare's particle classes and their property tables: only the calls the trails make
extern "C" {
RpPrtStdEmitterClass* fn_8033B89C();
RpPrtStdParticleClass* fn_8033D994();
void fn_8033B940(RpPrtStdEmitterClass* c);
void fn_8033DA28(RpPrtStdParticleClass* c);
// An emitter class's callbacks and property table: where they are, and setting them
void fn_8033BB8C(RpPrtStdEmitterClass* c, int* count, RpPrtStdEmitterCallBacks** callbacks);
void fn_8033BA54(RpPrtStdEmitterClass* c, int count, RpPrtStdEmitterCallBacks* callbacks);
void fn_8033BCB8(RpPrtStdEmitterClass* c, void** props);
void fn_8033BBA0(RpPrtStdEmitterClass* c, void* props);
// The same for a particle class
void fn_8033DC20(RpPrtStdParticleClass* c, int* count, RpPrtStdParticleCallBacks** callbacks);
void fn_8033DB3C(RpPrtStdParticleClass* c, int count, RpPrtStdParticleCallBacks* callbacks);
void fn_8033DD4C(RpPrtStdParticleClass* c, void** props);
void fn_8033DC34(RpPrtStdParticleClass* c, void* props);
// A property table's number of properties, ids, offsets and sizes; one made from ids and sizes;
// one with more properties added
void fn_8033E854(void* props, int* count, int** ids, int** offsets, int** sizes);
void* fn_8033E0AC(int count, int* ids, int* sizes);
void* fn_8033E65C(void* props, int count, int* ids, int* sizes);
// Where a property is in an emitter or a particle
int fn_8033E8E8(void* props, int id);
// Clears an emitter's particles
void fn_800AF070(RpPrtStdEmitter* emitter);
// Takes the trail off an emitter, and puts it on (keeping length positions)
RpPrtStdEmitter* fn_800A9960(RpPrtStdEmitter* emitter);
}

// The emitter's callbacks: they start a particle's trail, add to it, and draw the trails
extern "C" {
RpPrtStdEmitter* fn_800A900C(RpAtomic* atomic, RpPrtStdEmitter* emitter);
RpPrtStdParticleBatch* fn_800A91FC(RpPrtStdEmitter* emitter, RpPrtStdParticleBatch* batch);
RpPrtStdEmitter* fn_800A93F4(RpAtomic* atomic, RpPrtStdEmitter* emitter);
}

#endif
