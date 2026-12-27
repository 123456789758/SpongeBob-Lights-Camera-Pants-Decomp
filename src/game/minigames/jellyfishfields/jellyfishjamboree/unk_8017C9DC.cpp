// Jellyfish Jamboree: The mode part of the jellyfish extractor's object: an arm on a swivel that
// picks the nearest jellyfish, turns to it, grabs it when the animation would meet it, carries it
// back and squeezes it into the jar, and then lets it out again. It tells the object's script what
// happens and gives the scripts one function, which sets how the jam scrolls. The file name and the
// names in it are made up.
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017C9DC.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018C3A0.h"
#include "game/system/unk_800DA790.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017B4CC.h"
#include "game/util/unk_8018CA60.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/util/unk_8019B028.h"
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/unk_ids.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80096AA4.h"
#include "engine/math/unk_8009D3A8.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include "engine/physics/unk_800122D4.h"

void fn_8017EB38(void* data);
void fn_8017EBF0(void* data, Struct_8001C9D4* s, const char* event);
int fn_8017EBF4(gmThread* a_thread);
void fn_8017EDB4(gmMachine* a_machine);

inline Struct_80007C74::Struct_80007C74() {}

// The way the arm reaches out at angle zero
Struct_80007C74 lbl_804C31A8(1.0f, 0.0f, 0.0f);

// The direction from a to b
static inline float fn_angleTo(const Struct_80007C74& a, const Struct_80007C74& b) {
    return fn_8018D284(b.x - a.x, b.z - a.z);
}

// How far through its animation a blend is (0 if there isn't one)
static inline float fn_phaseOf(Struct_8001E37C* blend) {
    return blend != 0 ? blend->fn_phase() : 0.0f;
}

// How long an animation is (0 if there isn't one)
static inline float fn_lengthOf(const Struct_8001C9D4& a) {
    return a.unk0 != 0 ? a.unk0->unk8 : 0.0f;
}

// 0x8017C9DC
Struct_8017C9BC::Struct_8017C9BC() : Struct_8002CE84(0, 4, 0) {
    unk210 = false;
    unk218 = 0.0f;
    unk21C = 0.0f;
    unk220 = 0.0f;
    unk224 = 0.0f;
    unk228 = 0.0f;
    unk22C = 0.0f;
    unk230 = 0.0f;
    unk234 = 0.0f;
    unk238 = 0.0f;
    unk23C = 0.0f;
    unk200 = false;
    unk1F2 = false;
    unk1F1 = false;
    unk1C0 = 0;
    unk1C4 = 0.0f;
    unk1C8 = 0.0f;
    unk1DC = false;
    unk1DE = false;
    unk1DD = false;
    unk214 = 0.0f;
    unkE8.fn_8001CC78(0.1f, 0.1f);
    unkE8.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
    unkE8.unk1C = fn_8017EB38;
    unkE8.unk20 = fn_8017EBF0;
    for (int i = 0; i < 4; i++) {
        unkE8.fn_8001CCD4(&unk28[i]);
    }
    unkE8.fn_8001CC84();
    unk1E0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk1EC = 0.0f;
    unk1F0 = false;
    unk1F4 = 0.0f;
    unk1F8 = 0.0f;
    unk1FC = 0.0f;
}

// 0x8017CB54
Struct_8017C9BC::~Struct_8017C9BC() {
}

// 0x8017CBFC
Struct_8002CE84* fn_8017CBFC(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_8017C9BC* part = (Struct_8017C9BC*)fn_800959F4(sizeof(Struct_8017C9BC), 0);
    new (part) Struct_8017C9BC;
    part->fn_vt10(o);
    fn_8017EDB4(lbl_804E6770);
    return part;
}

// 0x8017CC68
void Struct_8017C9BC::fn_vt0C() {
    this->~Struct_8017C9BC();
    fn_80095A24(this);
}

// 0x8017CCAC
// Where the arm reaches to in dt (further by the jellyfish's range if reach is set)
Struct_80007C74 Struct_8017C9BC::fn_8017CCAC(float dt, bool reach) {
    Struct_80007C74 pos = fn_posOf(Struct_80023F8C::unk4);
    float dist = dt * static_cast<Struct_8003A240*>(Struct_80023F8C::unk4->unk28)
                          ->fn_vt80();
    if (reach) {
        dist = 0.75f * fn_8017E1A4() + dist;
    }
    Struct_80007C74 right(1.0f, 0.0f, 0.0f);
    return pos + right * dist;
}

// 0x8017CD9C
bool Struct_8017C9BC::fn_8017CD9C(Struct_80021F3C* o) {
    unk1CC.fn_80009A94(o->unk58);
    unk1F2 = true;
    fn_8017CE40(2, false);
    fn_8017EE1C(Struct_80023F8C::unk4, "OnJellyfishCaught", o);
    return true;
}

// 0x8017CE40
void Struct_8017C9BC::fn_8017CE40(int state, bool force) {
    if (unk1C0 != state || force) {
        switch (state) {
        case 2:
            unk1F0 = false;
            unk1F1 = false;
            break;
        case 0:
            unk1DD = false;
            unk1DE = false;
            break;
        case 3:
            fn_800DA790(Struct_80023F8C::unk4, "OnExtractionEnd");
            break;
        }
        switch (unk1C0) {
        case 0:
            unk1E0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
            break;
        case 2:
            break;
        case 3:
            fn_8017D100();
            break;
        }
        unk1C4 = 0.0f;
        unk1C8 = 0.0f;
        unk1DC = false;
        unk1C0 = state;
    }
}

// 0x8017CF3C
void Struct_8017C9BC::fn_vt2C(float dt) {
    if (!unk200) {
        Struct_8018C3A0* extractor = fn_8017EB30();
        extractor->unkB0 = false;
        if (!unk210 && unkE8.unk10) {
            fn_8017E334();
        }
        switch (unk1C0) {
        case 3:
            break;
        case 0:
            fn_8017D3B0(dt);
            break;
        case 2:
            fn_8017D010(dt);
            break;
        }
        fn_8017D420(dt);
        fn_8017D48C();
        fn_8017E518(dt);
        fn_8017D014(dt);
    }
}

// 0x8017D010
void Struct_8017C9BC::fn_8017D010(float dt) {
}

static inline float fn_toRadians(const float& degrees) { return 0.017453292f * degrees; }

// 0x8017D014
void Struct_8017C9BC::fn_8017D014(float dt) {
    if (!fn_isZero(unk1E0)) {
        float angle = fn_toRadians(fn_8017EB30()->unkAC);
        Struct_80007C74 origin(0.0f, 0.0f, 0.0f);
        if (fn_800FCFA0(&angle, fn_angleTo(origin, unk1E0), dt * (0.017453292f * unk1EC))) {
            unk1E0 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        }
        fn_8017EB30()->unkAC = 57.295776f * angle;
    }
}

// 0x8017D100
void Struct_8017C9BC::fn_8017D100() {
    for (unsigned int i = 0; i < unk1CC.unk4; i++) {
        Struct_80021F3C* j = fn_lookUp(unk1CC.unk0[i]);
        Struct_80007C74 pos = fn_posOf(Struct_80023F8C::unk4);
        Struct_80007C74 end = fn_8017DF08();
        Struct_80007C74 dir = fn_normalized(end - pos);
        Struct_80007C74 out = pos - dir * 100.0f;
        out.y = end.y;
        fn_8017BA3C(j)->fn_8017F918(out);
        int kind = static_cast<Struct_8017B4CC*>(j)->unk80;
        fn_8017F09C(Struct_80023F8C::unk4, "OnExtractionComplete", kind);
    }
    unk1CC.fn_resize(0);
}

// 0x8017D3B0
void Struct_8017C9BC::fn_8017D3B0(float dt) {
    if (unk1CC.unk4 != 0) {
        Struct_8001E37C* grab = unk28[1].unk4;
        if (grab == 0 || fn_phaseOf(grab) < 0.2f) {
            unk1F2 = false;
        }
        fn_8017CE40(2, false);
    }
}

// 0x8017D420
void Struct_8017C9BC::fn_8017D420(float dt) {
    Struct_8003A240* mover =
        static_cast<Struct_8003A240*>(Struct_80023F8C::unk4->unk28);
    unk1F4 = fmod(unk1F8 * dt + unk1F4, unk1FC);
    mover->fn_vt8C(unk1F4);
}

// 0x8017D48C
void Struct_8017C9BC::fn_8017D48C() {
    Struct_80007C74 pos = fn_posOf(Struct_80023F8C::unk4);
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50);
    unsigned int i;
    Struct_80021F3C* target = 0;
    float best = 3.4028235e38f;
    for (i = 0; i < world->unk19C.unk4; i++) {
        Struct_80021F3C* j = fn_lookUp(fn_item(world->unk19C, i));
        if (j != 0) {
            bool ok = false;
            if (fn_8017BA3C(j)->unk54 == 2) {
                if (!fn_8017BA3C(j)->fn_801834A0() ||
                    fn_8017BA3C(j)->fn_80183144(Struct_80023F8C::unk4)) {
                    if (fn_8017E12C(j, fn_8017E180())) {
                        ok = true;
                        fn_8017DE84(j);
                    } else if (fn_8017D70C(j)) {
                        ok = true;
                    }
                }
            } else if (fn_8017BA3C(j)->fn_80183118(Struct_80023F8C::unk4)) {
                ok = true;
            }
            if (ok) {
                const Struct_80007C74& d = pos - fn_posOf(j);
                float distSq = d.fn_lengthSq();
                if (distSq < best) {
                    best = distSq;
                    // (the original keeps the way to it, but never reads it)
                    const Struct_80007C74& nearest = Struct_80007C74(d);
                    target = j;
                }
            }
        }
    }
    if (target != 0 && !fn_8017BA3C(target)->fn_80183118(Struct_80023F8C::unk4)) {
        fn_8017DA14();
        fn_8017DA70(target);
    } else if (target == 0 && unk1C0 == 0) {
        unk1E0 = fn_8017EB30()->unk94;
        unk1EC = unk21C;
    }
}

// Sets out to (x, y, z)
static inline void fn_set(Struct_80007C74& out, float x, float y, float z) {
    out.x = x;
    out.y = y;
    out.z = z;
}

// Sets out to v scaled by s
static inline void fn_setScaled(Struct_80007C74& out, const Struct_80007C74& v, float s) {
    fn_set(out, v.x * s, v.y * s, v.z * s);
}

// 0x8017D70C
bool Struct_8017C9BC::fn_8017D70C(Struct_80021F3C* j) const {
    float t = fn_lengthOf(unk28[1]) * fn_8017E8A0();
    float speed =
        static_cast<Struct_8003A240*>(Struct_80023F8C::unk4->unk28)->fn_vt80();
    const Struct_80007C74& way = lbl_804C31A8 * speed;
    float k = 0.2f + t;
    Struct_80007C74 offset;
    fn_setScaled(offset, way, k);
    Struct_80007C74 jpos = fn_posOf(j);
    Struct_80007C74 pos = fn_posOf(Struct_80023F8C::unk4);
    if (jpos.z < pos.z) {
        return false;
    }
    Struct_80007C74 to = fn_8017BA3C(j)->fn_80183C30(t);
    float wait = 120.0f / unk220;
    Struct_80007C74 at = to;
    Struct_80007C74 d = at - jpos;
    float dist = sqrtf(d.x * d.x + d.z * d.z);
    pos.y = jpos.y;
    const Struct_80007C74& end = pos + offset;
    float turn = wait * (dist / t);
    float time = 0.1f + (0.1f + (turn + fn_8017BA3C(j)->fn_80182B1C()));
    float range = 0.1f + fn_8017E1A4();
    return fn_800126A8(reinterpret_cast<const Struct_800059D4*>(&pos),
                       reinterpret_cast<const Struct_800059D4*>(&end),
                       reinterpret_cast<const Struct_800059D4*>(&jpos),
                       reinterpret_cast<const Struct_800059D4*>(&at), range, time) != 0;
}

// 0x8017DA14
void Struct_8017C9BC::fn_8017DA14() {
    if (unk1C0 != 0) {
        if (unk1F1) {
            fn_8017CE40(3, false);
        }
        fn_8017CE40(0, false);
    }
}

// Sets out to a + b
static inline void fn_setSum(Struct_80007C74& out, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(out, a.x + b.x, a.y + b.y, a.z + b.z);
}

// 0x8017DA70
void Struct_8017C9BC::fn_8017DA70(Struct_80021F3C* j) {
    bool ahead = true;
    Struct_80007C74 jpos = fn_posOf(j);
    Struct_80007C74 pos = fn_posOf(Struct_80023F8C::unk4);
    Struct_80007C74 jat = fn_facing(j);
    Struct_80007C74 d = jpos - pos;
    d.y = 0.0f;
    if (fn_dot(jat, d) >= 0.0f) {
        ahead = false;
    }
    if (fn_8017BA3C(j)->unk88.fn_8019D1E8()) {
        ahead = false;
    }
    float t = fn_lengthOf(unk28[1]) * fn_8017E8A0();
    static_cast<Struct_8003A240*>(Struct_80023F8C::unk4->unk28)->fn_vt80();
    Struct_80007C74 aim = fn_8017BA3C(j)->fn_80183C30(t);
    if (ahead) {
        bool reachable = true;
        // Whether it's moving itself is tested, but what the test changed isn't known: the line
        // inside it is a guess
        Struct_80007C74 target = aim;
        Struct_80007C74 speed = fn_8017EB30()->unk94;
        if (speed.fn_lengthSq() > 0.0f) {
            target = aim;
        }
        Struct_80007C74 way;
        float x;
        float z;
        if (fn_8017BA3C(j)->fn_801834A0()) {
            way = d;
        } else {
            float range = fn_8017E1A4();
            if (fn_8018CFA0(&x, &z, pos.x, pos.z, range, jpos.x, jpos.z, jat.x, jat.z)) {
                way.x = x - pos.x;
                way.z = z - pos.z;
            } else {
                // Across the way it's going, on the side it's heading for
                Struct_80007C74 side(-d.z, 0.0f, d.x);
                reachable = false;
                if (side.x * jat.x + side.z * jat.z < 0.0f) {
                    side.x = -side.x;
                    side.z = -side.z;
                }
                way = side;
            }
        }
        fn_8017DDD4(fn_8018D284(way.x, way.z));
        if (reachable && unk1C0 == 0) {
            const Struct_80007C74 move = target - jpos;
            Struct_80007C74 across(-move.z, 0.0f, move.x);
            Struct_80007C74 end;
            fn_setSum(end, pos, way * unk214);
            float distSq = fn_8018CB80(pos.x, pos.z, jpos.x, jpos.z, target.x, target.z);
            float s;
            float u;
            if (unk28[1].unk4 != 0 && distSq <= fn_8017E1A4()) {
                unk1DD = true;
            } else if (fn_8018CA60(s, u, end.x, end.z, across.x, across.z, jpos.x, jpos.z, move.x,
                                   move.z) != 2 &&
                       u >= -0.1f && u <= 1.1f) {
                unk1DD = true;
            }
        }
    }
}

// 0x8017DDD4
void Struct_8017C9BC::fn_8017DDD4(float angle) {
    float low = 0.017453292f * unk224;
    float high = 0.017453292f * unk228;
    angle = fn_clamp(angle, low, high);
    float s = sinf(angle);
    unk1E0 = Struct_80007C74(cosf(angle), 0.0f, s);
    unk1EC = unk220;
}

// 0x8017DE84
void Struct_8017C9BC::fn_8017DE84(Struct_80021F3C* j) {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    if (j != 0) {
        fn_8017BA3C(j)->fn_801831A0(o);
        if (unk1C0 == 0 && fn_8017BA3C(j)->unk54 == 4) {
            fn_8017CE40(1, false);
        }
    }
}

// Sets out to v turned by q
static inline void fn_setRotated(Struct_80007C74& out, const Struct_80007C74& v, const RtQuat& q) {
    float xx = q.imag.x * q.imag.x;
    float xy = q.imag.x * q.imag.y;
    float xz = q.imag.x * q.imag.z;
    float xw = q.imag.x * q.real;
    float yy = q.imag.y * q.imag.y;
    float yz = q.imag.y * q.imag.z;
    float yw = q.imag.y * q.real;
    float zz = q.imag.z * q.imag.z;
    float zw = q.imag.z * q.real;
    float rx = 1.0f - 2.0f * (yy + zz);
    float ry = 2.0f * (xy + zw);
    float rz = 2.0f * (xz - yw);
    float ux = 2.0f * (xy - zw);
    float uy = 1.0f - 2.0f * (xx + zz);
    float uz = 2.0f * (yz + xw);
    float ax = 2.0f * (xz + yw);
    float ay = 2.0f * (yz - xw);
    float az = 1.0f - 2.0f * (xx + yy);
    out.x = rx * v.x + ux * v.y + ax * v.z;
    out.y = ry * v.x + uy * v.y + ay * v.z;
    out.z = rz * v.x + uz * v.y + az * v.z;
}

// 0x8017DF08
Struct_80007C74 Struct_8017C9BC::fn_8017DF08() {
    if (unk210) {
        Struct_8018C3A0* extractor = fn_8017EB30();
        float angle = 0.017453292f * extractor->unkAC;
        angle += 1.5707964f;
        while (angle > 3.1415927f) {
            angle -= 6.2831855f;
        }
        while (angle < -3.1415927f) {
            angle += 6.2831855f;
        }
        RtQuat q;
        Struct_80007C74 up(0.0f, 1.0f, 0.0f);
        fn_800970CC(&q, reinterpret_cast<const RwV3d*>(&up), -angle, 1);
        Struct_80007C74 end;
        fn_setRotated(end, unk204, q);
        return end + fn_posOf(Struct_80023F8C::unk4);
    }
    return lbl_804C0F60;
}

// 0x8017E12C
bool Struct_8017C9BC::fn_8017E12C(Struct_80021F3C* j, float range) {
    Struct_80007C74 pos = fn_posOf(Struct_80023F8C::unk4);
    Struct_80007C74 jpos = fn_posOf(j);
    if (jpos.z < pos.z) {
        return false;
    }
    Struct_80007C74 d(pos.x - jpos.x, 0.0f, pos.z - jpos.z);
    return d.fn_lengthSq() <= range;
}

// 0x8017E180
float Struct_8017C9BC::fn_8017E180() {
    float range = fn_8017E1A4();
    return range * range;
}

// 0x8017E1A4
float Struct_8017C9BC::fn_8017E1A4() const {
    return unk230;
}

// 0x8017E1AC
bool Struct_8017C9BC::fn_vt14() {
    Struct_8001DA18* model = Struct_80023F8C::unk4->unk30;
    if (model != 0) {
        model->unkB0 = &unkE8;
    }
    return true;
}

// 0x8017E1CC
void Struct_8017C9BC::fn_8017E1CC() {
    unk218 = fn_scriptFloat(Struct_80023F8C::unk4, "m_jamCapacity", 10.0f);
    unk21C = fn_scriptFloat(Struct_80023F8C::unk4, "m_idleReturnTurnSpeed", 60.0f);
    unk220 = fn_scriptFloat(Struct_80023F8C::unk4, "m_grabJellyfishTurnSpeed", 540.0f);
    unk224 = fn_scriptFloat(Struct_80023F8C::unk4, "m_minTurnAngle", 0.0f);
    unk228 = fn_scriptFloat(Struct_80023F8C::unk4, "m_maxTurnAngle", 180.0f);
    unk22C = fn_scriptFloat(Struct_80023F8C::unk4, "m_playerRange", 1.5f);
    unk230 = fn_scriptFloat(Struct_80023F8C::unk4, "m_jellyfishRange", 1.25f);
    unk234 = fn_scriptFloat(Struct_80023F8C::unk4, "m_squeezeTime", 1.5f);
    unk238 = fn_scriptFloat(Struct_80023F8C::unk4, "m_dockingReturnTurnSpeed", 60.0f);
    unk23C = fn_scriptFloat(Struct_80023F8C::unk4, "m_preEmptiveGrabAnimProgress", 0.2f);
}

// 0x8017E334
void Struct_8017C9BC::fn_8017E334() {
    float phase = fn_8017E898();
    fn_8019B2DC(&unkE8, &unk28[1], Struct_80023F8C::unk4->unk30, phase);
    fn_8019B2DC(&unkE8, &unk28[1], Struct_80023F8C::unk4->unk30, phase);
    Struct_80007C74 pos = fn_posOf(Struct_80023F8C::unk4);
    Struct_80007C74 to = fn_8017EA0C();
    float x, y, z;
    z = to.z - pos.z;
    y = to.y - pos.y;
    x = to.x - pos.x;
    Struct_80007C74 offset(x, y, z);
    unk204 = offset;
    unk210 = true;
    unk214 = sqrtf(offset.x * offset.x + offset.z * offset.z);
    fn_8019B2DC(&unkE8, &unk28[1], Struct_80023F8C::unk4->unk30, 0.0f);
    fn_8017CE40(0, true);
}

// 0x8017E514
void Struct_8017C9BC::fn_vt18() {
}

// 0x8017E518
void Struct_8017C9BC::fn_8017E518(float dt) {
    if (Struct_80023F8C::unk4 != 0) {
        unkE8.fn_8001CE00(Struct_80023F8C::unk4->unk30);
        switch (unk1C0) {
        case 2:
            if (unk1F0 && fn_isZero(unk1E0)) {
                float phase = 0.0f;
                unk28[1].fn_setSpeed(1.0f);
                if (fn_8019B028(&unk28[1], &unk1DE, &phase)) {
                    unk1F1 = true;
                    float time = unk234;
                    if (unk1C8 <= 0.0f) {
                        fn_800DA790(Struct_80023F8C::unk4, "OnExtractionBegin");
                    }
                    unk1C8 += dt;
                    float done = unk1C8 / time;
                    unk28[3].unkC = 1.0f;
                    if (done >= 1.0f) {
                        fn_8017CE40(3, false);
                    }
                }
            } else {
                bool done = false;
                if (!unk1F2) {
                    done = true;
                    unk28[0].unkC = 1.0f;
                } else if (fn_8017E7DC(dt)) {
                    done = true;
                }
                if (done) {
                    if (fn_isZero(unk1E0)) {
                        unk1E0 = Struct_80007C74(fn_8017EB30()->unkA0);
                        unk1EC = unk238;
                    }
                    unk1F0 = true;
                }
            }
            break;
        case 3:
            if (fn_8019B028(&unk28[2], &unk1DC, 0)) {
                unk28[0].unkC = 1.0f;
                fn_8017CE40(0, false);
            }
            break;
        case 0:
            if (unk1DD) {
                fn_8017E7DC(dt);
            } else {
                unk28[0].unkC = 1.0f;
            }
            break;
        case 1:
            fn_8017E7DC(dt);
            break;
        default:
            unk28[0].unkC = 1.0f;
            break;
        }
        if (unk1CC.unk4 != 0) {
            fn_8017E8A8();
        }
        unk1DD = false;
        unkE8.fn_8001CE54();
    }
}

// 0x8017E7DC
bool Struct_8017C9BC::fn_8017E7DC(float dt) {
    if (unk28[1].unk4 == 0) {
        if (unk28[1].unk4 != 0) {
            unk28[1].unk4->fn_setPhase(0.0f);
        }
    }
    unk28[1].unkC = 1.0f;
    unk28[1].fn_setSpeed(0.0f);
    float end = fn_8017E898();
    if (fn_8019B244(&unk28[1], dt, end) >= end) {
        return true;
    }
    return false;
}

// 0x8017E898
float Struct_8017C9BC::fn_8017E898() {
    return 0.5f;
}

// 0x8017E8A0
float Struct_8017C9BC::fn_8017E8A0() const {
    return unk23C;
}

// 0x8017E8A8
void Struct_8017C9BC::fn_8017E8A8() {
    for (unsigned int i = 0; i < unk1CC.unk4; i++) {
        Struct_80021F3C* j = fn_lookUp(unk1CC.unk0[i]);
        Struct_80007C74 pos = fn_8017EA0C();
        Struct_80104D88_Matrix m = fn_matrix(j);
        m.unk0.pos.x = pos.x;
        m.unk0.pos.y = pos.y;
        m.unk0.pos.z = pos.z;
        j->unk50->fn_8005F8B8(j, j->unk60[0], &m.unk0);
    }
}

// Sets out to where m puts p
static inline void fn_setTransformed(Struct_80007C74& out, const RwMatrixTag& m, const Struct_800059D4& p) {
    out.x = m.pos.x + (p.x * m.right.x + p.y * m.up.x + p.z * m.at.x);
    out.y = m.pos.y + (p.x * m.right.y + p.y * m.up.y + p.z * m.at.y);
    out.z = m.pos.z + (p.x * m.right.z + p.y * m.up.z + p.z * m.at.z);
}

// 0x8017EA0C
Struct_80007C74 Struct_8017C9BC::fn_8017EA0C() {
    if (Struct_80023F8C::unk4->fn_80022E30() != 0) {
        RpHAnimHierarchy* h = Struct_80023F8C::unk4->unk30->Struct_8001BF64::unk4;
        int bone = fn_8017EB30()->unk78;
        if (bone >= 0) {
            const Struct_80007BC8& b = fn_8032C22C(h)[bone];
            Struct_80007C74 out;
            fn_setTransformed(out, Struct_80023F8C::unk4->fn_matrix(), b.unk30);
            return out;
        }
    }
    return lbl_804C0F60;
}

// 0x8017EB30
Struct_8018C3A0* Struct_8017C9BC::fn_8017EB30() {
    return static_cast<Struct_8018C3A0*>(Struct_80023F8C::unk4);
}

// 0x8017EB38
// Names the animations
void fn_8017EB38(void* data) {
    Struct_8017C9BC* part = static_cast<Struct_8017C9BC*>(data);
    part->unk28[0].unk14 = 2;
    part->unk28[0].unk28 = "Idle";
    part->unk28[1].unk14 = 8;
    part->unk28[1].unk18 = 0.05f;
    part->unk28[1].unk1C = 0.1f;
    part->unk28[1].unk28 = "Grab";
    part->unk28[2].unk14 = 8;
    part->unk28[2].unk18 = 0.0f;
    part->unk28[2].unk1C = 0.05f;
    part->unk28[2].unk28 = "Release";
    part->unk28[3].unk14 = 2;
    part->unk28[3].unk28 = "Squeeze";
}

// 0x8017EBF0
void fn_8017EBF0(void* data, Struct_8001C9D4* s, const char* event) {
}

// The extractor's part of the thread's object (0 if it isn't an extractor)
static inline Struct_8017C9BC* fn_thisExtractor(gmThread* a_thread) {
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x53) {
        return 0;
    }
    return static_cast<Struct_8017C9BC*>(o->unk34);
}

// 0x8017EBF4
// Script: JJ_SetMoveParams(start, rate, wrap): how the extractor's jam scrolls
int fn_8017EBF4(gmThread* a_thread) {
    Struct_8017C9BC* part = fn_thisExtractor(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_FLOAT_PARAM(start, 0);
    GM_CHECK_FLOAT_PARAM(rate, 1);
    GM_CHECK_FLOAT_PARAM(wrap, 2);
    part->unk1F4 = start;
    part->unk1F8 = rate;
    part->unk1FC = wrap;
    return GM_OK;
}

// The scripts' functions
gmFunctionEntry lbl_804E5AE8[] = {
    {"JJ_SetMoveParams", fn_8017EBF4},
};

// 0x8017EDB4
void fn_8017EDB4(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E5AE8, 1);
}
