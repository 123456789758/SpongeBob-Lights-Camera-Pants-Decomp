#ifndef ENGINE_UNK_80039F30_H
#define ENGINE_UNK_80039F30_H

#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/math/unk_80096AA4.h"
#include <math.h>

// An object's movement part that follows key frames (unk_8003A04C.cpp), and the matrix helpers the
// movement units share. Placeholder names throughout.

class gmMachine;

extern "C" {
// m from a unit quaternion
void fn_80093DFC(RwMatrixTag* m, const RtQuat* q);
}

// Copies a matrix a part at a time
inline void fn_copyMatrix(RwMatrixTag& d, const RwMatrixTag& s) {
    d.right = s.right;
    d.flags = s.flags;
    d.up = s.up;
    d.pad1 = s.pad1;
    d.at = s.at;
    d.pad2 = s.pad2;
    d.pos = s.pos;
    d.pad3 = s.pad3;
}

// Turns m's axes about its x, y and z axes
inline void fn_turnX(RwMatrixTag& m, float a) {
    float s = sinf(a);
    float c = cosf(a);
    float x = m.up.x;
    m.up.x = m.up.x * c + m.at.x * s;
    m.at.x = x * -s + m.at.x * c;
    float y = m.up.y;
    m.up.y = m.up.y * c + m.at.y * s;
    m.at.y = y * -s + m.at.y * c;
    float z = m.up.z;
    m.up.z = m.up.z * c + m.at.z * s;
    m.at.z = z * -s + m.at.z * c;
}

inline void fn_turnY(RwMatrixTag& m, const float& a) {
    float s = sinf(a);
    float c = cosf(a);
    float x = m.right.x;
    m.right.x = m.right.x * c + m.at.x * -s;
    m.at.x = x * s + m.at.x * c;
    float y = m.right.y;
    m.right.y = m.right.y * c + m.at.y * -s;
    m.at.y = y * s + m.at.y * c;
    float z = m.right.z;
    m.right.z = m.right.z * c + m.at.z * -s;
    m.at.z = z * s + m.at.z * c;
}

inline void fn_turnZ(RwMatrixTag& m, float a) {
    float s = sinf(a);
    float c = cosf(a);
    float x = m.right.x;
    m.right.x = m.right.x * c + m.up.x * s;
    m.up.x = x * -s + m.up.x * c;
    float y = m.right.y;
    m.right.y = m.right.y * c + m.up.y * s;
    m.up.y = y * -s + m.up.y * c;
    float z = m.right.z;
    m.right.z = m.right.z * c + m.up.z * s;
    m.up.z = z * -s + m.up.z * c;
}

// A key frame as the data gives it: where, turned how, and scaled how
struct Struct_8003AF98_Key {
    /* 0x00 */ RwV3d unk0;
    /* 0x0C */ RtQuat unkC;
    /* 0x1C */ RwV3d unk1C;
};

// A key frame, and how far along the path it is
struct Struct_8003B1E8_Key : public Struct_8003AF98_Key {
    /* 0x28 */ float unk28;
};

// The part following key frames (kind 2): it runs along them (looping, or there and back), or goes
// to a key or a point along them when the scripts say so, slowing down and bouncing
class Struct_8003A240 : public Struct_80031DC8 {
public:
    Struct_8003A240();
    // 0x8003CA74
    virtual ~Struct_8003A240() {}
    virtual void fn_vt2C(float dt);
    virtual void fn_vt0C();
    // 0x8003CA5C
    virtual int fn_vt4C() { return 2; }
    // 0x8003CA64
    // Its speed
    virtual float fn_vt80() { return unk90; }
    // 0x8003CA20
    virtual void fn_vt84(float speed) { unk90 = speed; }
    // 0x8003CA28
    // Puts it at a key, or at a point along the path (0-1)
    virtual void fn_vt88(int key) { unk98 = unkAC = unkC8[key].unk28; }
    virtual void fn_vt8C(float f);
    // Sends it to a point along the path
    virtual void fn_vt90(float f);
    // 0x8003CA18
    // How long it waits at each key
    virtual void fn_vt94(float time) { unk84 = time; }
    // Sets its keys
    virtual void fn_vt98(Struct_8003AF98_Key* keys, int count);
    // 0x8003CA6C
    // Whether it's going somewhere (rather than running along)
    virtual bool fn_vt9C() { return unkA8; }
    virtual void fn_vtA0(bool b);
    // 0x8003CA44
    // Sends it to a key
    virtual void fn_vtA4(int key) { unkAC = unkC8[key].unk28; }
    // 0x8003C9E4
    // How much it eases in and out between keys
    virtual void fn_vtA8(float f) { unk94 = f; }
    // 0x8003C9EC
    // How fast it turns (degrees for each unit along the path)
    virtual void fn_vtAC(float degrees) {
        unkA4 = 0.017453292f * degrees;
        fn_8003B99C();
    }

    // Moves its keys by m (relative to the first)
    void fn_8003A3F4(const RwMatrixTag* m);
    // Adds a key, and works out the lengths again
    void fn_8003B1E8(Struct_8003B1E8_Key* key);
    void fn_8003B99C();

    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    // How long it still waits
    /* 0x88 */ float unk88;
    /* 0x8C */ int unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    // Where it is along the path, the path's length and the way back from the last key
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ bool unkA8;
    // Whether it's signalled it's done
    /* 0xA9 */ bool unkA9;
    // Where it's going, its acceleration and deceleration, its speed, and how it bounces
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ int unkC0;
    /* 0xC4 */ bool unkC4;
    /* 0xC8 */ Struct_8003B1E8_Key* unkC8;
};

// Registers the scripts' functions for it
void fn_8003C9B8(gmMachine* a_machine, int a_type);

#endif
