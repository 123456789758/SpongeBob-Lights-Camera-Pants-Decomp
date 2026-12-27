// The file name is made up (the original's isn't known).
// A small class that follows the object in a place: when it came, whether it's still there and when it
// left. The names are made up.
#include "game/util/unk_8019C608.h"
#include "game/system/unk_800CB2A0.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/world/unk_8006E550.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/objects/parts/unk_8002A6E8.h"

inline Struct_80007C74::Struct_80007C74() {}

// 0x8019D108
Struct_8019D108::Struct_8019D108()
{
    fn_8019D2CC();
}

// 0x8019D14C
Struct_8019D108::~Struct_8019D108()
{
}

// 0x8019D194
// Its object (0 if none)
Struct_80021F3C* Struct_8019D108::fn_8019D194() const
{
    Struct_80021F3C* o = fn_getObjectCopy(unk8);
    return o != 0 ? o : 0;
}

// 0x8019D1E8
bool Struct_8019D108::fn_8019D1E8()
{
    return fn_getObject(unk8) != 0;
}

// 0x8019D22C
bool Struct_8019D108::fn_8019D22C()
{
    bool b = fn_getObject(unk8) != 0;
    if (b) {
        b = unkD;
    }
    return b;
}

// 0x8019D27C
bool Struct_8019D108::fn_8019D27C()
{
    bool b = fn_getObject(unk8) == 0;
    if (b) {
        b = unkC;
    }
    return b;
}

// 0x8019D2CC
// Forgets everything
void Struct_8019D108::fn_8019D2CC()
{
    unkD = false;
    unkC = false;
    unkE = false;
    unkF = false;
    unk10 = false;
    unk8.unk0 = 0;
    unk4 = 0.0f;
    unk14 = 0.0f;
    unk18 = 0.0f;
    unk1C = 1.0f;
}

// 0x8019D304
// Restarts its time
void Struct_8019D108::fn_8019D304()
{
    unk4 = 0.0f;
}

// 0x8019D310
// Called with an object that's there (on) or has left; false if it already has another
bool Struct_8019D108::fn_8019D310(Struct_80021F3C* o, float dt, bool on)
{
    if (on) {
        if (fn_getObject(unk8) != 0 && unk8.unk0 != o->unk58.unk0) {
            return false;
        }
        if (unk8.unk0 != o->unk58.unk0) {
            fn_8019D2CC();
            unk8 = o->unk58;
            unkD = true;
        } else {
            unkD = false;
            if (unkF) {
                unk4 += dt;
            } else if (unk4 > 0.0f && unk4 < 0.3f) {
                unk4 -= dt;
            }
        }
        return true;
    }
    if (unk8.unk0 == o->unk58.unk0) {
        unkC = true;
        unk8.unk0 = 0;
    } else {
        unkC = false;
    }
    return true;
}

// 0x8019D448
bool Struct_8019D108::fn_8019D448(float t)
{
    bool b = fn_getObject(unk8) != 0;
    if (b) {
        b = unk4 > t;
    }
    return b;
}
