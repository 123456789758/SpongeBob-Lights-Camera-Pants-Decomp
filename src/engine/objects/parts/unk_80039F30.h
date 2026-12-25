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
void fn_80093DFC(RwMatrix* m, const RtQuat* q);
}

// Copies a matrix a part at a time
inline void fn_copyMatrix(RwMatrix& d, const RwMatrix& s) {
    d.unk0 = s.unk0;
    d.unkC = s.unkC;
    d.unk10 = s.unk10;
    d.unk1C = s.unk1C;
    d.unk20 = s.unk20;
    d.unk2C = s.unk2C;
    d.unk30 = s.unk30;
    d.unk3C = s.unk3C;
}

// Turns m's axes about its x, y and z axes
inline void fn_turnX(RwMatrix& m, float a) {
    float s = sin(a);
    float c = cos(a);
    float x = m.unk10.x;
    float y = m.unk10.y;
    float z = m.unk10.z;
    m.unk10.x = x * c + m.unk20.x * s;
    m.unk20.x = x * -s + m.unk20.x * c;
    m.unk10.y = y * c + m.unk20.y * s;
    m.unk20.y = y * -s + m.unk20.y * c;
    m.unk10.z = z * c + m.unk20.z * s;
    m.unk20.z = z * -s + m.unk20.z * c;
}

inline void fn_turnY(RwMatrix& m, float a) {
    float s = sin(a);
    float c = cos(a);
    float x = m.unk0.x;
    float y = m.unk0.y;
    float z = m.unk0.z;
    m.unk0.x = x * c + m.unk20.x * -s;
    m.unk20.x = x * s + m.unk20.x * c;
    m.unk0.y = y * c + m.unk20.y * -s;
    m.unk20.y = y * s + m.unk20.y * c;
    m.unk0.z = z * c + m.unk20.z * -s;
    m.unk20.z = z * s + m.unk20.z * c;
}

inline void fn_turnZ(RwMatrix& m, float a) {
    float s = sin(a);
    float c = cos(a);
    float x = m.unk0.x;
    float y = m.unk0.y;
    float z = m.unk0.z;
    m.unk0.x = x * c + m.unk10.x * s;
    m.unk10.x = x * -s + m.unk10.x * c;
    m.unk0.y = y * c + m.unk10.y * s;
    m.unk10.y = y * -s + m.unk10.y * c;
    m.unk0.z = z * c + m.unk10.z * s;
    m.unk10.z = z * -s + m.unk10.z * c;
}

// A key frame as the data gives it: where, turned how, and scaled how
struct Struct_8003AF98_Key {
    RwV3d unk0;
    RtQuat unkC;
    RwV3d unk1C;
};

// A key frame, and how far along the path it is
struct Struct_8003B1E8_Key : public Struct_8003AF98_Key {
    float unk28;
};

// The part following key frames (kind 2): it runs along them (looping, or there and back), or goes
// to a key or a point along them when the scripts say so, slowing down and bouncing
class Struct_8003A240 : public Struct_80031DC8 {
public:
    Struct_8003A240();
    virtual ~Struct_8003A240() {}
    virtual void fn_vt2C(float dt);
    virtual void fn_vt0C();
    virtual int fn_vt4C() { return 2; }
    // Its speed
    virtual float fn_vt80() { return unk90; }
    virtual void fn_vt84(float speed) { unk90 = speed; }
    // Puts it at a key, or at a point along the path (0-1)
    // NON-MATCHING: offsets or constants
    virtual void fn_vt88(int key) { unkAC = unk98 = unkC8[key].unk28; }
    virtual void fn_vt8C(float f);
    // Sends it to a point along the path
    virtual void fn_vt90(float f);
    // How long it waits at each key
    virtual void fn_vt94(float time) { unk84 = time; }
    // Sets its keys
    virtual void fn_vt98(const Struct_8003AF98_Key* keys, int count);
    // Whether it's going somewhere (rather than running along)
    virtual bool fn_vt9C() { return unkA8; }
    virtual void fn_vtA0(bool b);
    // Sends it to a key
    virtual void fn_vtA4(int key) { unkAC = unkC8[key].unk28; }
    // How much it eases in and out between keys
    virtual void fn_vtA8(float f) { unk94 = f; }
    // How fast it turns (degrees for each unit along the path)
    virtual void fn_vtAC(float degrees) {
        unkA4 = 0.017453292f * degrees;
        fn_8003B99C();
    }

    // Moves its keys by m (relative to the first)
    void fn_8003A3F4(const RwMatrix* m);
    // Adds a key, and works out the lengths again
    void fn_8003B1E8(Struct_8003B1E8_Key* key);
    void fn_8003B99C();

    float unk80;
    float unk84;
    // How long it still waits
    float unk88;
    int unk8C;
    float unk90;
    float unk94;
    // Where it is along the path, the path's length and the way back from the last key
    float unk98;
    float unk9C;
    float unkA0;
    float unkA4;
    bool unkA8;
    // Whether it's signalled it's done
    bool unkA9;
    // Where it's going, its acceleration and deceleration, its speed, and how it bounces
    float unkAC;
    float unkB0;
    float unkB4;
    float unkB8;
    float unkBC;
    int unkC0;
    bool unkC4;
    Struct_8003B1E8_Key* unkC8;
};

// Registers the scripts' functions for it
void fn_8003C9B8(gmMachine* a_machine, int a_type);

#endif
