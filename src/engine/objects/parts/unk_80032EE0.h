#ifndef ENGINE_UNK_80032EE0_H
#define ENGINE_UNK_80032EE0_H

#include "engine/objects/parts/unk_80039F30.h"
#include "engine/world/unk_800604C0.h"

// The biped movement part (unk_80033064.cpp): an object that walks to a target (a point, a
// waypoint, near or in front of something), turning, speeding up and slowing down, finding its way
// along the waypoints, pushed about by impulses and gravity, and tinted by the floor it stands on.
// Placeholder names throughout.

class gmMachine;

// The biped movement part (kind 3)
class Struct_800331EC : public Struct_80031DC8 {
public:
    Struct_800331EC();
    virtual ~Struct_800331EC() {}
    virtual void fn_vt2C(float dt);
    virtual void fn_vt0C();
    virtual int fn_vt4C() { return 3; }
    // The target (relative to it while flag 1 is set), and the target in the world and relative
    // to it; sets the target
    virtual Struct_80007C74* fn_vt80() { return reinterpret_cast<Struct_80007C74*>(&unkC0); }
    virtual Struct_80007C74 fn_vt84();
    virtual Struct_80007C74 fn_vt88();
    virtual void fn_vt8C(const Struct_80007C74* target);
    virtual void fn_vt90(const Struct_80007C74* target);
    // Its top speed, acceleration, deceleration, speed, turn speed and the rest
    virtual float fn_vt94() { return unkD0; }
    virtual void fn_vt98(float f) { unkD0 = f; }
    virtual float fn_vt9C() { return unkD4; }
    virtual void fn_vtA0(float f) { unkD4 = f; }
    virtual float fn_vtA4() { return unkD8; }
    virtual void fn_vtA8(float f) { unkD8 = f; }
    virtual float fn_vtAC() { return unkCC; }
    virtual void fn_vtB0(float f) { unkCC = f; }
    virtual float fn_vtB4() { return unkDC; }
    virtual void fn_vtB8(float f) { unkDC = f; }
    virtual RwMatrix* fn_vtBC() { return &unkF0; }
    virtual void fn_vtC0(const RwMatrix* m) { unkF0 = *m; }
    virtual float fn_vtC4() { return unkE0; }
    virtual void fn_vtC8(float f) { unkE0 = f; }
    virtual float fn_vtCC() { return unkE4; }
    virtual void fn_vtD0(float f) { unkE4 = f; }
    virtual void fn_vtD4(float f) { unkE8 = f; }
    // Its grip, and the multiplier on it
    virtual void fn_vtD8(float f) { unk13C = f; }
    virtual void fn_vtDC(float f) { unk140 = f; }
    virtual float fn_vtE0() {
        float grip = unk13C * unk140;
        if (grip > 1.0f) {
            return 1.0f;
        }
        return grip;
    }
    virtual RwV3d* fn_vtE4() { return &unk194; }
    virtual RwV3d* fn_vtE8() { return &unk17C; }
    // Its gravity
    virtual void fn_vtEC(const RwV3d* g) { unk15C = *g; }
    virtual Struct_80007C74* fn_vtF0() { return reinterpret_cast<Struct_80007C74*>(&unk15C); }
    // Its velocity
    virtual void fn_vtF4(const RwV3d* v) { unk150 = *v; }
    virtual RwV3d* fn_vtF8() { return &unk150; }
    virtual Struct_80007C74* fn_vtFC() { return reinterpret_cast<Struct_80007C74*>(&unk188); }
    virtual Struct_80007C74* fn_vt100() { return reinterpret_cast<Struct_80007C74*>(&unk1BC); }
    // Whether it's on the floor, and whether it's free
    virtual bool fn_vt104() { return unk16C > 0; }
    virtual bool fn_vt108() { return !unk169; }
    // How steep a floor it walks on (in degrees)
    virtual void fn_vt10C(float degrees) { unk1A4 = cos(0.017453292f * degrees); }
    virtual bool fn_vt110() { return unk1A8; }
    virtual void fn_vt114(bool b) { unk168 = b; }
    // Pushes it by v (moving it at once)
    virtual void fn_vt118(const Struct_80007C74* v, bool b) {
        unk1B8 = true;
        unk1AC.x += v->x;
        unk1AC.y += v->y;
        unk1AC.z += v->z;
        unk1B9 = b;
    }
    virtual RwV3d* fn_vt11C() { return &unk5C; }
    virtual RtQuat* fn_vt120() { return &unk68; }
    virtual void fn_vt124() {
        unk5C.x = 0.0f;
        unk5C.y = 0.0f;
        unk5C.z = 0.0f;
        unk144 = 2;
    }
    // Gives it an impulse
    virtual void fn_vt128(const Struct_80007C74* impulse);
    // Stops its physics
    virtual void fn_vt12C() {
        unk1BC.x = 0.0f;
        unk1BC.y = 0.0f;
        unk1BC.z = 0.0f;
        unk150.x = 0.0f;
        unk150.y = 0.0f;
        unk150.z = 0.0f;
    }
    virtual void fn_vt130() {
        unk1BC.x = 0.0f;
        unk1BC.y = 0.0f;
        unk1BC.z = 0.0f;
    }
    // Whether it pushes what it walks into
    virtual void fn_vt134(bool b) { unk1E8 = b; }
    virtual RwV3d* fn_vt138() { return &unk1D0; }
    // The impulse it gives what it pushes
    virtual void fn_vt13C(float x, float y, float z) {
        unk1DC.x = x;
        unk1DC.y = y;
        unk1DC.z = z;
    }
    virtual float fn_vt140() { return unk178; }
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
    void fn_80036088(float dt);
    void fn_80036360(float dt);
    // Takes the floor's tint
    void fn_800371E0(float dt);
    void fn_80037388(float dt);
    // Finds the way to target along the waypoints
    void fn_800380A8(const Struct_80007C74* target);
    // Stops finding its way
    void fn_stopPath();

    // Its frame's matrix (this frame)
    RwMatrix unk80;
    RwV3d unkC0;
    float unkCC;
    float unkD0;
    float unkD4;
    float unkD8;
    float unkDC;
    float unkE0;
    float unkE4;
    float unkE8;
    int unkEC;
    RwMatrix unkF0;
    RwV3d unk130;
    float unk13C;
    float unk140;
    int unk144;
    float unk148;
    bool unk14C;
    RwV3d unk150;
    RwV3d unk15C;
    bool unk168;
    bool unk169;
    int unk16C;
    float unk170;
    float unk174;
    float unk178;
    RwV3d unk17C;
    RwV3d unk188;
    RwV3d unk194;
    float unk1A0;
    float unk1A4;
    bool unk1A8;
    // An impulse that moves it at once
    RwV3d unk1AC;
    bool unk1B8;
    bool unk1B9;
    bool unk1BA;
    bool unk1BB;
    RwV3d unk1BC;
    float unk1C8;
    float unk1CC;
    RwV3d unk1D0;
    RwV3d unk1DC;
    bool unk1E8;
    bool unk1E9;
    // The floor's tint it's taking, and its tint
    float unk1EC[4];
    float unk1FC[4];
    float unk20C;
    unsigned char unk210[4];
    // The waypoint it's going to, how far along the path, whether it's finding a path, and the path
    int unk214;
    int unk218;
    bool unk21C;
    Struct_80062440_node unk220;
    int unk234[3];
};

// Registers the scripts' movement functions, and the bipeds'
void fn_80032EE0(gmMachine* a_machine, int a_type);
void fn_80039C38(gmMachine* a_machine, int a_type);

#endif
