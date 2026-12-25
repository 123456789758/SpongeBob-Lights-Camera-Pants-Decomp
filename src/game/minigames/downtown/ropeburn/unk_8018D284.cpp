// Rope Burn: The winch object (type 0x59), whose part is the rope. Also angle helpers (the heading
// of a direction, the turn between two, a vector turned about an axis). The file name and the names
// in it are made up.
// NON-MATCHING: 3 functions
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/minigames/downtown/ropeburn/unk_8019023C.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/system/unk_80020014.h"
#include <math.h>

inline Struct_80007C74::Struct_80007C74()
{
}

// 0x8018D284
// The heading of (x, y), from 0 to 2 pi
float fn_8018D284(float x, float y)
{
    return fmod(6.2831855f + (float)atan2(y, x), 6.2831855f);
}

// 0x8018D2C8
// The turn from the direction (ax, ay) to (bx, by), from -pi to pi
float fn_8018D2C8(float ax, float ay, float bx, float by)
{
    float a = fn_8018D284(ax, ay);
    float d = fn_8018D284(bx, by) - a;
    while (d > 3.1415927f) {
        d -= 6.2831855f;
    }
    while (d < -3.1415927f) {
        d += 6.2831855f;
    }
    return d;
}

// 0x8018D39C
// v turned by angle about the x axis
void fn_8018D39C(Struct_80007C74* out, const Struct_80007C74* v, float angle)
{
    // NON-MATCHING: first draft
    float s = sin(angle);
    float c = cos(angle);
    float x = v->x;
    float y = c * v->y - v->z * s;
    float z = v->y * s + v->z * c;
    out->x = x;
    out->y = y;
    out->z = z;
}

// 0x8018D430
// v turned by angle about the y axis
void fn_8018D430(Struct_80007C74* out, const Struct_80007C74* v, float angle)
{
    // NON-MATCHING: first draft
    float s = sin(angle);
    float c = cos(angle);
    float x = v->z * s + v->x * c;
    float y = v->y;
    float z = v->z * c - v->x * s;
    out->x = x;
    out->y = y;
    out->z = z;
}

// 0x8018D4C4
// v turned by angle about the z axis
void fn_8018D4C4(Struct_80007C74* out, const Struct_80007C74* v, float angle)
{
    // NON-MATCHING: first draft
    float s = sin(angle);
    float c = cos(angle);
    float x = v->x * c - v->y * s;
    float y = v->x * s + c * v->y;
    float z = v->z;
    out->x = x;
    out->y = y;
    out->z = z;
}

// 0x8018D558
Struct_8018D558::Struct_8018D558(const Struct_80026CAC& h) : Struct_80027A14(h, 0)
{
}

// 0x8018D5A0
Struct_8018D558::~Struct_8018D558()
{
}

// 0x8018D608
// Sets the winch up: its rope, and the rope's drawing
bool Struct_8018D558::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_801902A4(this, static_cast<Struct_8018D558_Data*>(data));
    if (unk38 != 0) {
        unk38->unk28 = (void (*)())fn_80190434;
    }
    return true;
}

// 0x8018D66C
bool Struct_8018D558::fn_vt34()
{
    return Struct_80021F3C::fn_vt34();
}

// 0x8018D68C
void Struct_8018D558::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
}
