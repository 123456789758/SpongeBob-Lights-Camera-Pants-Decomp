#ifndef GAME_UNK_801CDD44_H
#define GAME_UNK_801CDD44_H

#include "engine/camera/unk_8004CF80.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/objects/unk_8002780C.h"
#include "game/rendering/unk_801CFC2C.h"

// The classes of unk_801CDD44.cpp: a camera mode that frames the objects the camera tracks, and a
// blob-shadow object. The names are made up.

// The camera mode's data
struct Struct_801CDD44_Data {
    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ bool unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
};

// A camera mode that keeps the tracked objects in view, looking along a fixed plane normal
class Struct_801CDF34 : public Struct_8004CF80 {
public:
    // (inlined in its maker: it has no address of its own)
    Struct_801CDF34() {
        // NON-MATCHING: first draft
        unkD0.unkC = 0;
        unk74 = 0.8f;
        unk78 = 0.7f;
        unk7C = 10.0f;
        unk80 = 50.0f;
        unk8C = 0.0f;
        unk88 = 0.0f;
        unk84 = 0.0f;
        unk90 = 0.4f;
        unk94 = 2.0f;
        unk98 = 0.2f;
        unk9C.unk0 = Struct_80007C74(0.0f, 0.0f, 1.0f);
        unk9C.unkC = 0.0f;
        // The identity
        unkD0.unk0.x = 1.0f;
        unkD0.unk10.x = 0.0f;
        unkD0.unk20.x = 0.0f;
        unkD0.unk30.x = 0.0f;
        unkD0.unk0.y = 0.0f;
        unkD0.unk10.y = 1.0f;
        unkD0.unk20.y = 0.0f;
        unkD0.unk30.y = 0.0f;
        unkD0.unk0.z = 0.0f;
        unkD0.unk10.z = 0.0f;
        unkD0.unk20.z = 1.0f;
        unkD0.unk30.z = 0.0f;
        unkD0.unkC = 0;
        unkD0.unk1C = 0;
        unkD0.unk2C = 0;
        unkD0.unk3C = 0;
        unk110 = -3.4028235e38f;
        unk114 = 3.4028235e38f;
    }
    virtual ~Struct_801CDF34();
    virtual void fn_vt2C(float dt);

    // Sets the plane it looks along, and the view's axes
    void fn_801CDF34(const Struct_8000DCDC* plane);

    // Sets how low and high the objects are taken to be
    void fn_setHeights(float low, float high) {
        unk110 = low;
        unk114 = high;
    }

    /* 0x74 */ float unk74;  // how much of the field of view across is used
    /* 0x78 */ float unk78;  // and up
    /* 0x7C */ float unk7C;  // the nearest distance to the objects
    /* 0x80 */ float unk80;  // the farthest
    /* 0x84 */ float unk84;  // the offset across, up and along
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;  // how long moving takes
    /* 0x94 */ float unk94;  // how long moving back takes
    /* 0x98 */ float unk98;  // and forward
    /* 0x9C */ Struct_8000DCDC unk9C;
    /* 0xAC */ Struct_800059D4 unkAC;
    /* 0xB8 */ Struct_800059D4 unkB8;
    /* 0xC4 */ Struct_800059D4 unkC4;
    /* 0xD0 */ Struct_80031DC8_Matrix unkD0;  // the view's axes
    /* 0x110 */ float unk110;  // the lowest the objects are taken to be
    /* 0x114 */ float unk114;  // and the highest
};

// Makes the mode
Struct_8004CF80* fn_801CDD44(Struct_80023FF8* camera, Struct_80024768* data);

// What a shadowed object is made from
struct Struct_801CEE54_Data : public Struct_80022270 {
    /* 0x60 */ Struct_80024768* unk60;
    /* 0x64 */ Struct_80024768* unk64;
    /* 0x68 */ void* unk68;
    /* 0x6C */ const char* unk6C;  // its model, and the model its shadow is cast by
    /* 0x70 */ const char* unk70;
    /* 0x74 */ float unk74;  // the shadow's size
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ const char* unk88;  // the bone it follows
    /* 0x8C */ bool unk8C;
    /* 0x8D */ bool unk8D;
    /* 0x8E */ bool unk8E;
    /* 0x8F */ bool unk8F;
    /* 0x90 */ bool unk90;
    /* 0x94 */ Struct_80007C74 unk94;  // its offset
};

// An object that casts a blob shadow
class Struct_801CED34 : public Struct_8002780C, public Struct_801CFC2C {
public:
    Struct_801CED34(const Struct_80026CAC& h);
    virtual ~Struct_801CED34();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x801CFBD4
    virtual unsigned int fn_vt44() {
        return 100;
    }
    virtual void* fn_vt0C_Shadow();
    virtual bool fn_vt10_Shadow();
    virtual void fn_vt14_Shadow(Struct_80007C74* pos);
    virtual Struct_8006E550* fn_vt18_Shadow();
    virtual RwMatrix* fn_vt1C_Shadow();
    virtual void fn_vt20_Shadow(float* x, float* y);
    virtual void fn_vt24_Shadow(RwCamera* camera);

    // Starts or stops rendering its model into the shadow's texture
    void fn_801CF3F0(bool on);
    // The model of the object it's attached to, and that object
    class Struct_80042090* fn_801CF754();
    Struct_80021F3C* fn_801CF788();

    /* 0x88 */ RpClump* unk88;      // the model the shadow is cast by
    /* 0x8C */ RwTexture* unk8C;    // the shadow
    /* 0x90 */ RwRaster* unk90;     // and a raster to blur it in
    /* 0x94 */ unsigned char unk94;  // the index of its model's resource
    /* 0x95 */ unsigned char unk95;  // and of the one the shadow is cast by
    /* 0x96 */ bool unk96;
    /* 0x98 */ Struct_80007C74 unk98;
    /* 0xA4 */ const char* unkA4;
    /* 0xA8 */ bool unkA8;
    /* 0xA9 */ bool unkA9;
    /* 0xAA */ bool unkAA;
    /* 0xAB */ bool unkAB;
    /* 0xAC */ bool unkAC;
    /* 0xB0 */ int unkB0;  // the bone's index (-1 until found)
};

#endif
