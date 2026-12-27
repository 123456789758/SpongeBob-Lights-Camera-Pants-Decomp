// Goo-ladiators: The pinball riders' computer player: it keeps the table's middle and size, and
// each step chooses a state (get away from the edge, go around what's in the way, chase another
// rider and throw goo at it, fetch an item, or wander), steers its rider towards where it wants to
// go, turning a little on the way, and says when to throw goo and when to charge. The file name and
// the names in it are made up.
#include "game/minigames/boatingschool/gooladiators/unk_8016D018.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014AAD8.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DBDC.h"
#include "game/minigames/boatingschool/gooladiators/unk_801506B8.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016B468.h"
#include "game/minigames/boatingschool/gooladiators/unk_8015C524.h"
#include "game/util/unk_8018CA60.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/util/unk_8019B028.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/math/unk_8009D3A8.h"
#include <math.h>
#include <stdlib.h>

// How much further than the box it keeps from items

// The table's size, the limits of the turns and the delays between throws, and how good a player
// can be
#pragma explicit_zero_data on
float lbl_804E5A38 = 5.5f;
float lbl_804E5A3C = 1.0f;
float lbl_804E5A40 = 1.5707964f;
float lbl_804E5A44 = 1.0f;
float lbl_804E5A48 = -6.2831855f;
float lbl_804E5A4C = 0.2f;
float lbl_804E5A50 = 0.8f;
float lbl_804E5A54 = 0.0f;
float lbl_804E5A58 = 1.0f;
#pragma explicit_zero_data off
// The furthest through its second kind of turn it goes, and the fastest its facing turns
static const float lbl_804E9044 = 0.7f;
static const float lbl_804E90E4 = 6.2831855f;

// The middle of the table
Struct_80007C74 lbl_804C3188(0.0f, 0.0f, 0.0f);

// The vector's default constructor, which leaves it unset
inline Struct_80007C74::Struct_80007C74() {}

static inline void fn_scale(Struct_80007C74* v, float s) {
    v->x *= s;
    v->y *= s;
    v->z *= s;
}

// Makes v length 1 (or leaves it 0)
static inline void fn_normalize(Struct_80007C74* v) {
    float len = sqrtf(v->fn_lengthSq());
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        fn_scale(v, 1.0f / len);
    }
}

// v at length 1
static inline Struct_80007C74 fn_normalized(Struct_80007C74 v) {
    fn_normalize(&v);
    return v;
}

// The smaller one
static inline float fn_min(const float& a, const float& b) {
    if (a < b) {
        return a;
    }
    return b;
}

// The direction along the floor at angle
static inline Struct_80007C74 fn_heading(float angle) {
    return Struct_80007C74((float)cos(angle), 0.0f, (float)sin(angle));
}

// The angle a turned by d, between -pi and pi
static inline float fn_wrap(float a, float d) {
    a += d;
    while (a > 3.1415927f) {
        a -= 6.2831855f;
    }
    while (a < -3.1415927f) {
        a += 6.2831855f;
    }
    return a;
}

// The object h is a handle of (0 if it's gone)
static inline Struct_80021F3C* fn_objectOf(Struct_80026CAC h) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return o;
    }
    return 0;
}

// 0x8016D018
// Nothing chosen yet
Struct_8016D018::Struct_8016D018() {
    unk0 = -100.0f;
    unk4 = -1;
    unk8 = true;
}

// 0x8016D034
// A player that hasn't started, facing up, with no target
Struct_8016D034::Struct_8016D034() {
    unk50 = -100.0f;
    unk4 = kStateNone;
    unk8 = false;
    unk9 = false;
    unkA = 0;
    unk28 = 0.0f;
    unk2C.x = 0.0f;
    unk2C.y = 0.0f;
    unk2C.z = 0.0f;
    unk38.unk0 = 0;
    unk3C.unk0 = 0;
    unk4C = 0.0f;
    unk94.unk0 = 0;
    unk18 = 0;
    unk58 = 0.0f;
    unk5C.unk0 = 0;
    unk1C.x = 0.0f;
    unk1C.y = 1.0f;
    unk1C.z = 0.0f;
    fn_8016D15C();
    unk44 = 0.0f;
    unk48 = 0.0f;
    unk40 = 0.0f;
    unk74 = 0.0f;
    unk78 = 0.0f;
    unk80 = 0;
    unk7C = 0.0f;
}

// 0x8016D12C
// Takes the table's middle and size from its data
void fn_8016D12C(Struct_8014DA88_Data* data) {
    if (data == 0) {
        return;
    }
    lbl_804C3188.x = data->unk88.x;
    lbl_804C3188.y = data->unk88.y;
    lbl_804C3188.z = data->unk88.z;
    lbl_804E5A38 = data->unk94;
}

// 0x8016D15C
// Stops the turn it's doing
void Struct_8016D034::fn_8016D15C() {
    unk60 = 0.0f;
    unk64 = 0.0f;
    unk68 = 0.0f;
    unk6C = 0.0f;
    unk70 = 0;
}

// Turns for duration, by angle from where it faces (inlined everywhere, its name is ours)
void Struct_8016D034::fn_startTurn(float duration, float angle, int kind) {
    Struct_80021F3C* o = fn_80171970();
    unk60 = fn_8018D284(o->unk6C->unk10.at.x, o->unk6C->unk10.at.z);
    unk64 = 0.0f;
    unk68 = duration;
    unk6C = angle;
    unk70 = kind;
}

// Does its turn while it's wandering (inlined where it's used, its name is ours)
void Struct_8016D034::fn_turnStep(float dt) {
    if (unk4 == kStateWander && unk70 != 0) {
        unk64 += dt;
        float t = unk64 / unk68;
        t = lbl_804E5A3C < t ? lbl_804E5A3C : t;
        if (unk70 == 2 && t < 0.7f) {
            t = fn_min(lbl_804E9044, 3.0f * t);
        }
        Struct_80007C74 dir = fn_heading(unk6C * t + unk60);
        float speed = 0.6f;
        if (unk70 == 2 && t >= 0.3f) {
            speed = 0.8f;
        }
        const Struct_80007C74& v = dir * speed * fn_801719C4();
        fn_80170234(&v);
        fn_801703EC(dt, &dir);
        if (unk64 >= unk68) {
            if (unk70 == 2) {
                float duration = fn_randRange(0.35f, 0.7f);
                fn_startTurn(duration, 0.0f, 3);
            } else {
                unk70 = 0;
            }
        }
    }
}

// 0x8016D17C
// Where the rider object o will be in t, if it keeps its speed and slows down (k says how much of
// how far it can go counts)
Struct_80007C74 fn_8016D17C(Struct_80021F3C* o, float t, float k) {
    if (o == 0) {
        return lbl_804C0F60;
    }
    Struct_80007C74 pos(o->unk6C->unk10.pos);
    Struct_801506B8* rider = fn_8014DE5C(o);
    const Struct_80007C74& speed = rider->unk654;
    if (fn_length(speed) <= 0.000001f || t <= 0.000001f) {
        return pos;
    }
    Struct_80007C74 step(speed.x * t, speed.y * t, speed.z * t);
    float stop = k * (t * rider->fn_80158B94());
    stop += rider->fn_80158B80(t);
    Struct_80007C74 back = fn_normalized(-speed);
    if (stop < fn_length(step)) {
        pos += step;
        pos += back * stop;
    }
    return pos;
}

// 0x8016D618
// Where the object it's a part of will be in t
Struct_80007C74 Struct_8016D034::fn_8016D618(float t, float k) {
    return fn_8016D17C(fn_80171970(), t, k);
}

// 0x8016D674
// Starts it wandering
void Struct_8016D034::fn_8016D674() {
    fn_8016D698(kStateWander);
}

// 0x8016D698
// Changes its state, and sets up what the new one needs
void Struct_8016D034::fn_8016D698(int state) {
    if (unk4 != state) {
        Struct_8016D034_State old = unk4;
        unk78 = 0.0f;
        unk4 = static_cast<Struct_8016D034_State>(state);
        switch (old) {
        case kStateWander:
            fn_8016D15C();
            break;
        }
        switch (state) {
        case kStateWander:
            unk38.unk0 = 0;
            break;
        case kStateChase:
            unk54 = 0.0f;
            unk28 = 0.0f;
            fn_8016D75C();
            break;
        case kStateAvoid:
            unk7C = 0.0f;
            unk80 = 0;
            break;
        }
        unk50 = unk74;
    }
}

// 0x8016D75C
// Sometimes (one time in five or so) sets the first of its flags
void Struct_8016D034::fn_8016D75C() {
    if (fn_80172004(0.2f)) {
        unkA |= 1;
    }
}

// 0x8016D7A0
// Gives it a target to remember (if there's one)
void Struct_8016D034::fn_8016D7A0(const Struct_80026CAC* target) {
    if (target != 0) {
        unk3C = *target;
    }
}

// 0x8016D7B4
// Steps it on by dt: once it's had time to react, it chooses its state, acts on it and does its
// turn if it's wandering
void Struct_8016D034::fn_8016D7B4(float dt) {
    unk74 += dt;
    unk78 += dt;
    if (unk74 <= fn_80171AFC()->unk28) {
        return;
    }
    unk8 = false;
    unk9 = false;
    unkC.x = 0.0f;
    unkC.y = 0.0f;
    unkC.z = 0.0f;
    if (unk40 >= 0.0f) {
        unk40 -= dt;
    }
    if (unk44 >= 0.0f) {
        unk44 -= dt;
    }
    if (unk58 >= 0.0f) {
        unk58 -= dt;
    }
    fn_8016E1D4();
    fn_80170DC4(dt);
    fn_80170678();
    switch (unk4) {
    case kStateWander:
        fn_8016F540(dt);
        break;
    case kStateEscape:
        fn_8016F2E4(dt);
        break;
    case kStateAvoid:
        fn_8016EFCC(dt);
        break;
    case kStateChase:
        fn_8016E688(dt);
        break;
    case kStateFetch:
        fn_80171518(dt);
        break;
    }
    fn_801715C4(dt);
    fn_turnStep(dt);
}

// 0x8016DB24
// Whether it has to get away from the edge: it's about to go over, or it's chasing its target and
// what's beyond it isn't worth it
bool Struct_8016D034::fn_8016DB24() {
    bool result = false;
    Struct_80007C74 ahead = fn_8016D618(0.5f, 0.15f);
    float dist = fn_801717E0(&ahead);
    float edge = lbl_804E5A38 - fn_80171DE0();
    if (unk4 == kStateEscape) {
        edge -= 0.5f;
    }
    if (dist >= edge) {
        result = true;
    } else if (fn_80171910()) {
        Struct_80007C74 further = fn_8016D618(0.8f, 0.2f);
        if (fn_801717E0(&further) >= edge) {
            result = true;
        }
    }
    if (result && unk4 == kStateChase) {
        Struct_80021F3C* target = fn_8016E478();
        if (!fn_8014DE5C(target)->fn_80151FBC()) {
            Struct_80007C74 pos(target->unk6C->unk10.pos);
            Struct_80007C74 to = pos - fn_80171A30();
            if (fn_8016ECBC(fn_80171AA0(), &to, 1000.0f, 1.5f * fn_8017194C()->fn_80151EA4())) {
                result = false;
            } else {
                const Struct_80007C74& at = fn_80171A30();
                float x, y, z;
                z = lbl_804C3188.z - at.z;
                y = lbl_804C3188.y - at.y;
                x = lbl_804C3188.x - at.x;
                Struct_80007C74 toMiddle(x, y, z);
                float dot = fn_dot(*fn_80171AA0(), toMiddle);
                float cosine = dot / fn_length(*fn_80171AA0()) / fn_length(toMiddle);
                if (fn_length(*fn_80171AA0()) <= 0.1f || cosine >= 0.3f) {
                    result = false;
                }
            }
        }
    }
    return result;
}

// How far apart a and b are along the floor, squared
static inline float fn_floorDistSq(const RwV3d& a, const Struct_80007C74& b) {
    float dx = a.x - b.x;
    float dz = a.z - b.z;
    return dx * dx + dz * dz;
}

// 0x8016E08C
// Whether something on the table is in its way (it remembers what)
bool Struct_8016D034::fn_8016E08C() {
    fn_80171970();
    Struct_8014AAD8* table = fn_801718EC();
    for (unsigned int i = 0; i < table->unk40.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(table->unk40.unk0[i]);
        float reach = 0.5f + (fn_8019B5D4(o) + fn_80171DE0());
        if (unk4 == kStateAvoid) {
            reach += 0.5f;
        }
        Struct_80007C74 p = fn_8016D618(0.5f, 0.15f);
        if (fn_floorDistSq(o->unk6C->unk10.pos, p) <= reach * reach) {
            unk84 = o->unk58;
            return true;
        }
    }
    unk84.unk0 = 0;
    return false;
}

// v's length along the floor
static inline float fn_flatLength(const Struct_80007C74& v) {
    return sqrtf(v.x * v.x + v.z * v.z);
}

// Gives which way o faces, as a unit vector
static inline void fn_getFacing(Struct_80021F3C* o, Struct_80007C74* face) {
    *face = fn_facing(o);
    fn_normalize(face);
}

// 0x8016E1D4
// Chooses its state
void Struct_8016D034::fn_8016E1D4() {
    if (fn_8016DB24()) {
        fn_8016D698(kStateEscape);
    } else if (fn_8016E08C()) {
        fn_8016D698(kStateAvoid);
    } else if (fn_80170214()) {
        if (unk38.unk0 != 0 && fn_80171440(unk38)) {
            fn_8016D698(kStateChase);
        } else {
            if (fn_state() == kStateEscape && unk78 <= 0.5f) {
                return;
            }
            fn_8016D698(kStateWander);
        }
    }
}

// 0x8016E3D8
// Whether its target is within margin of the edge
bool Struct_8016D034::fn_8016E3D8(float margin) {
    Struct_80021F3C* target = fn_8016E478();
    if (target == 0) {
        return false;
    }
    Struct_80007C74 p = fn_8016D17C(target, 0.1f, 0.0f);
    return fn_801717E0(&p) >= lbl_804E5A38 - margin;
}

// 0x8016E478
// Its target's object (0 if it's gone)
Struct_80021F3C* Struct_8016D034::fn_8016E478() const {
    return fn_objectOf(unk38);
}

// 0x8016E4CC
// Thinks again about its target: forgets it if it's gone or has been chased long enough, and
// remembers it if it's near the edge
void Struct_8016D034::fn_8016E4CC() {
    unk4C = 0.0f;
    Struct_80021F3C* target = fn_8016E478();
    if (target != 0) {
        Struct_801506B8* rider = fn_8014DE5C(target);
        if (rider->unk710 - rider->unk714 > 3.0f) {
            unk50 = unk74;
        }
    }
    if (unk3C.unk0 == unk38.unk0) {
        unk3C.unk0 = 0;
    }
    if (fn_80172028(fn_8016E3D8(1.0f), 0.0f)) {
        unk3C = unk38;
    } else {
        bool there = false;
        if (target != 0 && fn_8014DE64(target)) {
            there = true;
        }
        if (unk54 >= fn_80171B58() || !there) {
            fn_8016D698(kStateWander);
        }
    }
    unkA = 0;
    if (unk4 == kStateChase) {
        fn_8016D75C();
    }
}

// 0x8016E688
// The state of chasing its target: it aims at it, and throws its goo when the target is ahead
void Struct_8016D034::fn_8016E688(float dt) {
    Struct_80021F3C* target = fn_8016E478();
    Struct_8015C524* goo = fn_8017194C()->fn_80152E80();
    if (target == 0 || goo == 0) {
        fn_8016D698(kStateWander);
        return;
    }
    if (!goo->fn_8015C73C()) {
        if (!fn_8014DE64(target)) {
            fn_8016D698(kStateWander);
        } else {
            if (unk54 <= fn_lerp(0.5f, 0.0f, fn_80171E3C())) {
                return;
            }
            Struct_80007C74 pos = fn_80171A30();
            fn_801707BC(target);
            fn_8016FFF8(6.2831855f, 1.0f);
            Struct_80007C74 to = unk2C - pos;
            if (fn_length(*fn_80171AA0()) < 0.1f) {
                fn_801703EC(dt, &to);
            }
            float width = 1.1f * goo->fn_8015C884();
            Struct_80021F3C* o = fn_80171970();
            Struct_80007C74 at;
            fn_getFacing(o, &at);
            float range = fn_801714B8();
            bool fire = fn_8016ECBC(&at, &to, range, width);
            float reach = 1.25f * range;
            if (fn_flatLength(to) <= reach && fn_80171FD4(0.0f)) {
                fire = true;
            }
            if (unk78 > 3.0f && unk74 - unk50 > 3.0f && fn_80171BE0()) {
                unk50 = unk74;
            } else if (fn_80172028(fire, 0.1f)) {
                unk8 = true;
            }
        }
    }
}

// Puts (x, y, z) in out
static inline void fn_set(Struct_80007C74& out, float x, float y, float z) {
    out.x = x;
    out.y = y;
    out.z = z;
}

// Copies v to out
static inline void fn_copy(Struct_80007C74& out, Struct_80007C74 v) {
    fn_set(out, v.x, v.y, v.z);
}

// 0x8016ECBC
// Whether something at `to` from it is ahead along dir, within maxDist and width of the line
bool Struct_8016D034::fn_8016ECBC(const Struct_80007C74* dir, const Struct_80007C74* to, float maxDist, float width) {
    Struct_80007C74 pos;
    fn_copy(pos, fn_80171A30());
    Struct_80007C74 end(pos.x + to->x, pos.y + to->y, pos.z + to->z);
    if (fn_dot(*to, *dir) >= 0.0f) {
        if (fn_length(*to) <= maxDist) {
            Struct_80007C74 side(-dir->z, 0.0f, dir->x);
            fn_normalize(&side);
            Struct_8000DCDC plane(side, pos);
            if (fabsf(plane.fn_distance(end)) <= width) {
                return true;
            }
        }
    }
    return false;
}

// 0x8016EFCC
// The state of going around what's in the way: it keeps going one way around it for a while
void Struct_8016D034::fn_8016EFCC(float dt) {
    Struct_80021F3C* o = fn_getObject(unk84);
    if (o != 0) {
        unk7C += dt;
        if (unk7C >= 1.3f) {
            unk80 = 0;
            unk7C = 0.0f;
        }
        Struct_80007C74 pos = fn_80171A30();
        const RwV3d& at = o->unk6C->unk10.pos;
        Struct_80007C74 away(at.x - pos.x, 0.0f, at.z - pos.z);
        Struct_80007C74 tangent = -away;
        tangent = Struct_80007C74(-tangent.z, 0.0f, tangent.x);
        if (unk80 == 0) {
            if (fn_dot(*fn_80171AA0(), tangent) < 0.0f) {
                unk80 = 2;
            } else {
                unk80 = 1;
            }
        }
        if (unk80 == 2) {
            tangent.x = -tangent.x;
            tangent.y = -tangent.y;
            tangent.z = -tangent.z;
        }
        fn_normalize(&tangent);
        const Struct_80007C74& v = tangent * fn_801719C4();
        fn_80170234(&v);
        fn_801703EC(dt, &tangent);
    }
}

// 0x8016F2E4
// The state of getting away from the edge: it goes for the middle, and charges if it's still going
// over
void Struct_8016D034::fn_8016F2E4(float dt) {
    Struct_80007C74 dir = lbl_804C3188 - fn_80171A30();
    fn_normalize(&dir);
    const Struct_80007C74& v = dir * fn_801719C4();
    fn_80170234(&v);
    fn_801703EC(dt, &dir);
    Struct_80007C74 p = fn_8016D618(0.5f, 0.8f);
    if (fn_801717E0(&p) >= lbl_804E5A38 && fn_80172004(0.0f)) {
        unk9 = true;
    }
}

// Puts a - b in out
static inline void fn_setDifference(Struct_80007C74& out, const Struct_80007C74& a,
                                    const Struct_80007C74& b) {
    fn_set(out, a.x - b.x, a.y - b.y, a.z - b.z);
}

// 0x8016F540
// The state of wandering: it turns away from the edge when it's heading for it, and otherwise
// turns a random way every so often
void Struct_8016D034::fn_8016F540(float dt) {
    Struct_80021F3C* o = fn_80171970();
    Struct_80007C74 at = fn_normalized(fn_facing(o));
    o = fn_80171970();
    Struct_80007C74 pos(o->unk6C->unk10.pos);
    Struct_80007C74 out;
    fn_setDifference(out, pos, lbl_804C3188);
    float cosine = fn_dot(at, out) / fn_length(at) / fn_length(out);
    if (unk70 != 2) {
        bool near = false;
        Struct_80007C74 p = fn_8016D618(0.55f, -0.45f);
        float d = fn_801717E0(&p);
        if (d >= lbl_804E5A38 - fn_80171DE0() && cosine >= -0.2f) {
            near = true;
        }
        if (near) {
            if (fn_length(*fn_80171AA0()) > 0.5f) {
                Struct_80007C74 perp(-at.z, 0.0f, at.x);
                float turn = 2.0420351f;
                float duration = 0.35f;
                if (fn_length(*fn_80171AA0()) >= 5.0f) {
                    turn = 2.8274333f;
                    duration = fn_randRange(0.3f, 0.5f);
                }
                if (cosine <= 0.6f) {
                    if (fn_length(out) > lbl_804E5A38 / 2.0f) {
                        turn = lbl_804E5A40 < turn ? lbl_804E5A40 : turn;
                    }
                }
                float side = fn_dot(perp, out) / fn_length(out);
                if (fabsf(side) <= 0.35f && labs(unk18) > 3) {
                    side = unk18 < 0 ? 1.0f : -1.0f;
                    unk18 = 0;
                }
                if (side <= 0.0f) {
                    unk18--;
                    fn_startTurn(duration, turn, 2);
                } else {
                    unk18++;
                    fn_startTurn(duration, -turn, 2);
                }
            }
        }
    }
    if (unk70 == 0) {
        float turn = fn_randRange(-0.3f * 3.1415927f, 0.3f * 3.1415927f);
        if ((turn >= 0.0f && unk6C >= 0.0f) || (turn <= 0.0f && unk6C <= 0.0f)) {
            turn = -turn;
        }
        float duration = fn_randRange(0.7f, 1.4f);
        fn_startTurn(duration, turn, 1);
    }
}

// How fast something moving at v goes
static inline float fn_speedOf(Struct_80007C74 v) {
    return fn_length(v);
}

// 0x8016FFF8
// Goes to the point it's set (rate isn't used)
void Struct_8016D034::fn_8016FFF8(float rate, float dt) {
    Struct_80007C74 pos = fn_80171A30();
    Struct_80007C74 dir = unk2C - pos;
    fn_normalize(&dir);
    float speed = fn_speedOf(*fn_80171AA0());
    const Struct_80007C74& v = dir * fn_801719C4();
    fn_80170234(&v);
    fn_801703EC(dt, &dir);
}

// 0x80170214
// Whether it's getting away from the edge or going around something
bool Struct_8016D034::fn_80170214() {
    return unk4 == kStateEscape || unk4 == kStateAvoid;
}

// 0x80170234
// Sets where it wants to go: slowed down if it's been pushed, and pausing now and then (the worse
// the player, the more often and the longer)
void Struct_8016D034::fn_80170234(const Struct_80007C74* v) {
    unkC = *v;
    if (fn_80171910()) {
        fn_scale(&unkC, fn_lerp(0.15f, 1.0f, fn_80171E3C()));
    } else if (unk70 != 2 && !fn_80170214()) {
        if (unk44 > 0.0f) {
            float t = (unk48 - unk44) / 0.5f;
            t = lbl_804E5A44 < t ? lbl_804E5A44 : t;
            fn_scale(&unkC, 1.0f - t);
        } else if (unk40 <= 0.0f) {
            float longest = fn_lerp(fn_80171AFC()->unk1C, 0.0f, fn_80171E3C());
            if (longest > 0.0f) {
                unk44 = fn_randRange(0.0f, longest);
                unk48 = unk44;
            }
            unk40 = fn_80171AFC()->unk20;
        }
    }
}

// 0x801703EC
// Turns it towards dir, at most a whole turn a second
void Struct_8016D034::fn_801703EC(float dt, const Struct_80007C74* dir) {
    if (dt <= 0.000001f || sqrtf(unk1C.x * unk1C.x + unk1C.z * unk1C.z) <= 0.000001f) {
        unk1C = *dir;
        return;
    }
    float current = fn_8018D284(unk1C.x, unk1C.z);
    float wanted = fn_8018D284(dir->x, dir->z);
    float rate = fn_wrap(wanted, -current) / dt;
    if (fabsf(rate) >= 6.2831855f) {
        rate = fn_clamp(rate, lbl_804E5A48, lbl_804E90E4);
        float turn = rate * dt;
        float angle = fn_wrap(current, turn);
        unk1C = Struct_80007C74((float)cos(angle), 0.0f, (float)sin(angle));
    } else {
        unk1C = *dir;
    }
}

// 0x80170678
// While wandering, looks for an item near by to fetch
void Struct_8016D034::fn_80170678() {
    if (unk4 == kStateWander) {
        Struct_8016CFF8_Box* box;
        Struct_80021F3C* item =
            fn_801718EC()->fn_8014BB7C(&fn_80171A30());
        if (item != 0) {
            if (item->unk2C != 0 && item->unk2C->unk14 != 0) {
                fn_8017194C();
                float margin = lbl_804E5978;
                box =
                    reinterpret_cast<Struct_8016CFF8_Box*>(fn_80171970()->unk2C->unk14);
                if (fn_801717E0(&box->unk30) >= lbl_804E5A38) {
                    return;
                }
                if (box->unk30.y - box->unk3C.y >= 0.3f + margin) {
                    return;
                }
            }
            fn_801707BC(item);
            unk38 = item->unk58;
            fn_8016D698(kStateFetch);
        }
    }
}

// 0x801707BC
// Aims at o: a rider where it'll be (and a bit to one side if the player isn't the best), anything
// else where it is
void Struct_8016D034::fn_801707BC(Struct_80021F3C* o) {
    if (o == 0) {
        return;
    }
    if (o->fn_vt44() == 0x48) {
        Struct_80007C74 pos(o->unk6C->unk10.pos);
        Struct_80021F3C* self = fn_80171970();
        Struct_80007C74 to = pos - Struct_80007C74(self->unk6C->unk10.pos);
        float dist = fn_length(to);
        float range = fn_min(dist, fn_801714B8());
        float lead;
        if (fn_8017194C() != 0 && fn_8017194C()->fn_80152E80() != 0) {
            lead = fn_8017194C()->fn_80152E80()->fn_8015C7C8(range);
        } else {
            lead = 0.0f;
        }
        Struct_80007C74 aim = fn_8016D17C(o, fn_lerp(0.0f, lead, fn_80171E3C()), -0.8f);
        if (unk28 == 0.0f && fn_80171E3C() < 1.0f) {
            float most = fn_80171AFC()->unk24;
            unk28 = fn_randRange(-most, most);
            if (unk28 == 0.0f) {
                unk28 = 0.01f;
            }
        }
        float off = unk28 * (1.0f - fn_80171E3C());
        Struct_80007C74 side(-to.z, 0.0f, to.x);
        fn_normalize(&side);
        side *= off;
        const Struct_80007C74& target = aim + side;
        fn_80170C5C(&target);
    } else {
        Struct_80007C74 p;
        if (o->unk2C != 0 && o->unk2C->unk14 != 0) {
            p = reinterpret_cast<Struct_8016CFF8_Box*>(o->unk2C->unk14)->unk30;
        } else {
            const RwV3d& at = o->unk6C->unk10.pos;
            p.x = at.x;
            p.y = at.y;
            p.z = at.z;
        }
        fn_80170C5C(&p);
    }
}

// 0x80170C5C
// Sets the point it goes to (on the floor)
void Struct_8016D034::fn_80170C5C(const Struct_80007C74* p) {
    unk2C.x = p->x;
    unk2C.z = p->z;
}

// 0x80170C70
// How long it waits between throws: from the object's script's numbers, shorter the better the
// player (f isn't used)
float Struct_8016D034::fn_80170C70(float f) {
    float min = fn_80171970()->unk24->fn_8004766C("m_minFireDelay", lbl_804E5A4C);
    float max = fn_80171970()->unk24->fn_8004766C("m_maxFireDelay", lbl_804E5A50);
    return fn_lerp(max, min, fn_80171E3C());
}

// 0x80170D08
// Whether a player in table other than self is after h
bool fn_80170D08(const Struct_8014AAD8* table, Struct_80026CAC h, Struct_8016D034* self) {
    if (h.unk0 == 0 || table == 0) {
        return false;
    }
    for (unsigned int i = 0; i < table->unk28.unk4; i++) {
        Struct_80021F3C* o = table->fn_8014AFB8(i);
        if (o != 0 && fn_8014DE5C(o) != 0) {
            Struct_8016D034* player = fn_8014DE5C(o)->unk700;
            if (player != 0 && player != self && player->unk38.unk0 == h.unk0) {
                return true;
            }
        }
    }
    return false;
}

// The same for player's own table, given its rider's part
static inline bool fn_claimed(Struct_8016D034* player, Struct_80026CAC h) {
    if (player->fn_8017194C() != 0) {
        const Struct_8014AAD8* table = player->fn_8017194C()->fn_80150D20();
        return fn_80170D08(table, h, player);
    }
    return false;
}

// The rider whose goo is about to hit player (0 if there's none)
static inline Struct_80021F3C* fn_threat(Struct_8016D034* player) {
    Struct_80007C74 pos = player->fn_80171A30();
    for (unsigned int i = 0; i < player->fn_801718EC()->unk28.unk4; i++) {
        Struct_8016B468* goo =
            reinterpret_cast<Struct_8016B468*>(player->fn_801718EC()->fn_8014B014(i));
        if (goo != 0 && goo->fn_8016B780()) {
            Struct_80021F3C* rider = player->fn_80171970();
            if (goo->unk20C.unk0 != rider->unk58.unk0) {
                Struct_80021F3C* thrower = fn_objectOf(goo->unk20C);
                if (thrower != 0 && fn_8014DE64(thrower)) {
                    Struct_800059D4 from;
                    Struct_800059D4 step;
                    goo->fn_8016BEB0(&from, &step);
                    float d = fn_8018CD24(from.x, from.z, from.x + step.x, from.z + step.z, pos.x,
                                          pos.z);
                    if (d < 2.5f * goo->unk218 + fn_8014DE5C(thrower)->fn_80151EA4()) {
                        return fn_objectOf(goo->unk20C);
                    }
                }
            }
        }
    }
    return 0;
}

// 0x80170DC4
// Every so often, looks for a new target: the rider whose goo is about to hit it, the one it
// remembers, or the nearest (or farthest) one
void Struct_8016D034::fn_80170DC4(float dt) {
    unk4C += dt;
    unk54 += dt;
    if (unk4 == kStateWander || unk4 == kStateFetch) {
        Struct_80021F3C* remembered = fn_objectOf(unk3C);
        if (remembered != 0 && !fn_8014DE64(remembered)) {
            unk3C.unk0 = 0;
        }
        if (fn_claimed(this, unk3C)) {
            unk3C.unk0 = 0;
        }
        bool found = false;
        Struct_80021F3C* item = 0;
        Struct_80021F3C* threat = 0;
        if (fn_80172028(true, 0.1f)) {
            threat = fn_threat(this);
        }
        if (threat != 0) {
            item = threat;
            if (unk3C.unk0 == 0) {
                unk3C = threat->unk58;
            }
            found = true;
        }
        Struct_80007C74 here = fn_80171A30();
        Struct_80007C74 from = here;
        if (item == 0 && unk3C.unk0 != 0 && fn_80171440(unk3C)) {
            if ((item = fn_objectOf(unk3C)) != 0) {
                found = true;
            }
        }
        if (item == 0) {
            bool nearest = fn_80172004(0.0f);
            item = fn_801718EC()->fn_8014BC34(&from, fn_80171940(), !nearest);
            if (item == 0) {
                return;
            }
        }
        if (!found) {
            if (unk4C >= fn_80171CFC()) {
                found = true;
            } else {
                Struct_80007C74 there(item->unk6C->unk10.pos);
                float range = fn_min(fn_80171D58(), 2.0f * fn_801714B8());
                const Struct_80007C74& between = there - from;
                const Struct_80007C74* d = &between;
                if (fn_length(*d) <= range) {
                    found = true;
                }
            }
        }
        if (found && item != 0) {
            unk38 = item->unk58;
            fn_8016D698(kStateChase);
        }
    }
}

// 0x80171440
// Whether the object h is one it can go after
bool Struct_8016D034::fn_80171440(Struct_80026CAC h) {
    Struct_80021F3C* o = fn_objectOf(h);
    if (o != 0) {
        return fn_8014DE64(o);
    }
    return false;
}

// 0x801714B8
// How far its goo reaches (1 if it has none)
float Struct_8016D034::fn_801714B8() {
    if (fn_8017194C() != 0 && fn_8017194C()->fn_80152E80() != 0) {
        return fn_8017194C()->fn_80152E80()->fn_8015C840();
    }
    return 1.0f;
}

// 0x80171518
// The state of fetching an item: goes to it until it's gone
void Struct_8016D034::fn_80171518(float dt) {
    if (fn_getObject(unk38) == 0) {
        fn_8016D698(kStateWander);
    } else {
        fn_8016FFF8(6.2831855f, 1.0f);
    }
}

// 0x801715C4
// Decides whether to charge: now and then when it's been pushed and is going fast; it goes on
// charging while it's not heading for the middle
void Struct_8016D034::fn_801715C4(float dt) {
    Struct_80007C74* speed = fn_80171AA0();
    if (fn_80171ED0(0, dt, 0.35f, 3.4028235e38f, 0.0f) && fn_80171910()) {
        if (fn_length(*speed) > 10.0f) {
            unk9 = true;
        }
    }
    if (unk9) {
        Struct_80021F3C* o = fn_80171970();
        const RwV3d& at = o->unk6C->unk10.pos;
        Struct_80007C74 toMiddle(lbl_804C3188.x - at.x, lbl_804C3188.y - at.y, lbl_804C3188.z - at.z);
        if (speed->fn_lengthSq() < 0.000001f || fn_dot(toMiddle, *speed) > 0.0f) {
            unk9 = false;
        }
    }
}

// 0x801717E0
// How far p is from the middle of the table (on the floor)
float Struct_8016D034::fn_801717E0(const Struct_80007C74* p) {
    float dz = lbl_804C3188.z - p->z;
    float dx = lbl_804C3188.x - p->x;
    return sqrtf(dx * dx + dz * dz);
}

// 0x801718EC
// The table's part
Struct_8014AAD8* Struct_8016D034::fn_801718EC() const {
    return fn_8017194C()->fn_80150D20();
}

// 0x80171910
// Whether something's pushed the rider
bool Struct_8016D034::fn_80171910() {
    return fn_8017194C()->unk684.unk1C != 0;
}

// 0x80171940
// The handle of its object
Struct_80026CAC Struct_8016D034::fn_80171940() {
    return unk94;
}

// 0x8017194C
// Its rider's part
Struct_801506B8* Struct_8016D034::fn_8017194C() const {
    return reinterpret_cast<Struct_801506B8*>(fn_80171970()->unk34);
}

// 0x80171970
// Its object
Struct_80021F3C* Struct_8016D034::fn_80171970() const {
    return fn_objectOf(unk94);
}

// 0x801719C4
// How fast its rider can go
float Struct_8016D034::fn_801719C4() {
    return fn_8017194C()->fn_80158B94();
}

// 0x80171A30
// Where it is, on the floor
Struct_80007C74 Struct_8016D034::fn_80171A30() const {
    Struct_80021F3C* o = fn_80171970();
    return Struct_80007C74(o->unk6C->unk10.pos.x, 0.0f, o->unk6C->unk10.pos.z);
}

// 0x80171AA0
// Its speed
Struct_80007C74* Struct_8016D034::fn_80171AA0() const {
    return &fn_8017194C()->unk654;
}

// 0x80171AFC
// Its numbers
Struct_801506B8_Skill* Struct_8016D034::fn_80171AFC() const {
    return &fn_8017194C()->unk5E8;
}

// 0x80171B58
// How long it charges at its target
float Struct_8016D034::fn_80171B58() {
    return fn_lerp(0.0f, fn_80171AFC()->unk18, fn_80171E3C());
}

// 0x80171BE0
// Whether, while it's chasing, another rider is after it and can be gone after (which it then
// does)
bool Struct_8016D034::fn_80171BE0() {
    if (unk4 != kStateChase) {
        return false;
    }
    Struct_8014AAD8* table = fn_801718EC();
    for (unsigned int i = 0; i < table->unk28.unk4; i++) {
        Struct_80021F3C* o = table->fn_8014AFB8(i);
        Struct_8016D034* player = fn_8014DE5C(o)->unk700;
        if (player != 0 && player != this && player->unk38.unk0 == unk94.unk0 && fn_8014DE64(o)) {
            unk38 = o->unk58;
            return true;
        }
    }
    return false;
}

// 0x80171CFC
// How long it waits before it goes for an item
float Struct_8016D034::fn_80171CFC() const {
    return fn_80171AFC()->unkC;
}

// 0x80171D58
// How far it looks for an item
float Struct_8016D034::fn_80171D58() {
    return fn_lerp(0.5f, fn_80171AFC()->unk10, fn_80171E3C());
}

// 0x80171DE0
// How far it keeps from the edge
float Struct_8016D034::fn_80171DE0() const {
    return fn_80171AFC()->unk8;
}

// 0x80171E3C
// How good it is (0 to 1)
float Struct_8016D034::fn_80171E3C() {
    return fn_clamp(fn_8017194C()->fn_80153BD4(), lbl_804E5A54, lbl_804E5A58);
}

// 0x80171ED0
// The i'th choice it makes once each period (true for the rest of timeout after the last time it
// was; dt isn't used)
bool Struct_8016D034::fn_80171ED0(int i, float dt, float period, float timeout, float chance) {
    float phase = fmod(unk74, 2.0f * period);
    int half;
    if (phase < period) {
        half = 0;
    } else {
        half = 1;
    }
    if (unk88[i].unk4 != half) {
        unk88[i].unk4 = half;
        unk88[i].unk8 = fn_80172028(true, chance);
    }
    if (unk88[i].unk8) {
        unk88[i].unk0 = unk74;
    } else if (unk74 - unk88[i].unk0 > timeout) {
        unk88[i].unk8 = true;
    }
    return unk88[i].unk8;
}

// 0x80171FD4
// Whether it fails a roll
bool Struct_8016D034::fn_80171FD4(float chance) {
    return !fn_80172028(true, chance);
}

// 0x80172004
// Whether it passes a roll
bool Struct_8016D034::fn_80172004(float chance) {
    return fn_80172028(true, chance);
}

// 0x80172028
// want, unless it's true and a roll beats how good it is (which counts as at least chance)
bool Struct_8016D034::fn_80172028(bool want, float chance) {
    if (want) {
        float roll = fn_randRange(0.0f, 1.0f);
        float skill = fn_80171E3C();
        if (chance > skill) {
            skill = chance;
        }
        if (roll > skill) {
            return !want;
        }
    }
    return want;
}

// 0x8017215C
// Sets whose player it is
void Struct_8016D034::fn_8017215C(const Struct_80026CAC* owner) {
    unk94 = *owner;
}
