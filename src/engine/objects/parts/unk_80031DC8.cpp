// The file name is made up (the original's isn't known).
// The movement parts' base: making and releasing one, its jitter (a random shake of the object's
// model, fading in and out), and the scripts' movement functions (IMoveType and the jitter ones).
// The names are made up.
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/parts/unk_80031170.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>
#include <stdlib.h>

// The scripts' type for objects
extern gmType lbl_804E6800;

inline Struct_80007C74::Struct_80007C74() {}

// The movement parts' base

// 0x80031DC8
Struct_80031DC8::Struct_80031DC8() : Struct_8002CE84(0, 4, 0) {
    unk38 = 0;
    unk3C = 0;
    unk7C = true;
    unk7D = true;
    unk5C.x = unk5C.y = unk5C.z = 0.0f;
    unk68.imag.x = unk68.imag.y = unk68.imag.z = 0.0f;
    unk68.real = 1.0f;
    unk78 = 0;
    unk50.x = unk50.y = unk50.z = 0.0f;
}

// 0x80031EA8
void Struct_80031DC8::fn_vt0C() {
    if (unk78 != 0) {
        fn_80095A24(unk78);
    }
    this->~Struct_80031DC8();
    fn_80095A24(this);
}

// 0x80031F00
void Struct_80031DC8::fn_vt2C(float dt) {
    fn_8003256C(this, dt);
}

// The limits of a jitter's fade in, fade out, interval and smoothing
#pragma explicit_zero_data on
float lbl_804E54B0 = 0.0f;
float lbl_804E54B4 = 0.0f;
float lbl_804E54B8 = 0.0f;
float lbl_804E54BC = 0.0f;
#pragma explicit_zero_data off
float lbl_804E54C0 = 1.0f;

// Sets how long a jitter fades in, runs and fades out, how often it picks an offset, and its
// smoothing, and starts it (this name and the next one are made up too: both were inlined
// everywhere, so the original has no copies of their own)
void fn_setTimes(Struct_80031F20* j, float fadeIn, float time, float fadeOut, float interval,
                 float smooth) {
    float fi = lbl_804E54B0 > fadeIn ? lbl_804E54B0 : fadeIn;
    float fo = lbl_804E54B4 > fadeOut ? lbl_804E54B4 : fadeOut;
    // No fade in if it's running already
    j->unk4 = j->unk0 >= 0.0f ? 0.0f : fi;
    j->unk8 = fo;
    j->unkC = time < 0.0f ? -1.0f : fo + (fi + time);
    j->unk0 = 0.0f;
    float every = interval > lbl_804E54B8 ? interval : lbl_804E54B8;
    j->unk14 = every;
    j->unk10 = every;
    j->unk18 = interval > 0.1f ? fn_clamp(smooth, lbl_804E54BC, lbl_804E54C0) : 0.0f;
}

// Sets how far a jitter shakes on each axis
void fn_setSize(Struct_80031F20* j, const Struct_80007C74* amp) {
    // The steps fit the largest axis in a byte
    int axis = amp->fn_80009D00();
    unsigned int n = 100.0f * fabsf((*amp)[axis]);
    unsigned char bits = 0;
    while (n >>= 1) {
        bits++;
    }
    j->unk1F = bits + 1;
    float s = 100.0f / (float)(1 << j->unk1F);
    j->unk1C = s * (255.0f * fabsf(amp->x));
    j->unk1D = s * (255.0f * fabsf(amp->y));
    j->unk1E = s * (255.0f * fabsf(amp->z));
    j->unk20.z = 0.0f;
    j->unk20.y = 0.0f;
    j->unk20.x = 0.0f;
}

// A random offset no further than amp on each axis, scaled
static inline void fn_randOffset(RwV3d* out, const Struct_80007C74& amp, float scale) {
    out->x = scale * fn_randRange(-amp.x, amp.x);
    out->y = scale * fn_randRange(-amp.y, amp.y);
    out->z = scale * fn_randRange(-amp.z, amp.z);
}

// 0x80031F20
bool fn_80031F20(Struct_80031F20* j, float dt) {
    if (!(j->unk0 >= 0.0f)) {
        return false;
    }
    j->unk0 += dt;
    float t = j->unk0;
    if (j->unkC >= 0.0f && t >= j->unkC) {
        j->unk0 = -1.0f;
        return false;
    }
    if (j->unk14 >= 0.01f) {
        // Picks again only every unk14
        j->unk10 += dt;
        if (j->unk10 < j->unk14) {
            return true;
        }
        j->unk10 = 0.0f;
        j->unk2C.x = j->unk20.x;
        j->unk2C.y = j->unk20.y;
        j->unk2C.z = j->unk20.z;
        t += j->unk14;
    }
    // How far it's faded in (t is turned into it)
    if (t <= j->unk4) {
        t = t / j->unk4;
    } else if (j->unkC < 0.0f) {
        t = 1.0f;
    } else if (t > j->unkC) {
        j->unk14 += j->unkC - t;
        t = 0.0f;
    } else if (t > j->unkC - j->unk8) {
        t = (j->unkC - t) / j->unk8;
    } else {
        t = 1.0f;
    }
    // A new offset, not too near the last one
    Struct_80007C74 amp(j->unk1C, j->unk1D, j->unk1E);
    amp *= (float)(1 << j->unk1F) / 25500.0f;
    float minDistSq = t * (t * (0.36f * amp.fn_lengthSq()));
    do {
        fn_randOffset(&j->unk20, amp, t);
    } while (Struct_80007C74(j->unk2C.x - j->unk20.x, j->unk2C.y - j->unk20.y,
                             j->unk2C.z - j->unk20.z).fn_lengthSq() < minDistSq);
    return true;
}

// 0x80032290
void fn_80032290(Struct_80031DC8* m, float fadeIn, float time, float fadeOut, float interval,
                 float smooth, const Struct_80007C74* amp) {
    if (m->unk78 == 0) {
        void* mem = fn_800959F4(sizeof(Struct_80031F20), 0);
        m->unk78 = (Struct_80031F20*)mem;
        new (m->unk78) Struct_80031F20;
    }
    Struct_80031F20* j = m->unk78;
    fn_setTimes(j, fadeIn, time, fadeOut, interval, smooth);
    fn_setSize(j, amp);
    fn_80031F20(j, 0.0f);
}

// 0x8003256C
void fn_8003256C(Struct_80031DC8* m, float dt) {
    if (m->unk78 == 0) {
        return;
    }
    Struct_80007C74 offset;
    if (fn_80031F20(m->unk78, dt)) {
        Struct_80031F20* j = m->unk78;
        if (j->unk0 >= 0.0f) {
            if (j->unk14 >= 0.01f) {
                // Eased from the last offset to the new one
                float t;
                float smooth = j->unk18;
                t = j->unk10 / j->unk14;
                if (smooth > 0.001f) {
                    float c = cos(3.1415927f * t);
                    t = smooth * ((0.5f - 0.5f * c) - t) + t;
                }
                offset.x = t * (j->unk20.x - j->unk2C.x) + j->unk2C.x;
                offset.y = t * (j->unk20.y - j->unk2C.y) + j->unk2C.y;
                offset.z = t * (j->unk20.z - j->unk2C.z) + j->unk2C.z;
            } else {
                offset.x = j->unk20.x;
                offset.y = j->unk20.y;
                offset.z = j->unk20.z;
            }
        } else {
            offset.x = offset.y = offset.z = 0.0f;
        }
    } else {
        offset.x = offset.y = offset.z = 0.0f;
        m->fn_8006CA64("JITTER");
        fn_80095A24(m->unk78);
        m->unk78 = 0;
    }
    Struct_80042090* model = m->Struct_80023F8C::unk4->unk38;
    if (model != 0 && (model->fn_vt40() == 1 || model->fn_vt40() == 2)) {
        static_cast<Struct_8011B778*>(model)->fn_8011BCC4(&offset);
    }
}

// 0x8003272C
void Struct_80031DC8::fn_vt7C(Struct_8003272C* x) {
    Struct_8002CE84::unk1C = 0;
    if (x->unk4 <= 1) {
        unk20 = 0;
    } else {
        unk20 = 1;
        Struct_8002CE84::unk1C = x->unk4 - 1;
    }
    unk24 = 1 << x->unk0;
    if (x->unk8) {
        unk24 |= 8;
    }
}

// 0x80032788
bool fn_80032788(Struct_80021F3C* o, int kind) {
    if (o != 0 && o->unk28 != 0) {
        if (kind != 0) {
            return o->unk28->fn_vt4C() == kind;
        }
        return true;
    }
    return false;
}

// 0x800327F8
// IMoveType(): the kind of the object's movement part (0 if none)
int fn_800327F8(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_80031DC8* m = o->unk28;
        if (m != 0) {
            a_thread->PushInt(m->fn_vt4C());
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800328D0
// IMoveJitter(amp, fadeIn = 0, time = -1, fadeOut = 0, interval = 0, smooth = 0): shakes the
// object's model, and returns the part (it signals "JITTER" when done)
int fn_800328D0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && o->unk28 != 0 && o->unk38 != 0) {
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, amp, 0);
        fn_80032290(o->unk28, a_thread->ParamFloat(1, 0.0f), a_thread->ParamFloat(2, -1.0f),
                    a_thread->ParamFloat(3, 0.0f), a_thread->ParamFloat(4, 0.0f),
                    a_thread->ParamFloat(5, 0.0f), amp);
        a_thread->PushUser(o->unk28->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80032B68
// IMoveSetJitter(fadeIn, amp, interval = 0, smooth = 0): shakes the object's model until stopped
int fn_80032B68(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && o->unk28 != 0 && o->unk38 != 0) {
        GM_CHECK_NUM_PARAMS(2);
        float fadeIn = a_thread->ParamFloat(0, 0.0f);
        Struct_80007C74 amp(0.0f, 0.0f, 0.0f);
        if (GM_NUM_PARAMS > 1) {
            GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 1);
            amp = *v;
        }
        float interval = a_thread->ParamFloat(2, 0.0f);
        float smooth = a_thread->ParamFloat(3, 0.0f);
        fn_80032290(o->unk28, fadeIn, -1.0f, 0.0f, interval, smooth, &amp);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80032D8C
// IMoveStopJitter(fadeOut): stops the shaking (fading out), and returns the part
int fn_80032D8C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && o->unk28 != 0) {
        GM_CHECK_NUM_PARAMS(1);
        float fadeOut = a_thread->ParamFloat(0, 0.0f);
        Struct_80031DC8* m = o->unk28;
        Struct_80031F20* j = m->unk78;
        if (j != 0 && j->unk0 >= 0.0f) {
            j->unkC = j->unk0 + fadeOut;
            j->unk8 = fadeOut;
        }
        a_thread->PushUser(o->unk28->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_80393800[] = {
    {"IMoveType", fn_800327F8},
    {"IMoveJitter", fn_800328D0},
    {"IMoveSetJitter", fn_80032B68},
    {"IMoveStopJitter", fn_80032D8C},
};

// 0x80032EE0
void fn_80032EE0(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393800, 4);
}
