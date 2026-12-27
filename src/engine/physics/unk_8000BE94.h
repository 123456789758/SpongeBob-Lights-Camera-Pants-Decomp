#ifndef ENGINE_UNK_8000BE94_H
#define ENGINE_UNK_8000BE94_H

#include "engine/physics/unk_80009DAC.h"

// A trigger (kind 4): a sphere, box or oriented box that keeps a list of the objects inside it and
// calls unkA0 (if set) as they come and go
class Struct_8000BE94 : public Struct_80009DAC {
public:
    Struct_8000BE94();
    virtual ~Struct_8000BE94();
    virtual void fn_8000A5DC(void* arg);
    virtual void fn_8000A2D8();

    // Makes the trigger a sphere of radius r, a box of half extents e, or an oriented box with the
    // given axes and half extents
    bool fn_8000BF98(float r);
    bool fn_8000BFB8(const Struct_80007C74* e);
    bool fn_8000BFE0(const Struct_80007C74* axes, const Struct_800059D4* extent);
    // Whether o touches the trigger
    bool fn_8000C158(Struct_80009DAC* o);
    // Adds o to and takes it out of the list
    bool fn_8000C20C(Struct_80009DAC* o);
    bool fn_8000C29C(Struct_80009DAC* o);

    /* 0xA0 */ void (*unkA0)(Struct_8000BE94* t, Struct_80009DAC* o, int left);
    /* 0xA4 */ Struct_80009A94<struct Struct_80009DAC*> unkA4;
    /* 0xB4 */ int unkB4;
    /* 0xB8 */ Struct_80007C78 unkB8;
    /* 0xF4 */ float unkF4;
};

#endif
