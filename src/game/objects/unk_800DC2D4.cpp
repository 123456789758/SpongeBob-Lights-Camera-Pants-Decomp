// The file name is made up (the original's isn't known).
// The jellyfish's own methods (releasing it, taking the scale out of its matrix and playing its
// animation), then the flying movement part: an object that flies to a target (a point, a waypoint,
// near or in front of something) at its own speed, speeding up and slowing down, turning to face
// where it's going and keeping its up direction, and signalling when it's there or stuck. Then the
// scripts' functions for it (IMoveFly...). The names are made up.
#include "game/objects/unk_800DC2D4.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_800DC068.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/world/unk_800604C0.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_80007C74.h"
#include "engine/math/unk_80093884.h"
#include "engine/math/unk_80096AA4.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/world/unk_8005C3B0.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>

// RenderWare (only the parts used)
extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* m, int combine);
}

inline Struct_80007C74::Struct_80007C74() {}

// m's axes, at right angles, from the at axis and an up direction
static inline void fn_setAxes(RwMatrixTag& m, const Struct_80007C74& at, const Struct_80007C74& up) {
    Struct_80007C74 right(up.y * at.z - up.z * at.y, up.z * at.x - up.x * at.z,
        up.x * at.y - up.y * at.x);
    Struct_80007C74 newUp(at.y * right.z - at.z * right.y, at.z * right.x - at.x * right.z,
        at.x * right.y - at.y * right.x);
    m.right.x = right.x;
    m.right.y = right.y;
    m.right.z = right.z;
    m.up.x = newUp.x;
    m.up.y = newUp.y;
    m.up.z = newUp.z;
    m.at.x = at.x;
    m.at.y = at.y;
    m.at.z = at.z;
}

// Scales m's axes
static inline void fn_scale(RwMatrixTag& m, const Struct_80007C74& s) {
    m.right.x *= s.x;
    m.right.y *= s.x;
    m.right.z *= s.x;
    m.up.x *= s.y;
    m.up.y *= s.y;
    m.up.z *= s.y;
    m.at.x *= s.z;
    m.at.y *= s.z;
    m.at.z *= s.z;
}

// Puts o at m (without the flag the frame's matrix is kept up to date by)
static inline void fn_place(Struct_80021F3C* o, RwMatrixTag& m) {
    m.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// v made a unit vector (or 0), scaled as a whole. Gives how long it was.
static inline float fn_unitize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v = v * (1.0f / len);
    }
    return len;
}

// The angle between two unit vectors
static inline float fn_angle(const Struct_80007C74& a, const Struct_80007C74& b) {
    return acos(fn_clamp(fn_dot(a, b), -1.0f, 1.0f));
}

// 0x800DC2D4
// The jellyfish's own kind of object (the maker puts the flying movement part on it)
Struct_80031DC8* fn_800DC2D4(Struct_80021F3C* o, Struct_80024768* data) {
    // How a flying movement part's data gives its values
    struct Data {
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
        /* 0x28 */ Struct_8003272C unk28;
    };
    Data* d = (Data*)data;
    Struct_800DC534* p = (Struct_800DC534*)fn_800959F4(sizeof(Struct_800DC534), 0);
    new (p) Struct_800DC534;
    p->fn_vt10(o);
    if (d != 0) {
        p->fn_vt8C(d->unk4);
        p->fn_vt94(d->unk8);
        p->fn_vt9C(d->unkC);
        p->fn_vtAC(d->unk10);
        p->unkE0 = 0.017453292f * d->unk14;
        p->unkE4 = d->unk18;
        p->unkE8.x = d->unk1C;
        p->unkE8.y = d->unk20;
        p->unkE8.z = d->unk24;
        fn_normalize(p->unkE8);
        p->fn_vt7C(&d->unk28);
    }
    return p;
}

// 0x800DC534
Struct_800DC534::Struct_800DC534() {
    unkC0.x = unkC0.y = unkC0.z = 0.0f;
    unkCC = 0.0f;
    unkD0 = 0.0f;
    unkD4 = 0.0f;
    unkD8 = 0.0f;
    unkDC = 0.0f;
    unkE0 = 0.0f;
    unkE4 = 1.0f;
    unkE8.x = unkE8.y = unkE8.z = 0.0f;
    unk108.x = unk108.y = unk108.z = 0.0f;
    unkF4 = 5.0f;
}

// 0x800DC5D8
// Frees it
void Struct_800DC534::fn_vt0C() {
    Struct_80031DC8::fn_vt0C();
}

// 0x800DC5F8
// Steps it on: works out how fast it's moving, takes its frame's matrix, turns it towards where
// it's going, speeds it up or slows it down, and moves it
void Struct_800DC534::fn_vt2C(float dt) {
    Struct_80031DC8::fn_vt2C(dt);
    fn_800DDD18(dt);
    unk80 = fn_matrix(Struct_80023F8C::unk4);
    unk50 = unk80.unk0.pos;
    if (unk114) {
        // A push moves it at once
        unk108.x += unk50.x;
        unk108.y += unk50.y;
        unk108.z += unk50.z;
        unk80.unk0.pos.x = unk108.x;
        unk80.unk0.pos.y = unk108.y;
        unk80.unk0.pos.z = unk108.z;
        unk108.x = 0.0f;
        unk108.y = 0.0f;
        unk108.z = 0.0f;
        unk114 = false;
    }
    if ((unk38 & 3) && !(unk3C & 0x200)) {
        fn_800DCB60(dt);
    }
    if (unkE0 != 0.0f) {
        // Turns its up direction towards the one it's to keep
        Struct_80007C74 up(unk80.unk0.up);
        Struct_80007C74 at(unk80.unk0.at);
        fn_normalize(up);
        fn_normalize(at);
        Struct_80007C74 want = fn_normalized(unkE8 - at * fn_dot(at, unkE8));
        fn_800DCC34(up, want, unkE0);
    }
    fn_800DD018(dt);
    if (unkCC > 0.0f) {
        fn_800DD548(dt);
    }
    fn_800DD8EC(dt);
}

// 0x800DCB60
// Turns towards the target
void Struct_800DC534::fn_800DCB60(float dt) {
    Struct_80007C74 at(unk80.unk0.at);
    Struct_80007C74 to;
    if (unk3C & 1) {
        to = unkC0;
    } else {
        to = unkC0 - unk80.unk0.pos;
    }
    if (fn_800DCC34(at, to, unkDC * dt) && (unk3C & 1)) {
        unk38 &= ~2;
        Struct_8006C9A0::fn_8006CA64("DONE");
    }
}

// 0x800DCC34
// Turns its frame from one direction to another, by at most angle (true once it's there)
bool Struct_800DC534::fn_800DCC34(Struct_80007C74 from, Struct_80007C74 to, float angle) {
    fn_normalize(to);
    fn_normalize(from);
    float theta = fn_angle(from, to);
    if (theta > 0.000001f) {
        bool done = false;
        RtQuat q;
        fn_80096F48(&q, reinterpret_cast<RwV3d*>(&from), reinterpret_cast<RwV3d*>(&to));
        float t = angle / theta;
        if (t >= 1.0f || t < 0.0f) {
            t = 1.0f;
            done = true;
        }
        RtQuat identity;
        identity.imag.x = identity.imag.y = identity.imag.z = 0.0f;
        identity.real = 1.0f;
        fn_800973CC(&q, &identity, &q, t);
        Struct_80007C74 pos(unk80.unk0.pos);
        fn_800945B8(&unk80.unk0, &q);
        unk80.unk0.pos.x = pos.x;
        unk80.unk0.pos.y = pos.y;
        unk80.unk0.pos.z = pos.z;
        return done;
    }
    return true;
}

// 0x800DD018
// Speeds up and slows down, and works out when it's there
void Struct_800DC534::fn_800DD018(float dt) {
    if (unk38 & 1) {
        if (unk3C & 8) {
            unkCC = unkD0;
        } else {
            unkCC += unkD4 * dt;
        }
    } else {
        if (unkD8 < 0.0f) {
            unkCC = 0.0f;
        } else {
            unkCC = unkCC - unkD8 * dt;
        }
    }
    if (unkCC < 0.0f) {
        unkCC = 0.0f;
    } else if (unkCC > unkD0) {
        unkCC = unkD0;
    }
    if (unk38 & 1) {
        // How fast it goes with the object's scale (its forward axis' length), and where it's going
        RwMatrixTag* frame = &(Struct_80023F8C::unk4->unk6C->unk10);
        Struct_80007C74 to(0.0f, 0.0f, 0.0f);
        Struct_80007C74 at(frame->at);
        float scale = fn_normalize(at);
        float speed = unkCC * scale;
        to = unkC0 - unk80.unk0.pos;
        float dist = fn_unitize(to);
        if (dist > 1.05f * (dt * speed) + 0.01f) {
            if (!(unk3C & 0x200)) {
                // Slows down to turn in a tight enough circle
                float cosAngle = fn_clamp(fn_dot(at, to), -1.0f, 1.0f);
                float turn = (0.5f * unkE4 * dist) / (float)sin((float)acos(cosAngle));
                if (speed / unkDC > turn) {
                    unkCC = (unkDC * turn) / scale;
                }
            }
            if (unk3C & 2) {
                // Slows down to stop at the target
                if (unkD8 > 0.0f && (0.5f * speed * speed) / unkD8 > dist) {
                    unkCC = sqrtf(2.0f * unkD8 * dist) / scale;
                }
            }
        } else {
            if (unk3C & 4) {
                unkCC = 0.0f;
            }
            unk38 &= ~1;
            Struct_8006C9A0::fn_8006CA64("DONE");
        }
    }
}

// Sets out to v made one unit long
static inline void fn_setNormalized(Struct_80007C74& out, const Struct_80007C74& v) {
    float len = fn_length(v);
    if (len == 0.0f) {
        out.x = out.y = out.z = 0.0f;
    } else {
        Struct_80007C74 unit = v;
        unit *= 1.0f / len;
        out = unit;
    }
}

// 0x800DD548
// Moves it
void Struct_800DC534::fn_800DD548(float dt) {
    Struct_80007C74 pos(unk80.unk0.pos);
    Struct_80007C74 dir = unk80.unk0.at;
    if (unk3C & 0x400) {
        fn_normalize(dir);
    }
    if (unk3C & 0x200) {
        // Straight to the target
        Struct_80007C74 way;
        fn_setNormalized(way, unkC0 - pos);
        dir = way * fn_length(dir);
    }
    dir *= dt * unkCC;
    pos += dir;
    unk80.unk0.pos.x = pos.x;
    unk80.unk0.pos.y = pos.y;
    unk80.unk0.pos.z = pos.z;
}

// 0x800DD8EC
// Turns it upright every so often, and puts it where it is
void Struct_800DC534::fn_800DD8EC(float dt) {
    Struct_80030D80* collision = Struct_80023F8C::unk4->unk2C;
    unkF4 += dt;
    if (unkF4 > 5.0f) {
        unkF4 -= 5.0f;
        // Makes its axes at right angles again, with the scale it had
        Struct_80007C74 scale;
        fn_80094F10(&unk80.unk0, &scale);
        fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&unk80), 0);
        Struct_80007C74 at(unk80.unk0.at);
        Struct_80007C74 up(unk80.unk0.up);
        fn_normalize(at);
        fn_normalize(up);
        fn_setAxes(unk80.unk0, at, up);
        fn_scale(unk80.unk0, scale);
    }
    if (collision != 0) {
        Struct_80007C74 pos(unk80.unk0.pos);
        if (pos.x != unk50.x || pos.y != unk50.y || pos.z != unk50.z) {
            collision->fn_80030BD8(&unk80.unk0, true, false);
        } else {
            fn_place(Struct_80023F8C::unk4, unk80.unk0);
        }
    } else {
        fn_place(Struct_80023F8C::unk4, unk80.unk0);
    }
}

// 0x800DDD18
// Works out how fast it's going: how far its collision object moved (and stops it if it's stuck)
void Struct_800DC534::fn_800DDD18(float dt) {
    unkF8.x = 0.0f;
    unkF8.y = 0.0f;
    unkF8.z = 0.0f;
    if (unk104 > 0.001f) {
        if (unkCC > 0.0f) {
            Struct_80030D80* collision = Struct_80023F8C::unk4->unk2C;
            if (collision != 0) {
                Struct_80009DAC* c = collision->unk14;
                unkF8.x = c->unk18.x;
                unkF8.y = c->unk18.y;
                unkF8.z = c->unk18.z;
                if (unk38 & 1) {
                    float moved = sqrtf(unkF8.x * unkF8.x + unkF8.y * unkF8.y + unkF8.z * unkF8.z);
                    if (moved < 0.000001f) {
                        unk38 = 0;
                        Struct_8006C9A0::fn_8006CA64("STUCK");
                    }
                }
            }
        }
        unkF8.x /= unk104;
        unkF8.y /= unk104;
        unkF8.z /= unk104;
    }
    unk104 = dt;
}

// The scripts' functions for flying

// The object's flying movement part
static inline Struct_800DC534* fn_fly(Struct_80021F3C* o) {
    return static_cast<Struct_800DC534*>(o->unk28);
}

// 0x800DDF08
// IMoveFlySetTarget(point)
int fn_800DDF08(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, target, 0);
        fn_fly(o)->fn_vt84(target);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DDFD4
// IMoveFlySetTargetDirection(direction)
int fn_800DDFD4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, target, 0);
        fn_fly(o)->fn_vt84(target);
        fn_fly(o)->fn_vt68(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE0B8
// IMoveFlySetTargetWaypoint(name)
int fn_800DE0B8(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        if (a_thread->ParamType(0) != GM_STRING) {
            return GM_EXCEPTION;
        }
        gmStringObject* id = (gmStringObject*)GM_OBJECT(a_thread->ParamRef(0));
        Struct_80062440* w = o->unk50->unk5C;
        const char* name = id->GetString();
        if (w != 0) {
            unsigned int i = w->fn_80062820(name);
            if (i != 0xFFFFFFFF) {
                Struct_80062440_Point* p = &o->unk50->unk5C->unk14[i & 0xFFFF];
                Struct_80007C74 target;
                target.x = p->unk0;
                target.y = p->unk4;
                target.z = p->unk8;
                fn_fly(o)->fn_vt84(&target);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE1C0
// IMoveFlySetTargetNear(point, distance = 0): the point the given distance short of point
int fn_800DE1C0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, p, 0);
        float dist = a_thread->ParamFloat(1, 0.0f);
        Struct_80007C74 v(o->unk6C->unk10.pos);
        v -= *p;
        fn_normalize(v);
        v *= dist;
        v += *p;
        fn_fly(o)->fn_vt84(&v);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE4A4
// IMoveFlySetTargetInFront(object, distance = 0): the point the given distance in front of it
int fn_800DE4A4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        float dist = a_thread->ParamFloat(1, 0.0f);
        GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, other, 0);
        const RwMatrixTag* m = &other->unk6C->unk10;
        Struct_80007C74 target(m->pos);
        Struct_80007C74 at(m->at);
        at *= dist;
        target += at;
        fn_fly(o)->fn_vt84(&target);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE62C
// IMoveFlyMoveToTarget(topSpeed = -1): flies to the target (signalling "MOVETOTARGET")
int fn_800DE62C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        fn_fly(o)->fn_vt6C(2);
        fn_fly(o)->fn_vt54(1);
        float speed = a_thread->ParamFloat(0, -1.0f);
        if (speed > 0.0f) {
            fn_fly(o)->fn_vt8C(speed);
        }
        fn_fly(o)->fn_8006CA64("MOVETOTARGET");
        a_thread->PushUser(fn_fly(o)->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE7BC
// IMoveFlyMoveToTargetAndStop(topSpeed = -1): flies to the target and stops there
int fn_800DE7BC(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        fn_fly(o)->fn_vt68(2);
        fn_fly(o)->fn_vt54(1);
        float speed = a_thread->ParamFloat(0, -1.0f);
        if (speed > 0.0f) {
            fn_fly(o)->fn_vt8C(speed);
        }
        fn_fly(o)->fn_8006CA64("MOVETOTARGETANDSTOP");
        a_thread->PushUser(fn_fly(o)->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DE94C
// IMoveFlyTurnToTarget()
int fn_800DE94C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        fn_fly(o)->fn_vt54(2);
        fn_fly(o)->fn_8006CA64("TURNTOTARGET");
        a_thread->PushUser(fn_fly(o)->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DEA3C
// IMoveFlyStopped(): whether it's stopped
int fn_800DEA3C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5) && fn_fly(o)->fn_vt50() == 0) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800DEAF4
// IMoveFlySetUpVector(up)
int fn_800DEAF4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, up, 0);
        Struct_800DC534* p = fn_fly(o);
        p->unkE8 = *up;
        fn_normalize(p->unkE8);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DECF4
// IMoveFlySetTopSpeed(speed)
int fn_800DECF4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        GM_CHECK_FLOAT_PARAM(speed, 0);
        fn_fly(o)->fn_vt8C(speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DEDDC
// IMoveFlySetAccel(accel)
int fn_800DEDDC(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        GM_CHECK_FLOAT_PARAM(accel, 0);
        fn_fly(o)->fn_vt94(accel);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DEEC4
// IMoveFlyStop(now): stops flying (at once if now)
int fn_800DEEC4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        GM_CHECK_INT_PARAM(now, 0);
        fn_fly(o)->fn_vt54(0);
        if (now != 0) {
            fn_fly(o)->fn_vtA4(0.0f);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DEF98
// IMoveFlyTargetIsDirection(on): whether the target is a direction rather than a point
int fn_800DEF98(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        GM_CHECK_INT_PARAM(on, 0);
        if (on != 0) {
            fn_fly(o)->fn_vt68(1);
        } else {
            fn_fly(o)->fn_vt6C(1);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800DF070
// IMoveFlyFaceMovement(on): whether it faces where it's going (or moves straight to the target)
int fn_800DF070(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 5)) {
        GM_CHECK_INT_PARAM(on, 0);
        if (on != 0) {
            fn_fly(o)->fn_vt6C(0x200);
        } else {
            fn_fly(o)->fn_vt68(0x200);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_8039B168[] = {
    {"IMoveFlySetTarget", fn_800DDF08},
    {"IMoveFlySetTargetDirection", fn_800DDFD4},
    {"IMoveFlySetTargetWaypoint", fn_800DE0B8},
    {"IMoveFlySetTargetNear", fn_800DE1C0},
    {"IMoveFlySetTargetInFront", fn_800DE4A4},
    {"IMoveFlyMoveToTarget", fn_800DE62C},
    {"IMoveFlyMoveToTargetAndStop", fn_800DE7BC},
    {"IMoveFlyTurnToTarget", fn_800DE94C},
    {"IMoveFlyStopped", fn_800DEA3C},
    {"IMoveFlySetUpVector", fn_800DEAF4},
    {"IMoveFlySetTopSpeed", fn_800DECF4},
    {"IMoveFlySetAccel", fn_800DEDDC},
    {"IMoveFlyStop", fn_800DEEC4},
    {"IMoveFlyTargetIsDirection", fn_800DEF98},
    {"IMoveFlyFaceMovement", fn_800DF070},
};

// 0x800DF148
// Registers the scripts' functions for flying movement parts
void fn_800DF148(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_8039B168, 15);
}
