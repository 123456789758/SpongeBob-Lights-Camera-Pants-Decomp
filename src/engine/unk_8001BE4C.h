#ifndef ENGINE_UNK_8001BE4C_H
#define ENGINE_UNK_8001BE4C_H

#include "engine/unk_8001BDBC.h"
#include "engine/unk_80007BC8.h"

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

    Struct_8001BDBC* unk8;
    RtAnimInterpolator* unkC;
    int unk10;
    unsigned int unk14;
    float unk18;
    float unk1C;
    float unk20;
    float unk24;
    float unk28;
    float unk2C;
    float unk30;
    float unk34;
    gmUserObject* unk38;
};

// An iterator over a blender's animations
struct Struct_8001C124 {
    Struct_8001C124() {}
    Struct_8001C124(Struct_80008A8C* head) {
        unk0 = static_cast<Struct_8001E37C*>(head->unk0);
        unk4 = head;
    }
    // Through a copy of this, as the k-d tree's iterator does (unk_80008514.h)
    Struct_8001C124& operator=(const Struct_8001C124& it) {
        Struct_8001C124* p = this;
        p->unk0 = it.unk0;
        p->unk4 = it.unk4;
        return *p;
    }
    bool fn_valid() { return unk4 != 0 && static_cast<Struct_80008A8C*>(unk0) != unk4; }
    void operator++() { unk0 = static_cast<Struct_8001E37C*>(unk0->unk0); }
    Struct_8001E37C* operator*() { return unk0; }

    Struct_8001E37C* unk0;
    Struct_80008A8C* unk4;
};

// A list head (empty, it points at itself)
struct Struct_8001BF64_List : Struct_80008A8C {
    Struct_8001BF64_List() {
        unk0 = this;
        unk4 = this;
    }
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
    // Called before an animation is taken out
    virtual void fn_8001C9D0(Struct_8001E37C* a) {}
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

    RpHAnimHierarchy* unk4;
    Struct_80007BC8* unk8;
    Struct_8001BF64_List unkC;
    float unk14;
    float unk18;
    float unk1C;
    float unk20;
    float unk24;
    float unk28;
    unsigned int unk2C;
    float unk30;
    float unk34;
    float unk38;
    float unk3C;
    float unk40;
    unsigned int unk44;
};

#endif
