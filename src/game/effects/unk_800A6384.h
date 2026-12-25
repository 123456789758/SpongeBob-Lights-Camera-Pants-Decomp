#ifndef GAME_UNK_800A6384_H
#define GAME_UNK_800A6384_H

// The effect that plays a model's animation and fades it (unk_800A6384.cpp). Placeholder names
// throughout.

#include "engine/unk_types.h"
#include "game/effects/unk_800A6218.h"

struct RpClump;
struct RpHAnimHierarchy;
struct RtAnimAnimation;

// An effect that plays a model: a clone of a clump, its animation and how it fades
class Struct_800A6F80 : public Struct_800A62A4 {
public:
    Struct_800A6F80();
    virtual ~Struct_800A6F80();
    virtual Struct_800A62A4* fn_vt0C();
    virtual int fn_vt10();
    virtual void fn_vt14(float dt);
    virtual void fn_vt18();
    virtual bool fn_vt1C(RwStream* stream, bool b);

    // Takes on a clone of a clump (and lets go of the one it had)
    void fn_800A6710(RpClump* clump);
    // Plays an animation on the clone, and works out how far it reaches
    void fn_800A6860(RtAnimAnimation* anim);
    // How long it lasts
    float fn_800A6F80();

    // The clump, and the bounding sphere its animation gives
    /* 0x08 */ RpClump* unk8;
    /* 0x0C */ RwSphere unkC;
    /* 0x1C */ RtAnimAnimation* unk1C;
    /* 0x20 */ RpHAnimHierarchy* unk20;
    // How long its particles last
    /* 0x24 */ float unk24;
    // How opaque it is at the start and the end, and how it fades between them
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ int unk30;
    /* 0x34 */ int unk34;
    /* 0x38 */ int unk38;
    /* 0x3C */ bool unk3C;
    /* 0x3D */ bool unk3D;
    /* 0x3E */ bool unk3E;
};

#endif
