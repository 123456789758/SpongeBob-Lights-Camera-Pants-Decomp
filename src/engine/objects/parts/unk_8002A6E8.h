#ifndef ENGINE_UNK_8002A6E8_H
#define ENGINE_UNK_8002A6E8_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001BE4C.h"

// An object's animation part (unk_8002A6E8.cpp): a blender playing the object's animations, two
// for each of the 8 sets of bones an animation can move (the second fading in over the first), and
// keeping the frames attached to bones with them. Placeholder names throughout.

class Struct_8001CAB8;
class gmMachine;

// RenderWare (only the parts used)
struct RpAtomic;
struct RpClump {
    int unk0;
    RwFrame* unk4;
};

extern "C" {
RwMatrix* RwMatrixTransform(RwMatrix* m, const RwMatrix* transform, int combine);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
RwFrame* RwFrameForAllChildren(RwFrame* frame, RwFrame* (*cb)(RwFrame* frame, void* data), void* data);
RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame);
RpAtomic* RpSkinAtomicSetHAnimHierarchy(RpAtomic* atomic, RpHAnimHierarchy* h);
RpHAnimHierarchy* RpSkinAtomicGetHAnimHierarchy(const RpAtomic* atomic);
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
}

// One of the systems the game runs each frame (unk_80061BC0.cpp keeps the list of them). Its
// destructor is inline: the systems' destructors all inline it.
class Struct_8002A6E8 : public Struct_80008A8C {
public:
    Struct_8002A6E8() : unkC(true), unkD(true), unk10(0) {}
    virtual ~Struct_8002A6E8() {}
    // Starts it, steps it on, draws it and stops it
    virtual bool fn_vt0C() = 0;
    virtual bool fn_vt10(float dt) = 0;
    virtual bool fn_vt14(float dt) = 0;
    virtual bool fn_vt18() = 0;
    // Switches its steps and its draws on or off (nothing here)
    virtual void fn_vt1C(bool b);
    virtual void fn_vt20(bool b);

    // Switches its steps or its draws on or off, and tells it
    void fn_setStepped(bool b) {
        unkC = b;
        fn_vt1C(b);
    }
    void fn_setDrawn(bool b) {
        unkD = b;
        fn_vt20(b);
    }

    /* 0x0C */ bool unkC;  // whether it's stepped on
    /* 0x0D */ bool unkD;  // whether it's drawn
    /* 0x10 */ class Struct_80061FC8* unk10;  // the list it's on
    /* 0x14 */ Struct_8009A2A8 unk14;  // its name
};

// A bone's matrix as the engine copies it: member by member
struct Struct_8002B0CC_M {
    Struct_8002B0CC_M() {}
    RwV3d unk0;
    unsigned int unkC;
    RwV3d unk10;
    unsigned int unk1C;
    RwV3d unk20;
    unsigned int unk2C;
    RwV3d unk30;
    unsigned int unk3C;
};
// A bone's matrix, as fn_8002B2E4 returns it
struct Struct_8002B0CC_X {
    Struct_8002B0CC_X() {}
    Struct_8002B0CC_X(const Struct_8002B0CC_M& m)
        : unk0(m.unk0), unkC(m.unkC), unk10(m.unk10), unk1C(m.unk1C), unk20(m.unk20), unk2C(m.unk2C), unk30(m.unk30), unk3C(m.unk3C) {}
    // RenderWare has to work out what kind of matrix it is again
    const RwMatrix* fn_changed() {
        unkC &= ~0x20000;
        return reinterpret_cast<const RwMatrix*>(this);
    }

    Struct_80007C74 unk0;
    unsigned int unkC;
    Struct_80007C74 unk10;
    unsigned int unk1C;
    Struct_80007C74 unk20;
    unsigned int unk2C;
    Struct_80007C74 unk30;
    unsigned int unk3C;
} __attribute__((aligned(16)));

class Struct_8001DA18 : public Struct_8002CE84, public Struct_8001BF64 {
public:
    Struct_8001DA18() : Struct_8002CE84(0, 0xC, 0) {
        unkB0 = 0;
        unkB4 = 1.0333335f;
        unkB8 = false;
        unkB9 = false;
    }
    virtual ~Struct_8001DA18();
    // Steps the animations on by dt
    virtual void fn_vt2C(float dt);
    // Releases it
    virtual void fn_vt0C();
    // The animations playing on the sets in mask (at most max of them, into out)
    virtual int fn_vt58(Struct_8001E37C** out, int mask, int max);
    // Fades every animation out over time
    virtual void fn_vt5C(float time, int mask);
    // Starts anim playing (on top of the one playing on its set, if keepPhase at its phase)
    virtual Struct_8001E37C* fn_vt60(Struct_8001BDBC* anim, int x, bool keepPhase);
    // Makes the animations on the sets in mask play in the given time, and at the given speed
    virtual void fn_vt64(float time, int mask);
    virtual void fn_vt68(float speed, int mask);
    virtual bool fn_8001C1EC();
    virtual void fn_8001C9D0(Struct_8001E37C* a);
    virtual void fn_8001C9CC(Struct_8001E37C* a, const char* event);
    // Whether it's done
    virtual bool fn_vt78();

    // Sets it up for o's hierarchy
    void fn_8002A8C0(Struct_80021F3C* o, RpHAnimHierarchy* h, RpSkin* skin, bool modelling);
    // Where a bone is, and its matrix (in the world, or local to the object)
    Struct_80007C74 fn_8002B0CC(int bone, bool local);
    Struct_8002B0CC_X fn_8002B2E4(int bone, bool local);

    // The animations playing on each set (the second fading in)
    Struct_8001E37C* unk70[2][8];
    // The controller (0 if none)
    Struct_8001CAB8* unkB0;
    // How long since the bones were last blended (they're blended at 30 a second when unkB8)
    float unkB4;
    bool unkB8;
    // Whether they've been blended this frame
    bool unkB9;
};

// A new one
Struct_8001DA18* fn_8002A828();
// The hierarchy of a clump's frames, the hierarchy its skins use, and gives its skins h
RpHAnimHierarchy* fn_8002BE98(RpClump* clump);
bool fn_8002BF04(RpClump* clump, RpHAnimHierarchy* h);
RpHAnimHierarchy* fn_8002BF78(RpClump* clump);
// Registers the scripts' functions for objects of a_type and for their animations
void fn_8002CE00(gmMachine* a_machine, int a_type);

#endif
