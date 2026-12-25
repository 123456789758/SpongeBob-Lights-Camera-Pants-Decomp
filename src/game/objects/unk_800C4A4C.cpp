// The file name is made up (the original's isn't known).
// The rope part's helper for the climber on its rope: it moves the climber along the rope with the
// player's stick, swings it, damps the swing, and answers the scripts' questions about it (which
// way it swings, how fast it turns). The names are made up.
// NON-MATCHING: 2 functions
#include "game/objects/unk_800C4A4C.h"
#include "game/objects/unk_800C2C64.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/util/unk_8009C08C.h"
#include "engine/math/unk_8009D3A8.h"
#include <math.h>

// The pair of numbers that say the stick isn't pushed (unk_8009C08C.cpp)

// The limits the swing's angle is kept to
float lbl_804E5760 = -1.5707964f;
float lbl_804E5764 = 1.5707964f;

// The vector's default constructor, which leaves it unset
inline Struct_80007C74::Struct_80007C74() {}

static inline float fn_length(const Struct_80007C74* v) {
    // NON-MATCHING: first draft
    return sqrtf(v->fn_lengthSq());
}

// 0x800C4A4C
Struct_800C4A4C::Struct_800C4A4C(Struct_800C2C64* owner) {
    unk4 = 0.0f;
    unk8 = 0.0f;
    unkC = 0.0f;
    unk10 = lbl_804C0F60;
    unk1C = lbl_804C0F60;
    unk28 = 0.0f;
    unk2C = 0.0f;
    unk30 = 0.0f;
    unk34 = 0.0f;
    unk38 = 0.0f;
    unk3C = 0.0f;
    unk40 = 0.0f;
    unk44 = lbl_804C0F60;
    unk50 = 0.0f;
    unk54 = 0.0f;
    unk58 = false;
    unk5C = 0.0f;
    unk60 = 0.0f;
    unk64 = 0.0f;
    unk0 = owner;
}

// 0x800C4AE8
void Struct_800C4A4C::fn_800C4AE8(float dt) {
    // NON-MATCHING: first draft
    Struct_800C2C64_Object* o = static_cast<Struct_800C2C64_Object*>(unk0->Struct_80023F8C::unk4);
    unk50 = 0.0f;
    unk54 = 0.0f;
    if (!unk58) {
        float stickX = lbl_804E68F0.unk0;
        float stickY = lbl_804E68F0.unk4;
        Struct_80029550* pad = 0;
        if (!o->unk84) {
            pad = lbl_804E675C->fn_vt0C(o->unk80, 4);
        }
        if (pad != 0) {
            int x = pad->fn_80029FFC(4);
            if (x != 0) {
                stickX = x / 127.0f;
            }
            int y = pad->fn_80029FFC(5);
            if (y != 0) {
                stickY = y / 127.0f;
            }
        } else {
            stickX = o->unk88;
            stickY = o->unk8C;
        }
        if (stickX != 0.0f) {
            unk50 = -(0.1f * unk30 * stickX - unk50);
            unk54 = stickX;
        }
        if (stickY != 0.0f) {
            unk34 = unk30;
            unk30 = dt * (unk4 * stickY) + unk30;
            unk30 = fn_clamp(unk30, unk28, unk2C);
        }
        o->unk88 = lbl_804E68F0.unk0;
        o->unk8C = lbl_804E68F0.unk4;
    } else {
        if (unk60 >= unk5C) {
            unk58 = false;
        } else {
            unk30 = dt * (unk64 * (float)cos(1.5707964f * (unk60 / unk5C))) + unk30;
            if (unk30 <= unk28 || unk30 >= unk2C) {
                unk58 = false;
            }
            unk30 = fn_clamp(unk30, unk28, unk2C);
        }
        unk60 += dt;
    }
    Struct_80007C74 swing = fn_800C50FC(true);
    unk40 = unk1C.y * fn_dot(swing, Struct_80007C74(1.0f, 0.0f, 0.0f)) * dt + unk40;
    if (unk40 > 0.0f) {
        unk40 = -(unkC * dt - unk40);
        if (unk40 < 0.0f) {
            unk40 = 0.0f;
        }
    } else if (unk40 < 0.0f) {
        unk40 = unkC * dt + unk40;
        if (unk40 > 0.0f) {
            unk40 = 0.0f;
        }
    }
    float length = unk30;
    Struct_80007C74 hang = fn_800C50FC(false);
    Struct_80007C74 end = unk10 - hang * length;
    Struct_80007C74 moved = end - unk44;
    const Struct_80007C74* step = &moved;
    float dist = fn_length(step);
    unk44 = end;
    if (dist > 0.0f && dt > 0.0f) {
        float f = 1.0f - dist / dt / unk8;
        if (f < 0.0f) {
            f = 1.0f;
        }
        unk40 = unk40 * f;
    }
    unk3C = unk38;
    unk38 = unk40 * dt + unk38;
    unk38 = fn_clamp(unk38, lbl_804E5760, lbl_804E5764);
}

// 0x800C4FEC
void Struct_800C4A4C::fn_800C4FEC(float v) {
    unk4 = v;
}

// 0x800C4FF4
void Struct_800C4A4C::fn_800C4FF4(float v) {
    unk8 = v;
}

// 0x800C4FFC
void Struct_800C4A4C::fn_800C4FFC(float v) {
    unkC = v;
}

// 0x800C5004
void Struct_800C4A4C::fn_800C5004(const Struct_80007C74* v) {
    unk10 = *v;
}

// 0x800C5020
void Struct_800C4A4C::fn_800C5020(const Struct_80007C74* v) {
    unk1C = *v;
}

// 0x800C503C
void Struct_800C4A4C::fn_800C503C(float v) {
    unk28 = v;
    unk34 = unk30 = fn_clamp(unk30, unk28, unk2C);
}

// 0x800C5074
void Struct_800C4A4C::fn_800C5074(float v) {
    unk2C = v;
    unk34 = unk30 = fn_clamp(unk30, unk28, unk2C);
}

// 0x800C50AC
float Struct_800C4A4C::fn_800C50AC() const {
    return unk30;
}

// 0x800C50B4
void Struct_800C4A4C::fn_800C50B4(float v) {
    unk30 = v;
    unk34 = unk30 = fn_clamp(unk30, unk28, unk2C);
}

// 0x800C50EC
float Struct_800C4A4C::fn_800C50EC() const {
    return unk30 - unk34;
}

// 0x800C50FC
Struct_80007C74 Struct_800C4A4C::fn_800C50FC(bool lateral) const {
    // NON-MATCHING: first draft
    Struct_80007C74 dir = lbl_804C0F60;
    if (unk30 > 0.001f) {
        float x = unk30 * -(float)sin(unk38);
        float y = unk30 * -(float)cos(unk38);
        if (lateral) {
            x += unk50 * -(float)sin(1.507f + unk38);
            y += unk50 * -(float)cos(1.507f + unk38);
        }
        Struct_80007C74 v(x, y, 0.0f);
        v = v * -1.0f;
        float len = fn_length(&v);
        if (len == 0.0f) {
            dir = Struct_80007C74(0.0f, 0.0f, 0.0f);
        } else {
            dir = v * (1.0f / len);
        }
    }
    return dir;
}

// 0x800C5320
float Struct_800C4A4C::fn_800C5320() const {
    return unk54;
}

// 0x800C5328
void Struct_800C4A4C::fn_800C5328(float duration, float speed) {
    unk58 = true;
    unk5C = duration;
    unk60 = 0.0f;
    unk64 = speed;
}

// 0x800C5344
bool Struct_800C4A4C::fn_800C5344() const {
    return unk58;
}

// 0x800C534C
int Struct_800C4A4C::fn_800C534C() const {
    if (unk38 > unk3C) {
        return 1;
    }
    if (unk38 < unk3C) {
        return -1;
    }
    return 0;
}

// 0x800C5378
float Struct_800C4A4C::fn_800C5378() const {
    return unk38;
}

// 0x800C5380
void Struct_800C4A4C::fn_800C5380(float v) {
    unk40 = v;
}
