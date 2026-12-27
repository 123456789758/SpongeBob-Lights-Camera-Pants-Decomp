#ifndef ENGINE_UNK_8001BE4C_H
#define ENGINE_UNK_8001BE4C_H

#include "engine/animation/unk_8001BDBC.h"
#include "engine/physics/unk_80007BC8.h"

class gmUserObject;

// The animation blender (unk_8001BE4C.cpp) and the animations it blends (unk_8001E37C.cpp).
// Placeholder names throughout.

// An animation playing in a blender, on an interpolator of its own, with a weight
struct Struct_8001E37C : Struct_80008A8C {
    // Starts anim playing (false if it can't)
    bool fn_8001E37C(Struct_8001BDBC* anim, int x);
    // Stops it
    void fn_8001E444();
    // Steps it on by dt (false once it's finished)
    bool fn_8001E4B8(float dt);
    // Brings its interpolator up to its time
    bool fn_8001E830();
    // Sets its speed so it plays in the given time
    void fn_8001E928(float time);
    // Its user object in the scripts (made the first time)
    gmUserObject* fn_8001E950();
    // Signals the scripts waiting on it
    void fn_8001E9A0();
    // Calls cb with each event passed in the last step
    bool fn_8001E9E8(void (*cb)(const char* event, void* data), void* data);
    // Calls cb with each event from from up to to (true if there were any)
    bool fn_8001EB08(float from, float to, void (*cb)(const char* event, void* data), void* data);
    // How far through the animation it is (0 to 1)
    float fn_phase() { return unk18 / unk8->unk8; }
    void fn_setPhase(float p) {
        unk18 = p * unk8->unk8;
        unk1C = unk18;
    }

    /* 0x08 */ Struct_8001BDBC* unk8;
    /* 0x0C */ RtAnimInterpolator* unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ unsigned int unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ gmUserObject* unk38;
};

// A list head (empty, it points at itself)
struct Struct_8001BF64_List : Struct_80008A8C {
    Struct_8001BF64_List() {
        unk0 = this;
        unk4 = this;
    }
    // Nothing to do (the links aren't the list's)
    ~Struct_8001BF64_List() {}
};

// Blends the animations playing on a hierarchy (by their weights) and keeps its root still, or moving
class Struct_8001BF64 {
public:
    Struct_8001BF64();
    ~Struct_8001BF64();
    // Sets the hierarchy (and the skin's bind pose, if there's a skin)
    void fn_8001C01C(RpHAnimHierarchy* h, RpSkin* skin, bool modelling);
    // Steps the animations on by dt, taking out the finished ones
    virtual bool fn_8001C124(float dt);
    // Blends the animations into the hierarchy (the bind pose if there are none)
    virtual bool fn_8001C1EC();
    // 0x8001C9D0
    // Called before an animation is taken out
    virtual void fn_8001C9D0(Struct_8001E37C* a) {}
    // 0x8001C9CC
    // Called with each event an animation passes
    virtual void fn_8001C9CC(Struct_8001E37C* a, const char* event) {}
    // Starts anim playing (0 if it can't be)
    Struct_8001E37C* fn_8001C56C(Struct_8001BDBC* anim, int x);
    // Takes an animation out
    bool fn_8001C6A0(Struct_8001E37C* a);
    // Takes them all out
    void fn_8001C704();
    // A sphere round all the animations' spheres (false if there are none)
    bool fn_8001C794(Struct_80007C74* center, float* radius);

    /* 0x04 */ RpHAnimHierarchy* unk4;
    /* 0x08 */ Struct_80007BC8* unk8;
    /* 0x0C */ Struct_8001BF64_List unkC;
    /* 0x14 */ Struct_80007C74 unk14;
    /* 0x20 */ Struct_80007C74 unk20;
    /* 0x2C */ unsigned int unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    /* 0x44 */ unsigned int unk44;
};

#endif
