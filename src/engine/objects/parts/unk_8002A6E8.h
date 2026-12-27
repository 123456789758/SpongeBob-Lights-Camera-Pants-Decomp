#ifndef ENGINE_UNK_8002A6E8_H
#define ENGINE_UNK_8002A6E8_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001BE4C.h"
#include "engine/objects/unk_803508D0.h"

// An object's animation part (unk_8002A758.cpp): a blender playing the object's animations, two
// for each of the 8 sets of bones an animation can move (the second fading in over the first), and
// keeping the frames attached to bones with them. Placeholder names throughout.

class Struct_8001CAB8;
class gmMachine;

// RenderWare (only the parts used)
struct RpAtomic;
struct RpGeometry;
extern "C" {
RwMatrixTag* RwMatrixTransform(RwMatrixTag* m, const RwMatrixTag* transform, int combine);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
RwFrame* RwFrameForAllChildren(RwFrame* frame, RwFrame* (*cb)(RwFrame* frame, void* data), void* data);
RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame);
RpAtomic* RpSkinAtomicSetHAnimHierarchy(RpAtomic* atomic, RpHAnimHierarchy* h);
RpSkin* RpSkinGeometryGetSkin(RpGeometry* geometry);
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
}

// One of the systems the game runs each frame (unk_80061FC8.cpp keeps the list of them). Its
// destructor is inline: the systems' destructors all inline it.
class Struct_8002A6E8 : public Struct_80008A8C {
public:
    Struct_8002A6E8() : unkC(true), unkD(true), unk10(0) {}
    // 0x8002A6E8
    virtual ~Struct_8002A6E8() {}
    // Starts it, steps it on, draws it and stops it
    virtual bool fn_vt0C() = 0;
    virtual bool fn_vt10(float dt) = 0;
    virtual bool fn_vt14(float dt) = 0;
    virtual bool fn_vt18() = 0;
    // Switches its steps and its draws on or off (nothing here)
    // 0x8002A74C
    virtual void fn_vt1C(bool b) {}
    // 0x8002A750
    virtual void fn_vt20(bool b) {}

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
    /* 0x00 */ RwV3d unk0;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ RwV3d unk10;
    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ RwV3d unk20;
    /* 0x2C */ unsigned int unk2C;
    /* 0x30 */ RwV3d unk30;
    /* 0x3C */ unsigned int unk3C;
};
// A bone's matrix, as fn_8002B2E4 returns it
struct Struct_8002B0CC_X {
    Struct_8002B0CC_X() {}
    // From the x of each row, then the y, then the z
    Struct_8002B0CC_X(float rx, float ux, float ax, float px, float ry, float uy, float ay, float py, float rz,
                      float uz, float az, float pz) {
        unk0.x = rx;
        unk10.x = ux;
        unk20.x = ax;
        unk30.x = px;
        unk0.y = ry;
        unk10.y = uy;
        unk20.y = ay;
        unk30.y = py;
        unk0.z = rz;
        unk10.z = uz;
        unk20.z = az;
        unk30.z = pz;
        unkC = 0;
        unk1C = 0;
        unk2C = 0;
        unk3C = 0;
    }
    Struct_8002B0CC_X(const Struct_8002B0CC_M& m)
        : unk0(m.unk0), unkC(m.unkC), unk10(m.unk10), unk1C(m.unk1C), unk20(m.unk20), unk2C(m.unk2C), unk30(m.unk30), unk3C(m.unk3C) {}
    // RenderWare has to work out what kind of matrix it is again
    const RwMatrixTag* fn_changed() {
        unkC &= ~0x20000;
        return reinterpret_cast<const RwMatrixTag*>(this);
    }

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ Struct_80007C74 unk20;
    /* 0x2C */ unsigned int unk2C;
    /* 0x30 */ Struct_80007C74 unk30;
    /* 0x3C */ unsigned int unk3C;
} __attribute__((aligned(16)));

class Struct_8001DA18 : public Struct_8002CE84, public Struct_8001BF64 {
public:
    Struct_8001DA18() : Struct_8002CE84(0, 0xC, 0) {
        unkB9 = false;
        unkB0 = 0;
        unkB4 = 1.033335f;
        unkB8 = false;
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
    /* 0x70 */ Struct_8001E37C* unk70[2][8];
    // The controller (0 if none)
    /* 0xB0 */ Struct_8001CAB8* unkB0;
    // How long since the bones were last blended (they're blended at 30 a second when unkB8)
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ bool unkB8;
    // Whether they've been blended this frame
    /* 0xB9 */ bool unkB9;
};

// A new one
Struct_8001DA18* fn_8002A828();
// The hierarchy of a clump's frames, the hierarchy its skins use, and gives its skins h
RpHAnimHierarchy* fn_8002BE98(RpClump* clump);
bool fn_8002BF04(RpClump* clump, RpHAnimHierarchy* h);
RpSkin* fn_8002BF78(RpClump* clump);
// Registers the scripts' functions for objects of a_type and for their animations
void fn_8002CE00(gmMachine* a_machine, int a_type);

#endif
