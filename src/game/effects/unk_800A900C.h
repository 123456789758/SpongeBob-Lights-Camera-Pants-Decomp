#ifndef GAME_UNK_800A900C_H
#define GAME_UNK_800A900C_H

#include "engine/unk_types.h"
#include "game/rendering/unk_801771DC.h"  // RwEngineInstance
#include "engine/rendering/unk_80304924.h"
#include "engine/rendering/unk_80342E30.h"
#include "engine/rendering/unk_80342FBC.h"

// The trail particles (unk_800A900C.cpp and unk_800A9E04.cpp): RenderWare
// particle emitters whose particles each keep a trail of their last positions, drawn as a ribbon
// facing the camera. Placeholder names throughout.

// RenderWare's particle emitters (only the parts used): where each part of an emitter or of a
// particle is is found through its class's property table
struct RpAtomic;

struct Struct_8033D994 {
    /* 0x00 */ int unk0[2];
    // How many hold it
    /* 0x08 */ int unk8;
    // How many bytes a particle takes
    /* 0x0C */ int unkC;
    /* 0x10 */ void* unk10;
};

// The particles an emitter has made in one go: they follow it, starting at unk14
struct Struct_800A91FC {
    /* 0x00 */ Struct_800A91FC* unk0;
    /* 0x04 */ Struct_8033D994* unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
};

// One position a particle was at: where, its colour and how far it fades
struct Struct_800A8608_Trail {
    /* 0x00 */ RwV3d unk0;
    /* 0x0C */ RwRGBA unkC;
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
struct Struct_8033BB8C {
    /* 0x00 */ void* unk0[11];
};
struct Struct_8033DC20 {
    /* 0x00 */ void* unk0[7];
};

// RenderWare's particle classes and their property tables: only the calls the trails make
extern "C" {
Struct_8033B89C* RpPrtStdEClassCreate();
Struct_8033D994* RpPrtStdPClassCreate();
void RpPrtStdEClassDestroy(Struct_8033B89C* c);
void RpPrtStdPClassDestroy(Struct_8033D994* c);
// An emitter class's callbacks and property table: where they are, and setting them
void RpPrtStdEClassGetCallBack(Struct_8033B89C* c, int* count, Struct_8033BB8C** callbacks);
void RpPrtStdEClassSetCallBack(Struct_8033B89C* c, int count, Struct_8033BB8C* callbacks);
void RpPrtStdEClassGetPropTab(Struct_8033B89C* c, void** props);
void RpPrtStdEClassSetPropTab(Struct_8033B89C* c, void* props);
// The same for a particle class
void RpPrtStdPClassGetCallBack(Struct_8033D994* c, int* count, Struct_8033DC20** callbacks);
void RpPrtStdPClassSetCallBack(Struct_8033D994* c, int count, Struct_8033DC20* callbacks);
void RpPrtStdPClassGetPropTab(Struct_8033D994* c, void** props);
void RpPrtStdPClassSetPropTab(Struct_8033D994* c, void* props);
// A property table's number of properties, ids, offsets and sizes; one made from ids and sizes;
// one with more properties added
void RpPrtStdPropTabGetProperties(void* props, int* count, int** ids, int** offsets, int** sizes);
void* RpPrtStdPropTabCreate(int count, int* ids, int* sizes);
void* RpPrtStdPropTabAppend(void* props, int count, int* ids, int* sizes);
// Where a property is in an emitter or a particle
int RpPrtStdPropTabGetPropOffset(void* props, int id);
// Clears an emitter's particles
void fn_800AF070(Struct_80342E30* emitter);
// Takes the trail off an emitter, and puts it on (keeping length positions)
Struct_80342E30* fn_800A9960(Struct_80342E30* emitter);
}

// The emitter's callbacks: they start a particle's trail, add to it, and draw the trails
extern "C" {
Struct_80342E30* fn_800A900C(RpAtomic* atomic, Struct_80342E30* emitter);
Struct_800A91FC* fn_800A91FC(Struct_80342E30* emitter, Struct_800A91FC* batch);
Struct_80342E30* fn_800A93F4(RpAtomic* atomic, Struct_80342E30* emitter);
}

#endif
