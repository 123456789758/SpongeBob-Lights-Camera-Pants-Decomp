#ifndef GAME_UNK_802B7504_H
#define GAME_UNK_802B7504_H

#include "engine/animation/unk_8001BE4C.h"
#include "game/ui/widgets/unk_801F4F98.h"

// The texture coordinate effect of the sprite widget (unk_802B7504.cpp and the start of
// unk_802B78E8.cpp). The names are made up.

// Moves a sprite widget's texture coordinates to new ones over time (the two axes can run at
// their own speed and easing)
class Struct_802B7504 : public Struct_801EB0E0 {
public:
    // Starts from the coordinates the widget has (inline, in its callers)
    Struct_802B7504(Struct_801F4F98* widget) : Struct_801EB0E0(widget) {
        // NON-MATCHING: first draft
        float uv[4];
        static_cast<Struct_801F4F98*>(unkC)->fn_801F61D8(uv);
        unk10[0].unk0 = uv[0];
        unk10[0].unk4 = uv[1];
        unk10[1].unk0 = uv[2];
        unk10[1].unk4 = uv[3];
        unk40 = unk44 = 1.0f;
        unk48 = unk4C = 0.0f;
    }
    virtual ~Struct_802B7504();
    virtual int fn_vt08();
    virtual int fn_vt0C();
    virtual bool fn_vt10();
    virtual void fn_vt14(float dt);

    // To all four coordinates over time
    void fn_802B7504(float u0, float v0, float u1, float v1, float time, int mode);
    // To the two u coordinates over time (at once if time is 0)
    void fn_802B755C(float u0, float u1, float time, int mode);

    /* 0x10 */ Struct_801F_Size unk10[2];  // the coordinates now
    /* 0x20 */ Struct_801F_Size unk20[2];  // where they started from
    /* 0x30 */ Struct_801F_Size unk30[2];  // where they're going
    /* 0x40 */ float unk40;     // how far the u and v have got (0 to 1)
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;  // how fast
    /* 0x4C */ float unk4C;
    /* 0x50 */ int unk50;  // the easing
    /* 0x54 */ int unk54;
};

#endif
