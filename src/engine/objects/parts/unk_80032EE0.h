#ifndef ENGINE_UNK_80032EE0_H
#define ENGINE_UNK_80032EE0_H

#include "engine/objects/parts/unk_80039F30.h"
#include "engine/world/unk_800604C0.h"

// The biped movement part (unk_80033064.cpp): an object that walks to a target (a point, a
// waypoint, near or in front of something), turning, speeding up and slowing down, finding its way
// along the waypoints, pushed about by impulses and gravity, and tinted by the floor it stands on.
// Placeholder names throughout.

class gmMachine;

// A colour (its sums leave the alpha alone)
struct Struct_80033CF0 {
    Struct_80033CF0() {}
    Struct_80033CF0(float r, float g, float b, float a) : r(r), g(g), b(b), a(a) {}
    Struct_80033CF0 operator-(const Struct_80033CF0& c) const {
        return Struct_80033CF0(r - c.r, g - c.g, b - c.b, a - c.a);
    }
    Struct_80033CF0& operator+=(const Struct_80033CF0& c) {
        r += c.r;
        g += c.g;
        b += c.b;
        return *this;
    }
    Struct_80033CF0& operator*=(float s) {
        r *= s;
        g *= s;
        b *= s;
        return *this;
    }

    /* 0x00 */ float r;
    /* 0x04 */ float g;
    /* 0x08 */ float b;
    /* 0x0C */ float a;
};

// The biped movement part (kind 3)
class Struct_800331EC : public Struct_80031DC8 {
public:
    Struct_800331EC();
    // 0x80039F9C
    virtual ~Struct_800331EC() {}
    virtual void fn_vt2C(float dt);
    virtual void fn_vt0C();
    // 0x80039D38
    virtual int fn_vt4C() { return 3; }
    // 0x80039CB8
    // The target (relative to it while flag 1 is set), and the target in the world and relative
    // to it; sets the target
    virtual Struct_80007C74* fn_vt80() { return &unkC0; }
    virtual Struct_80007C74 fn_vt84();
    virtual Struct_80007C74 fn_vt88();
    virtual void fn_vt8C(const Struct_80007C74* target);
    virtual void fn_vt90(const Struct_80007C74* target);
    // 0x80039D40
    // Its top speed, acceleration, deceleration, speed, turn speed and the rest
    virtual float fn_vt94() { return unkD0; }
    // 0x80039CB0
    virtual void fn_vt98(float f) { unkD0 = f; }
    // 0x80039D48
    virtual float fn_vt9C() { return unkD4; }
    // 0x80039CA8
    virtual void fn_vtA0(float f) { unkD4 = f; }
    // 0x80039D50
    virtual float fn_vtA4() { return unkD8; }
    // 0x80039CA0
    virtual void fn_vtA8(float f) { unkD8 = f; }
    // 0x80039D58
    virtual float fn_vtAC() { return unkCC; }
    // 0x80039D30
    virtual void fn_vtB0(float f) { unkCC = f; }
    // 0x80039D60
    virtual float fn_vtB4() { return unkDC; }
    // 0x80039C98
    virtual void fn_vtB8(float f) { unkDC = f; }
    // 0x80039D68
    virtual RwMatrixTag* fn_vtBC() { return &unkF0; }
    // 0x80039D70
    virtual void fn_vtC0(const RwMatrixTag* m) { unkF0 = *m; }
    // 0x80039DF4
    virtual float fn_vtC4() { return unkE0; }
    // 0x80039C90
    virtual void fn_vtC8(float f) { unkE0 = f; }
    // 0x80039DFC
    virtual float fn_vtCC() { return unkE4; }
    // 0x80039C88
    virtual void fn_vtD0(float f) { unkE4 = f; }
    // 0x80039C80
    virtual void fn_vtD4(float f) { unkE8 = f; }
    // 0x80039CE0
    // Its grip, and the multiplier on it
    virtual void fn_vtD8(float f) { unk13C = f; }
    // 0x80039CE8
    virtual void fn_vtDC(float f) { unk140 = f; }
    // 0x80039CC0
    virtual float fn_vtE0() {
        float grip = unk13C * unk140;
        if (grip > 1.0f) {
            return 1.0f;
        }
        return grip;
    }
    // 0x80039E04
    virtual RwV3d* fn_vtE4() { return &unk194; }
    // 0x80039E0C
    virtual RwV3d* fn_vtE8() { return &unk17C; }
    // 0x80039C64
    // Its gravity
    virtual void fn_vtEC(const RwV3d* g) { unk15C = *g; }
    // 0x80039E14
    virtual Struct_80007C74* fn_vtF0() { return &unk15C; }
    // 0x80039E1C
    // Its velocity
    virtual void fn_vtF4(const RwV3d* v) { unk150 = *v; }
    // 0x80039D20
    virtual RwV3d* fn_vtF8() { return &unk150; }
    // 0x80039E38
    virtual Struct_80007C74* fn_vtFC() { return &unk188; }
    // 0x80039D28
    virtual Struct_80007C74* fn_vt100() { return &unk1BC; }
    // 0x80039E40
    // Whether it's on the floor, and whether it's free
    virtual bool fn_vt104() { return unk16C > 0; }
    // 0x80039E54
    virtual bool fn_vt108() { return !unk169; }
    // 0x80039E64
    // How steep a floor it walks on (in degrees)
    virtual void fn_vt10C(float degrees) { unk1A4 = cos(0.017453292f * degrees); }
    // 0x80039EA0
    virtual bool fn_vt110() { return unk1A8; }
    // 0x80039EA8
    virtual void fn_vt114(bool b) { unk168 = b; }
    // 0x80039EB0
    // Pushes it by v (moving it at once)
    virtual void fn_vt118(const Struct_80007C74* v, bool b) {
        unk1B8 = true;
        unk1AC.x += v->x;
        unk1AC.y += v->y;
        unk1AC.z += v->z;
        unk1B9 = b;
    }
    // 0x80039EF0
    virtual RwV3d* fn_vt11C() { return &unk5C; }
    // 0x80039EF8
    virtual RtQuat* fn_vt120() { return &unk68; }
    // 0x80039F00
    virtual void fn_vt124() {
        unk5C.x = 0.0f;
        unk5C.y = 0.0f;
        unk5C.z = 0.0f;
        unk144 = 2;
    }
    // Gives it an impulse
    virtual void fn_vt128(const Struct_80007C74* impulse);
    // 0x80039D00
    // Stops its physics
    virtual void fn_vt12C() {
        unk1BC.x = 0.0f;
        unk1BC.y = 0.0f;
        unk1BC.z = 0.0f;
        unk150.x = 0.0f;
        unk150.y = 0.0f;
        unk150.z = 0.0f;
    }
    // 0x80039F1C
    virtual void fn_vt130() {
        unk1BC.x = 0.0f;
        unk1BC.y = 0.0f;
        unk1BC.z = 0.0f;
    }
    // 0x80039F30
    // Whether it pushes what it walks into
    virtual void fn_vt134(bool b) { unk1E8 = b; }
    // 0x80039F38
    virtual RwV3d* fn_vt138() { return &unk1D0; }
    // 0x80039CF0
    // The impulse it gives what it pushes
    virtual void fn_vt13C(float x, float y, float z) {
        unk1DC.x = x;
        unk1DC.y = y;
        unk1DC.z = z;
    }
    // 0x80039F40
    virtual float fn_vt140() { return unk178; }
    // 0x80039F48
    // Whether it's following a path it found
    virtual bool fn_vt144() {
        bool b = false;
        if (unk220.unk10 != 0 && (fn_vt60() & 0x80)) {
            b = true;
        }
        return b;
    }

    // The tint the floor gives it
    void fn_80033CF0(unsigned char* rgba);
    void fn_80034748(float dt);
    void fn_80034FF4(float dt);
    // Slows down (stopping, or braking), and speeds up
    void fn_80035774(float dt);
    void fn_800357AC(float dt);
    void fn_800357E4(float dt);
    void fn_8003584C(float dt);
    void fn_80036088();
    void fn_80036360(float dt);
    // Takes the floor's tint
    void fn_800371E0(float dt);
    void fn_80037388(float dt);
    // Finds the way to target along the waypoints
    void fn_800380A8(const Struct_80007C74* target);
    // Stops finding its way
    void fn_stopPath();

    // Its frame's matrix (this frame)
    /* 0x80 */ Struct_800331EC_Matrix unk80;
    /* 0xC0 */ Struct_80007C74 unkC0;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xF0 */ Struct_800331EC_Matrix unkF0;
    /* 0x130 */ RwV3d unk130;
    /* 0x13C */ float unk13C;
    /* 0x140 */ float unk140;
    /* 0x144 */ int unk144;
    /* 0x148 */ float unk148;
    /* 0x14C */ bool unk14C;
    /* 0x150 */ RwV3d unk150;
    /* 0x15C */ Struct_80007C74 unk15C;
    /* 0x168 */ bool unk168;
    /* 0x169 */ bool unk169;
    /* 0x16C */ int unk16C;
    /* 0x170 */ float unk170;
    /* 0x174 */ float unk174;
    /* 0x178 */ float unk178;
    /* 0x17C */ RwV3d unk17C;
    /* 0x188 */ Struct_80007C74 unk188;
    /* 0x194 */ RwV3d unk194;
    /* 0x1A0 */ float unk1A0;
    /* 0x1A4 */ float unk1A4;
    /* 0x1A8 */ bool unk1A8;
    // An impulse that moves it at once
    /* 0x1AC */ RwV3d unk1AC;
    /* 0x1B8 */ bool unk1B8;
    /* 0x1B9 */ bool unk1B9;
    /* 0x1BA */ bool unk1BA;
    /* 0x1BB */ bool unk1BB;
    /* 0x1BC */ Struct_80007C74 unk1BC;
    /* 0x1C8 */ float unk1C8;
    /* 0x1CC */ float unk1CC;
    /* 0x1D0 */ RwV3d unk1D0;
    /* 0x1DC */ RwV3d unk1DC;
    /* 0x1E8 */ bool unk1E8;
    /* 0x1E9 */ bool unk1E9;
    // The floor's tint it's taking, and its tint
    /* 0x1EC */ Struct_80033CF0 unk1EC;
    /* 0x1FC */ Struct_80033CF0 unk1FC;
    /* 0x20C */ float unk20C;
    /* 0x210 */ unsigned char unk210[4];
    // The waypoint it's going to, how far along the path, whether it's finding a path, and the path
    /* 0x214 */ int unk214;
    /* 0x218 */ int unk218;
    /* 0x21C */ bool unk21C;
    /* 0x220 */ Struct_80062440_node unk220;
    /* 0x234 */ int unk234[3];
};

// Registers the scripts' movement functions, and the bipeds'
void fn_80032EE0(gmMachine* a_machine, int a_type);
void fn_80039C38(gmMachine* a_machine, int a_type);

#endif
