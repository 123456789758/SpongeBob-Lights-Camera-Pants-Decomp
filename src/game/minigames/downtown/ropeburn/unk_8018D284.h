#ifndef GAME_UNK_8018D284_H
#define GAME_UNK_8018D284_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"

// Rope Burn: The winch object and angle helpers (unk_8018D284.cpp). Placeholder names throughout.

// The heading of (x, y), from 0 to 2 pi
float fn_8018D284(float x, float y);
// The turn from the direction (ax, ay) to (bx, by), from -pi to pi
float fn_8018D2C8(float ax, float ay, float bx, float by);
// v turned by angle about the x, y or z axis
void fn_8018D39C(Struct_80007C74* out, const Struct_80007C74* v, float angle);
void fn_8018D430(Struct_80007C74* out, const Struct_80007C74* v, float angle);
void fn_8018D4C4(Struct_80007C74* out, const Struct_80007C74* v, float angle);

// What a winch object is made from
struct Struct_8018D558_Data : public Struct_80027AC4 {
    /* 0x78 */ float unk78;
    /* 0x7C */ const char* unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
};

// A winch object (object type 0x59): an object whose mode part is the rope
class Struct_8018D558 : public Struct_80027A14 {
public:
    Struct_8018D558(const Struct_80026CAC& h);
    virtual ~Struct_8018D558();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x8018D6AC
    virtual unsigned int fn_vt44() { return 0x59; }
};

#endif
