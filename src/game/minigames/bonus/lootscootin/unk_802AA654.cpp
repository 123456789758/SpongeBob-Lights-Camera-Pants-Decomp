// Loot Scootin': The computer player: it steers a carrier to pick up ingots and take them back to
// the chest, balancing the stack, giving way to the other carriers and dodging the claw and what's
// thrown. The file name and the names in it are made up.
#include "game/minigames/bonus/lootscootin/unk_802AA654.h"
#include "engine/math/unk_80007C74.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/math/unk_8009D3A8.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "game/minigames/bonus/lootscootin/unk_80263950.h"
#include "game/minigames/bonus/lootscootin/unk_802695B0.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/bonus/lootscootin/unk_8028B908.h"
#include "game/minigames/bonus/lootscootin/unk_8028BA9C.h"
#include "game/minigames/bonus/lootscootin/unk_802938FC.h"
#include "game/minigames/bonus/lootscootin/unk_8028FAF4.h"
#include "game/ui/unk_801E47AC.h"
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/jail/breakinout/unk_8021F854.h"
#include "game/minigames/jail/breakinout/unk_802384A8.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "gmThread.h"
#include "gmUserObject.h"
#include "engine/physics/unk_800122D4.h"

float lbl_804E62B8 = -33.333332f;
float lbl_804E62BC = -18.0f;
float lbl_804E62C0 = 0.2f;
float lbl_804E62C4 = 1.0f;
float lbl_804E62C8 = 0.3f;
float lbl_804E62CC = 1.0f;
float lbl_804E62D0 = 0.5f;
unsigned int lbl_804E62D4 = 1;
#pragma explicit_zero_data on
float lbl_804E62D8 = 0.0f;
float lbl_804E62DC = 1.0f;
#pragma explicit_zero_data off

// The most the lean and the input go the other way
static const float lbl_804EAFD4 = 33.333332f;
static const float lbl_804EAFD8 = 18.0f;

// The default constructor of the engine's vector, used before the classes that hold one
inline Struct_80007C74::Struct_80007C74() {}

// The handle's object, which is a carrier
static inline Struct_802695B0* fn_carrierOf(const Struct_80026CAC& h) {
    Struct_80026CAC handle(h);
    Struct_802695B0* o = static_cast<Struct_802695B0*>(fn_getObject(handle));
    if (o != 0) {
        return o;
    }
    return 0;
}

// Keeps a value between two others
static inline float fn_between(const float& v, const float& low, const float& high) {
    if (v < low) {
        return low;
    }
    if (v > high) {
        return high;
    }
    return v;
}

// The handle's object
static inline Struct_80021F3C* fn_objectOf(const Struct_80026CAC& h) {
    Struct_80026CAC handle = h;
    return handle.fn_get();
}

// The value t of the way from a to b
static inline float fn_mix(float a, float b, float t) {
    return t * (b - a) + a;
}

// A script variable's user object
static inline gmUserObject* fn_userOf(const gmVariable& v) {
    return static_cast<gmUserObject*>(GM_OBJECT(v.m_value.m_ref));
}

// A vector from o's script (def if it hasn't one)
static inline Struct_80007C74 fn_scriptVector(const Struct_80021F3C* o, const char* key,
                                              const Struct_80007C74& def) {
    gmVariable v = o->unk24->unk18.Get(lbl_804E6770, key);
    if (v.m_type == GM_VECTOR3) {
        gmUserObject* u = fn_userOf(v);
        if (u->m_userType == GM_VECTOR3 && u->m_user != 0) {
            return *static_cast<Struct_80007C74*>(u->m_user);
        }
    }
    return def;
}

// What holds the things o carries
static inline Struct_800331EC* fn_holderOf(const Struct_80021F3C* o) {
    return static_cast<Struct_800331EC*>(o->unk28);
}

// Where p's carrier is
static inline const Struct_80007C74& fn_carrierPos(const Struct_802AA670* p) {
    return fn_posOf(p->fn_802AA9A4());
}

// Turns v by angle about the up axis
static inline void fn_turn(Struct_80007C74* v, float angle) {
    Struct_80007C74 side;
    fn_8018D430(&side, v, angle);
    *v = side;
}

// 0x802AA654
Struct_802AA654::Struct_802AA654() {
    unk0 = -100.0f;
    unk4 = -1;
    unk8 = true;
}

// 0x802AA670
Struct_802AA670::Struct_802AA670() : unk34(0), unk6C(false) {
    unk28 = 0.0f;
    unk2C = 0.0f;
    unk30 = false;
    unk31 = false;
    unkD8 = 0.0f;
    unk78 = 0;
    unkD0 = false;
    unk5C = 0.0f;
    unk1C = 0.0f;
    unk20 = -100.0f;
    unk14 = -100.0f;
    unk18 = 0.0f;
    unk70 = 0;
    unk4 = 0;
    unk8 = 0;
    unk24 = 0.0f;
    unkC = -100.0f;
    unk10 = -100.0f;
    unk50 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk38 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk44.x = 0.0f;
    unk44.y = 0.0f;
    unk44.z = 0.0f;
    unkA0 = 0.0f;
    unkA4 = 0.0f;
    unkA8 = 0.0f;
    for (int i = 0; i < 8; i++) {
        unkAC[i] = 0.0f;
    }
    unkCC = 0;
}

// 0x802AA78C
Struct_802AA670::~Struct_802AA670() {
}

// 0x802AA7FC
// Takes the list of the other carriers, and starts
void Struct_802AA670::fn_802AA7FC() {
    fn_802ADCE0(1);
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    unsigned int count = world->unk18C.unk4;
    unkDC.fn_resize(count);
    memcpy(unkDC.unk0, world->unk18C.unk0, unkDC.unk4 * sizeof(Struct_80026CAC));
    unkDC.fn_remove(fn_802AA9A4()->unk58);
}

// 0x802AA90C
// Waits out its delay, then decides, and turns towards where it wants to go
void Struct_802AA670::fn_802AA90C(float dt) {
    if (unkD8 > 0.0f) {
        if (fn_802AA9F8()->unk39C != 1) {
            unkD8 -= dt;
        }
    } else {
        unk1C += dt;
        unk74 = 0;
        fn_802AACF4(dt);
        fn_8019BE64(&unk44, &unk38, 10.0f * dt);
    }
}

// 0x802AA9A4
// The carrier
Struct_80021F3C* Struct_802AA670::fn_802AA9A4() const {
    Struct_80021F3C* o = fn_objectOf(unkD4);
    return o != 0 ? o : 0;
}

// 0x802AA9F8
// The carrier's mode part
Struct_80263950* Struct_802AA670::fn_802AA9F8() const {
    Struct_80021F3C* o = fn_802AA9A4();
    return static_cast<Struct_80263950*>(o->unk34);
}

// 0x802AAA50
float Struct_802AA670::fn_802AAA50() const {
    return unk5C;
}

// 0x802AAA58
const Struct_80007C74* Struct_802AA670::fn_802AAA58() const {
    if (unk44.fn_lengthSq() < 0.01f) {
        return &lbl_804C0F60;
    }
    return &unk44;
}

// 0x802AAA98
// Whether it steers around walls
bool Struct_802AA670::fn_802AAA98() const {
    if (unkD0) {
        return false;
    }
    return !fn_802AACD4();
}

// How near another carrier counts as bumping into it
static inline float fn_reach(const Struct_80263950* carrier) {
    return carrier->unk310.unk10 + carrier->unk310.unk14;
}

// 0x802AAAD8
// Bumped into another carrier: the one that gave way longer ago goes first
void Struct_802AA670::fn_802AAAD8() {
    if (!fn_802AACD4()) {
        Struct_80263950* carrier =
            static_cast<Struct_802695B0*>(fn_802AA9A4())->fn_80269728();
        float range = fn_reach(carrier);
        Struct_80007C74 pos = *fn_802AC01C();
        Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
        for (int i = 0; i < world->unk18C.unk4; i++) {
            Struct_802695B0* o = fn_carrierOf(world->unk18C[i]);
            if (o != 0 && o->fn_80269728() != 0 && o->fn_80269728()->unk6F0 != 0) {
                Struct_802AA670* other = o->fn_80269728()->unk6F0;
                if (other != this && !other->fn_802AACD4() &&
                    fn_8019B578(&other->unkD4, &pos) < range * range) {
                    float time = other->fn_802AACB8();
                    if (fn_802AACB8() > time) {
                        fn_802AACC8(other);
                    } else {
                        other->fn_802AACC8(this);
                    }
                }
            }
        }
    }
}

// 0x802AACB8
// How long since it gave way
float Struct_802AA670::fn_802AACB8() const {
    return unk1C - unk20;
}

// 0x802AACC8
// Gives way
void Struct_802AA670::fn_802AACC8(Struct_802AA670* other) {
    unk20 = unk1C;
}

// 0x802AACD4
// Whether it has just given way
bool Struct_802AA670::fn_802AACD4() const {
    return unk1C - unk20 < 1.0f;
}

// 0x802AACF4
// Decides where to go
void Struct_802AA670::fn_802AACF4(float dt) {
    fn_802AB994();
    fn_802AC078(dt);
    if (!fn_isZero(unk50)) {
        unk38 = unk50;
        if (fn_802AA9F8()->unk39C == 2) {
            fn_802ADCE0(2);
        }
    } else {
        switch (unk4) {
        case 2:
            fn_802ABA28(dt);
            break;
        case 1:
            fn_802ABB28(dt);
            break;
        }
    }
    unk30 = fn_802AAF3C(dt);
    unk31 = unk30 && fn_isZero(unk38);
    if (unk31 && unk2C <= 0.0f) {
        unk2C = fn_randRange(0.0f, 0.3f);
    }
    if (unk28 < 1.0f && fn_isZero(unk50)) {
        unk5C = fn_mix(0.0f, unk5C, unk28);
    }
    unk24 += dt;
}

// The lean of the pole's carrier
static inline float fn_leanOf(const Struct_802AA670* p) {
    return p->fn_802AA9F8()->unk650.unk8;
}
// Whether v has a length
static inline bool fn_hasLength(const Struct_80007C74& v) {
    return fn_length(v) > 0.0f;
}
// Gives v a length
static inline void fn_setLength(Struct_80007C74& v, float length) {
    fn_normalize(v);
    v *= length;
}
// The body of o
static inline Struct_80009DAC* fn_bodyOf(const Struct_80021F3C* o) {
    return o->unk2C->unk14;
}

// The average of the lean's last eight speeds. The helper was inlined everywhere, its name is ours
static float fn_averageRate(const Struct_802AA670* o) {
    return o->unkA4 / 8.0f;
}

// 0x802AAF3C
// Moves to keep the stack of ingots up; true if it's balancing
bool Struct_802AA670::fn_802AAF3C(float dt) {
    if (!fn_802ADF70(2, dt, 1.0f, fn_mix(0.2f, 0.0f, fn_802ADEDC()), 0.2f)) {
        return false;
    }
    float oldX = unk38.x;
    float oldZ = unk38.z;
    float turn = fn_leanOf(this);
    float rate = (turn - unkA0) / dt;
    unkA0 = turn;
    if (unkCC == 0) {
        unkA4 = unkA8;
        unkA8 = 0.0f;
    }
    unkCC = (unkCC + 1) % 8;
    unkA4 -= unkAC[unkCC];
    unkA4 += rate;
    unkA8 += rate;
    unkAC[unkCC] = rate;
    float lean = fn_between(180.0f * fn_averageRate(this) / 3.1415927f, lbl_804E62B8, lbl_804EAFD4);
    unk5C = fn_hasLength(unk38) ? 1.0f : 0.0f;
    Struct_80263950* carrier = fn_802AA9F8();
    if (carrier->unk650.unk4 <= 1 || carrier->fn_80268140()) {
        unk28 = 1.0f;
        return false;
    }
    float angle = 180.0f * carrier->unk650.unk8 / 3.1415927f;
    if (unk31 && unk8 != 2) {
        bool settle;
        if (fabsf(angle) > 4.0f) {
            settle = true;
        } else {
            unk2C -= dt;
            settle = unk2C > 0.0f;
            if (!settle) {
                unk28 = 0.0f;
            }
        }
        if (settle) {
            unk38 = Struct_80007C74(0.0f, 0.0f, 0.0f);
            return true;
        }
    }
    unk31 = false;
    angle += 0.15f * lean;
    float limit = unk30 ? 25.0f : 30.0f;
    if (fabsf(angle) >= limit) {
        unk38 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        return true;
    }
    if (unk28 < 1.0f && fn_mix(dt, 0.0f, 0.1f * fabsf(angle)) > 0.0f) {
        unk28 += dt;
    }
    angle -= 180.0f *
             (fn_8018D284(-carrier->unk650.unk10.x, -carrier->unk650.unk10.y) - 1.5707964f) /
             3.1415927f;
    if (fabsf(angle) >= limit) {
        unk38 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        return true;
    }
    float input = -fn_between(18.0f * unk38.x, lbl_804E62BC, lbl_804EAFD8);
    float diff = angle - input;
    if (fabsf(diff) < 8.5f) {
        if (fn_isZero(unk50) && fabsf(unk38.x) > fabsf(unk38.z)) {
            if (fabsf(input) > 5.0f) {
                unk5C = 0.5f;
            } else {
                unk5C = fn_between(1.0f - fabsf(diff) / 8.5f, lbl_804E62C0, lbl_804E62C4);
            }
        }
        return false;
    }
    float range = unk30 ? 20.0f : 25.0f;
    if (unk8 == 2 && fabsf(diff) < range) {
        return false;
    }
    float most = unk30 ? 20.0f : 25.0f;
    unk5C = fn_between(fabsf(diff) / most, lbl_804E62C8, lbl_804E62CC);
    unk38.z *= 1.0f - unk5C;
    if (diff < 0.0f) {
        unk38.x = -unk5C;
    } else {
        unk38.x = unk5C;
    }
    fn_setLength(unk38, 3.0f);
    if (fabsf(angle) > 5.0f) {
        Struct_80009DAC* body = fn_bodyOf(fn_802AA9A4());
        Struct_8001ED98* collision = fn_802AA9A4()->unk50->unk58;
        Struct_80007C74 side(-0.5f, 0.0f, 0.0f);
        if (angle < 0.0f) {
            side = -side;
        }
        Struct_80007C74 to = *body->fn_center() + side;
        Struct_8000A870 hit;
        if (collision->fn_800153B4(body->fn_center(), &to, body->fn_extent(), &hit, 0x100, 0)) {
            if (fabsf(angle) > 15.0f) {
                unk38 = Struct_80007C74(0.0f, 0.0f, 0.0f);
                return true;
            }
            unk38.x = 0.0f;
            unk38.y = 0.0f;
            unk38.z = oldZ;
            return false;
        }
    }
    if (fabsf(input) > 5.0f && fn_802ADEDC() > 0.9f) {
        if (input > 0.0f && diff < 0.0f) {
            unk38.x = 3.0f;
            unk38.y = 0.0f;
            unk38.z = 0.0f;
            unk5C = 1.0f;
            return false;
        }
        if (input < 0.0f && diff > 0.0f) {
            unk38.x = -3.0f;
            unk38.y = 0.0f;
            unk38.z = 0.0f;
            unk5C = 1.0f;
            return false;
        }
    } else if (fabsf(oldX) > fabsf(0.5f * oldZ) && fabsf(oldZ) < 2.0f && unk38.x * oldX < 0.0f) {
        unk38 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        return true;
    }
    return false;
}

// 0x802AB994
// Starts on ingots or the chest
void Struct_802AA670::fn_802AB994() {
    if (unk4 == 0) {
        if (fn_802AA9F8()->unk650.unk4 > 0) {
            fn_802ADCE0(2);
        } else {
            fn_802ADCE0(1);
        }
    }
}

// 0x802ABA28
// Takes the ingots back to the chest
void Struct_802AA670::fn_802ABA28(float dt) {
    if (fn_802AA9F8()->unk650.unk4 <= 0) {
        fn_802ADCE0(1);
        return;
    }
    if (fn_802AA9F8()->fn_80267D58()) {
        unk38 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        fn_802AC00C();
        return;
    }
    fn_802ABDA0();
}

// 0x802ABB28
// Collects ingots
void Struct_802AA670::fn_802ABB28(float dt) {
    Struct_80263950* carrier = fn_802AA9F8();
    if (carrier->unk718.unk1C - carrier->unk650.unk4 == 0) {
        fn_802ADCE0(2);
        return;
    }
    if (fn_802AA9F8()->unk650.unk4 >= unk78) {
        fn_802ADCE0(2);
        return;
    }
    if (unk6C && fn_802AD794()) {
        unk38 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        if (fn_802ADE98(true, 0.2f)) {
            fn_802ABFF4();
        }
    } else {
        bool look = true;
        if (unk10 - unk1C > 0.0f) {
            look = false;
        } else if (!fn_802ADF70(1, dt, 0.83000004f, 0.83000004f, 0.2f)) {
            look = false;
        }
        if (look) {
            unk10 = 0.33f + unk1C + fn_randRange(0.0f, 0.05f);
            if (unk6C && fn_802ADBF8(&unk60, 1.3f)) {
                unk6C = false;
            }
            if (!unk6C) {
                Struct_80007C74 place = fn_802AD7F0();
                unk60 = place;
                unk6C = true;
            }
        }
        if (unk6C) {
            fn_802ABE8C(&unk60);
        }
    }
}

// 0x802ABDA0
// Heads for the chest, coming at it from in front
void Struct_802AA670::fn_802ABDA0() {
    Struct_80007C74 target = fn_802AD714();
    Struct_80007C74 pos = fn_802AA9A4()->unk6C->unk10.pos;
    float dx = fabsf(pos.x - target.x);
    if (dx > 1.5f && fabsf(pos.z - target.z) < 1.2f) {
        target.z = pos.z + dx;
    }
    fn_802ABE8C(&target);
}

// 0x802ABE8C
// Sets the way to go towards a place
void Struct_802AA670::fn_802ABE8C(const Struct_80007C74* target) {
    Struct_80009A94<Struct_80009DAC*> found;
    fn_8019C94C(&found, fn_802AA9A4()->unk58);
    Struct_80009DAC* body = fn_802AA9A4()->unk2C->unk14;
    unk38 = *target - *body->fn_center();
    unk38.y = 0.0f;
    unkD0 = false;
    if (unk4 == 1 && unk38.z > -1.0f) {
        unk38.z = -1.0f;
        unkD0 = true;
    }
}

// 0x802ABFF4
// Presses the load button
void Struct_802AA670::fn_802ABFF4() {
    unk34 = 0;
    unk74 |= 1;
}

// 0x802AC00C
// Presses the unload button
void Struct_802AA670::fn_802AC00C() {
    unk74 |= 2;
}

// 0x802AC01C
// Where the carrier is
const RwV3d* Struct_802AA670::fn_802AC01C() const {
    return &fn_802AA9A4()->unk6C->unk10.pos;
}

// The manager of the minigame p is in
static inline Struct_8028FAF4* fn_managerOf(const Struct_802AA670* p) {
    return p->fn_802AA9F8()->fn_80267E18()->fn_8028BA7C();
}

// Whether what part is doing moves it
static inline bool fn_isMoving(Struct_8028BA9C* part) {
    return part->unk2C != 0 && part->fn_8028C4F8() &&
           (part->unk2C == 4 || part->unk2C == 5 || part->unk2C == 6);
}

// 0x802AC078
// Looks for something to dodge
void Struct_802AA670::fn_802AC078(float dt) {
    if (!fn_802ADF70(0, dt, 0.5f, 3.4028235e38f, 0.2f)) {
        unk8 = 0;
        unk50 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        return;
    }
    if (!(unkC - unk1C > 0.0f)) {
        unkC = 0.1f + unk1C + fn_randRange(0.0f, 0.05f);
        unk8 = 0;
        unk50 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        Struct_8028FAF4* manager = fn_managerOf(this);
        for (unsigned int i = 0; i < manager->unk5C.unk4; i++) {
            if (fn_802AC318(fn_objectOf(manager->unk5C.unk0[i].unk0))) {
                break;
            }
        }
        if (unk8 == 0) {
            manager = fn_802AA9F8()->fn_80267E18()->fn_8028BA7C();
            Struct_80021F3C* o = fn_objectOf(manager->unkAC);
            Struct_80021F3C* claw = o != 0 ? o : 0;
            if (claw != 0) {
                Struct_8028BA9C* part = fn_80293A30(claw);
                if (fn_isMoving(part)) {
                    fn_802ACABC(claw);
                }
            }
        }
    }
}

// 0x802AC318
// Dodges a thrown thing if it's coming this way
bool Struct_802AA670::fn_802AC318(const Struct_80021F3C* o) {
    Struct_80007C74 pos = fn_802AA9A4()->unk6C->unk10.pos;
    float reach = 0.2f + o->unk2C->unk14->fn_extent()->x;
    Struct_80007C74 at = o->unk6C->unk10.pos;
    Struct_80007C74 velocity =
        fn_scriptVector(o, "m_velocity", Struct_80007C74(0.0f, 0.0f, 0.0f));
    if (fn_length(velocity) < 0.1f) {
        return false;
    }
    const Struct_80007C74& way = pos - at;
    if (fn_dot(way, velocity) < 0.0f) {
        return false;
    }
    Struct_80007C74 end = at + velocity * 0.5f;
    float radius = fn_802AA9A4()->unk2C->unk14->fn_extent()->x;
    Struct_80021F3C* carrier = fn_802AA9A4();
    Struct_800331EC* holder = fn_holderOf(fn_802AA9A4());
    Struct_80007C74 next = fn_8022511C(0.5f, carrier, holder);
    at.y = pos.y;
    end.y = pos.y;
    next.y = pos.y;
    if (fn_800126A8(reinterpret_cast<const Struct_800059D4*>(&at),
                    reinterpret_cast<const Struct_800059D4*>(&end),
                    reinterpret_cast<const Struct_800059D4*>(&pos),
                    reinterpret_cast<const Struct_800059D4*>(&next), reach, radius)) {
        unk8 = 2;
        if (fn_length(velocity) > 1.2f && fn_dot(velocity, pos - at) > 0.0f) {
            unk50 = end - at;
            float quarter = 1.5707964f;
            if (fn_8018D2C8(unk50.x, unk50.z, pos.x - at.x, pos.z - at.z) < 0.0f) {
                fn_turn(&unk50, quarter);
            } else {
                fn_turn(&unk50, -quarter);
            }
        } else {
            unk50 = pos - at;
        }
        fn_normalize(unk50);
        unk50 *= 3.0f;
        fn_802AD11C();
        return true;
    }
    return false;
}

// 0x802ACABC
// Dodges the claw if it's coming this way
bool Struct_802AA670::fn_802ACABC(Struct_80021F3C* claw) {
    const Struct_80007C74& p = fn_carrierPos(this);
    const Struct_80007C74& c = fn_posOf(claw);
    Struct_80007C74 pos = p;
    Struct_80007C74 at = c;
    const Struct_80007C74& ahead = fn_80293A30(claw)->fn_8028C860() * 0.8f;
    Struct_80007C74 end = at + ahead * 1.5f;
    float radius = fn_802AA9A4()->unk2C->unk14->fn_extent()->x;
    Struct_80021F3C* carrier = fn_802AA9A4();
    Struct_800331EC* holder = fn_holderOf(fn_802AA9A4());
    Struct_80007C74 next = fn_8022511C(0.8f, carrier, holder);
    at.y = pos.y;
    end.y = pos.y;
    next.y = pos.y;
    if (fn_800126A8(reinterpret_cast<const Struct_800059D4*>(&at),
                    reinterpret_cast<const Struct_800059D4*>(&end),
                    reinterpret_cast<const Struct_800059D4*>(&pos),
                    reinterpret_cast<const Struct_800059D4*>(&next), 0.8f, radius)) {
        unk8 = 1;
        if (fn_length(fn_80293A30(claw)->fn_8028C860()) > 1.0f &&
            fn_dot(fn_80293A30(claw)->fn_8028C860(), pos - at) > 0.0f) {
            unk50 = end - at;
            float quarter = 1.5707964f;
            if (fn_8018D2C8(unk50.x, unk50.z, pos.x - at.x, pos.z - at.z) < 0.0f) {
                fn_turn(&unk50, quarter);
            } else {
                fn_turn(&unk50, -quarter);
            }
        } else {
            unk50 = pos - at;
        }
        fn_normalize(unk50);
        unk50 *= 3.0f;
        fn_802AD11C();
        return true;
    }
    return false;
}

// 0x802AD11C
// Keeps the way it dodges on the deck
void Struct_802AA670::fn_802AD11C() {
    if (!fn_isZero(unk50)) {
        Struct_80021F3C* o = fn_802AA9A4();
        Struct_80007C74 pos(o->unk6C->unk10.pos);
        Struct_80007C74 before(unk50);
        float step = 1.0f + fn_802AD6A4();
        float stepX = unk50.x * step;
        float stepZ = unk50.z * step;
        float nextX = pos.x + stepX;
        float nextZ = pos.z + stepZ;
        Struct_8028FAF4* manager = fn_802AA9F8()->fn_80267E18()->fn_8028BA7C();
        if (nextX < manager->unkC4) {
            unk50.x = 0.0f;
        } else if (nextX > manager->unkC8) {
            unk50.x = 0.0f;
        }
        if (!fn_isZero(unk50)) {
            fn_normalize(unk50);
            stepZ = unk50.z * step;
            nextZ = pos.z + stepZ;
        }
        if (nextZ < manager->unkCC) {
            unk50.z = 0.0f;
        } else if (nextZ > manager->unkD0) {
            unk50.z = 0.0f;
        }
        if (unk50.fn_lengthSq() < 0.01f) {
            if (fabsf(before.x) < fabsf(before.z)) {
                if (pos.x < 0.5f * (manager->unkC4 + manager->unkC8)) {
                    unk50.x = 1.0f;
                } else {
                    unk50.x = -1.0f;
                }
            } else if (pos.z < 0.5f * (manager->unkD0 + manager->unkCC)) {
                unk50.z = 1.0f;
            } else {
                unk50.z = -1.0f;
            }
        }
        fn_normalize(unk50);
        unk50 *= 3.0f;
    }
}

// 0x802AD6A4
// The carrier's radius
float Struct_802AA670::fn_802AD6A4() const {
    return fn_8019B5FC(fn_802AA9A4()->unk2C->unk14);
}

// 0x802AD714
// A point above the chest
Struct_80007C74 Struct_802AA670::fn_802AD714() const {
    Struct_80021F3C* o = fn_802AA9A4();
    return static_cast<Struct_80263950*>(o->unk34)->fn_80268008();
}

// 0x802AD794
// Whether it's in a load zone
bool Struct_802AA670::fn_802AD794() const {
    return fn_802AA9F8()->unk64C;
}

// 0x802AD7F0
// Picks a place for the next ingot, on one side of the deck or the other
Struct_80007C74 Struct_802AA670::fn_802AD7F0() {
    Struct_8028FAF4* manager = fn_802AA9F8()->fn_80267E18()->fn_8028BA7C();
    float low = 0.5f + manager->unkC4;
    float high = manager->unkC8 - 0.5f;
    float middle = 0.5f * (low + high);
    if (rand() % 2 == 0) {
        return fn_802AD914(low, middle - 2.0f);
    }
    return fn_802AD914(2.0f + middle, high);
}

// 0x802AD914
// A free place between two sides of the deck (near its own if it plays well)
Struct_80007C74 Struct_802AA670::fn_802AD914(float low, float high) {
    if (fn_802ADE70()) {
        float x = fn_802AA9A4()->unk6C->unk10.pos.x;
        float half = (high - low) * (1.0f - fn_802ADEDC());
        half = lbl_804E62D0 > half ? lbl_804E62D0 : half;
        low = fn_between(x - half, low, high);
        high = fn_between(x + half, low, high);
    }
    Struct_8028FAF4* manager = fn_802AA9F8()->fn_80267E18()->fn_8028BA7C();
    float margin = fn_802ADEDC();
    float first = low + margin;
    float last = high - margin;
    float x = first < last ? fn_randRange(first, last) : 0.5f * (low + high);
    Struct_80007C74 p(x, 0.0f, 0.5f + manager->unkCC);
    bool right = true;
    if (fabsf(p.x - low) > fabsf(p.x - high)) {
        right = false;
    }
    for (unsigned int i = 0; i < 3; i++) {
        if (!fn_802ADBF8(&p, 1.3f)) {
            break;
        }
        // Sets rather than adds in the first case, as the original does
        p.x = right ? 0.8f : p.x - 0.8f;
    }
    p.x = fn_between(p.x, low, high);
    return p;
}

// 0x802ADBF8
// Whether another carrier is within range of p
bool Struct_802AA670::fn_802ADBF8(const Struct_80007C74* p, float range) {
    Struct_80026CAC h = fn_80237FDC<Struct_80026CAC, void*>(unkDC, p, 0, 0);
    Struct_80007C74 at = fn_getObject(h)->unk6C->unk10.pos;
    return (at - *p).fn_lengthSq() < range * range;
}

// 0x802ADCE0
// Changes what it's after
void Struct_802AA670::fn_802ADCE0(int state) {
    if (unk4 != state) {
        switch (unk4) {
        case 2:
            unk6C = false;
            break;
        }
        switch (state) {
        case 2: {
            unsigned int least = fn_mix(1.0f, 4.0f, fn_802ADEDC());
            unsigned int count = rand() % (fn_802AA9F8()->unk718.unk1C + 1);
            unk78 = least > count ? least : count;
            if (!fn_802ADE98(true, 0.1f)) {
                unsigned int half = 0.5f * (unsigned int)unk78;
                unk78 = lbl_804E62D4 > half ? lbl_804E62D4 : half;
            }
            if (unk70 >= (unsigned int)unk78) {
                unk78 = 1;
            } else {
                unk78 -= unk70;
            }
            break;
        }
        }
        unk4 = state;
        unk24 = 0.0f;
        unk10 = -100.0f;
    }
}

// 0x802ADE70
// Decides whether to think of where it is, the better it plays
bool Struct_802AA670::fn_802ADE70() const {
    return fn_8019B74C(fn_802ADEDC(), 0.0f);
}

// 0x802ADE98
bool Struct_802AA670::fn_802ADE98(bool b, float chance) const {
    return fn_8019B770(b, fn_802ADEDC(), chance);
}

// 0x802ADEDC
// How well it plays (0 to 1)
float Struct_802AA670::fn_802ADEDC() const {
    return fn_between(fn_802AA9F8()->fn_80268114(), lbl_804E62D8, lbl_804E62DC);
}

// 0x802ADF70
// Whether it acts on a kind of decision: decided anew each half period, and taken anyway once it
// has waited long enough
bool Struct_802AA670::fn_802ADF70(int kind, float dt, float period, float patience, float chance) {
    float t = fmod(unk1C, 2.0f * period);
    int phase;
    if (t < period) {
        phase = 0;
    } else {
        phase = 1;
    }
    if (unk7C[kind].unk4 != phase) {
        unk7C[kind].unk4 = phase;
        unk7C[kind].unk8 = fn_802ADE98(true, chance);
    }
    if (unk7C[kind].unk8) {
        unk7C[kind].unk0 = unk1C;
    } else if (unk1C - unk7C[kind].unk0 > patience) {
        unk7C[kind].unk8 = true;
    }
    return unk7C[kind].unk8;
}

// 0x802AE0E8
// Takes over a carrier, after a random delay
void Struct_802AA670::fn_802AE0E8(Struct_80026CAC h) {
    unkD4 = h;
    float middle = 0.5f * fn_802AA9F8()->unk718.unk10;
    float ease = 1.0f - fn_802AA9F8()->fn_80268114();
    float most = fn_mix(middle, fn_802AA9F8()->unk718.unk10, ease);
    unkD8 = fn_randRange(fn_802AA9F8()->unk718.unkC, most);
}
