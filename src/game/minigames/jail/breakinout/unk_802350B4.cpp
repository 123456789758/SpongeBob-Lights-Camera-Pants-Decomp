// Breakin' Out: The manager's mode part: it keeps the spots the springpads move to and the places
// the inmates climb down, steers things round what's in their way, spawns inmates for the scripts
// (BOGetJailFishCount, BOSpawnJailFish), and counts the ones rescued. The file name and the names
// in it are made up.

#include "game/minigames/jail/breakinout/unk_802350B4.h"
#include "game/minigames/jail/breakinout/unk_802384A8.h"
#include "game/minigames/jail/breakinout/unk_8024256C.h"
#include "game/minigames/jail/breakinout/unk_8022586C.h"
#include "game/minigames/jail/breakinout/unk_80225C48.h"
#include "game/minigames/jail/breakinout/unk_802263E0.h"
#include "game/minigames/jail/breakinout/unk_80226574.h"
#include "game/minigames/jail/breakinout/unk_8022A220.h"
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/unk_ids.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/memory/unk_8009597C.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801AB774.h"
#include "gmMachine.h"
#include "gmThread.h"

inline Struct_80007C74::Struct_80007C74() {}

// defined in unk_8021F854.cpp, which doesn't declare it in its header
template <class K>
Struct_80026CAC fn_802253C8(const Struct_80009A94<Struct_80026CAC>& list, K key,
                            float (*score)(const Struct_80026CAC*, K),
                            bool (*better)(const float*, const float*),
                            bool (*filter)(const Struct_80026CAC*, void*), void* arg, float* best);

static inline Struct_8022A220* fn_inmate(Struct_80021F3C* o) {
    return static_cast<Struct_8022586C*>(o)->fn_80225A74();
}

// Inlined where the part's made
Struct_802350B4::Struct_802350B4() : Struct_8002CE84(0, 4, 0) {
    unkA8 = 0;
    unkE0 = 3.4028235e38f;
    unkE4 = -3.4028235e38f;
    unkE8 = 3.4028235e38f;
    unkEC = -3.4028235e38f;
}

// 0x802350B4
Struct_802350B4::~Struct_802350B4() {
}

// 0x802351B0
Struct_802350B4* fn_802351B0(Struct_80021F3C* o, Struct_802350B4_Data* data) {
    Struct_802350B4* p = (Struct_802350B4*)fn_800959F4(sizeof(Struct_802350B4), 0);
    new (p) Struct_802350B4;
    p->fn_vt10(o);
    p->unkAC = data->unk78;
    p->unkB0 = data->unk7C;
    p->unkB4 = data->unk80;
    p->unkB8 = data->unk84;
    p->unkBC = data->unk88;
    p->unkC0 = data->unk8C;
    p->unkC4 = data->unk90;
    p->unkC8 = data->unk94;
    p->unkCC = data->unk98;
    p->unkD0 = data->unk9C;
    p->unkD4 = data->unkA0;
    fn_80237C1C(lbl_804E6770);
    return p;
}

// 0x80235358
// Releases it
void Struct_802350B4::fn_vt0C() {
    this->~Struct_802350B4();
    fn_80095A24(this);
}

// 0x8023539C
void Struct_802350B4::fn_vt2C(float dt) {
    fn_80237234();
}

// 0x802353BC
// Switches it on: collects the level's anchors, spots and spawn places, and its bounds
bool Struct_802350B4::fn_vt14() {
    Struct_80009A94<Struct_80021F3C*> list;
    unsigned int i;
    fn_80238130(&list, unkC8, 1, 2, true);
    for (i = 0; i < list.unk4; i++) {
        fn_80236630()->fn_80226268(Struct_80026CAC(list.unk0[i]), true);
    }
    fn_80238130(&list, unkB0, 1, 2, true);
    for (i = 0; i < list.unk4; i++) {
        fn_80237388(list.unk0[i], 0);
    }
    fn_80238130(&list, unkB4, 1, 2, true);
    for (i = 0; i < list.unk4; i++) {
        fn_80237388(list.unk0[i], 1);
    }
    fn_80238130(&list, unkB8, 1, 2, true);
    for (i = 0; i < list.unk4; i++) {
        fn_80237464(list.unk0[i], 0);
    }
    fn_80238130(&list, unkBC, 1, 2, true);
    for (i = 0; i < list.unk4; i++) {
        fn_80237464(list.unk0[i], 1);
    }
    fn_80238130(&list, unkC0, 1, 2, true);
    for (i = 0; i < list.unk4; i++) {
        fn_80237648(list.unk0[i]);
    }
    fn_80238130(&list, unkC4, 1, 2, true);
    for (i = 0; i < list.unk4; i++) {
        fn_80237588(list.unk0[i]);
    }
    fn_80238130(&list, unkCC, 1, 2, true);
    for (i = 0; i < list.unk4; i++) {
        fn_80237310(list.unk0[i]);
    }
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    for (int j = 0; j < level->fn_players().fn_count(); j++) {
        if (level->fn_players()[j].unk0 != 0) {
            unkA8++;
        }
    }
    return true;
}

// 0x802356CC
Struct_80007C74* Struct_802350B4::fn_802356CC(const Struct_80007C74* pos, int which) {
    Struct_802350B4_Spot* best = 0;
    float bestDist = 3.4028235e38f;
    Struct_80009A94<Struct_802350B4_Spot>& spots = unk28[which];
    for (unsigned int i = 0; i < spots.unk4; i++) {
        Struct_802350B4_Spot& s = spots[i];
        if (!s.unk0) {
            float dx = s.unk4.x - pos->x;
            float dz = s.unk4.z - pos->z;
            float dist = dx * dx + dz * dz;
            if (best == 0 || dist < bestDist) {
                best = &s;
                bestDist = dist;
            }
        }
    }
    if (best != 0) {
        best->unk0 = true;
        return &best->unk4;
    }
    return 0;
}

// The index of the last spot at pos (-1 if none)
static inline unsigned int fn_findSpot(const Struct_80009A94<Struct_802350B4_Spot>& spots,
                              const Struct_80007C74* pos) {
    if (spots.unk4 == 0) {
        return -1;
    }
    unsigned int i = spots.unk4 - 1;
    do {
        if (&spots.unk0[i].unk4 == pos) {
            return i;
        }
    } while (i-- != 0);
    return -1;
}

// 0x80235768
void Struct_802350B4::fn_80235768(const Struct_80007C74* pos, int which) {
    Struct_80009A94<Struct_802350B4_Spot>& spots = unk28[which];
    unsigned int i = fn_findSpot(spots, pos);
    if (i != -1) {
        spots.unk0[i].unk0 = false;
    }
}

// 0x802357DC
Struct_80007C74 Struct_802350B4::fn_802357DC(const Struct_80007C74* pos) {
    Struct_802350B4_Spot* best = 0;
    float bestDist = 3.4028235e38f;
    for (unsigned int i = 0; i < unk28[1].unk4; i++) {
        Struct_802350B4_Spot& s = unk28[1].unk0[i];
        float dx = s.unk4.x - pos->x;
        float dz = s.unk4.z - pos->z;
        float dist = dx * dx + dz * dz;
        if (best == 0 || dist < bestDist) {
            best = &s;
            bestDist = dist;
        }
    }
    return best->unk4;
}

// 0x8023585C
Struct_802350B4_Home Struct_802350B4::fn_8023585C(const Struct_80007C74* pos) {
    return fn_802358BC(pos, 0);
}

// 0x8023588C
Struct_802350B4_Home Struct_802350B4::fn_8023588C(const Struct_80007C74* pos) {
    return fn_802358BC(pos, 1);
}

// 0x802358BC
Struct_802350B4_Home Struct_802350B4::fn_802358BC(const Struct_80007C74* pos, int which) {
    return fn_8023826C(pos, unk48[which], false);
}

// 0x80235904
Struct_802350B4_Mark Struct_802350B4::fn_80235904(const Struct_80007C74* pos) {
    return fn_8023826C(pos, unk78, true);
}

// 0x80235940
void Struct_802350B4::fn_80235940(const Struct_802350B4_Mark& mark) {
    unk78.fn_80009A94(mark);
}

// Whether the inmate j can be collected (idleOnly: only if it's idle)
static inline bool fn_isFree(Struct_8022586C* j, bool idleOnly) {
    if (idleOnly) {
        return fn_inmate(j)->fn_8022B67C();
    }
    return j->fn_80225A74()->fn_8022B67C() || j->fn_80225A74()->fn_8022B64C();
}

// Where the inmate j spawned
static inline Struct_802350B4_Home fn_homeOf(Struct_80021F3C* j) {
    return fn_inmate(j)->unk8C;
}

// The squared distance from a to b along the ground
static inline float fn_flatDistanceSq(const Struct_80007C74& a, const RwV3d& b) {
    float dx = a.x - b.x;
    float dz = a.z - b.z;
    return dx * dx + dz * dz;
}

// 0x802359CC
Struct_80026CAC Struct_802350B4::fn_802359CC(const RwV3d* pos, bool keep, bool idleOnly) {
    if (unk98.unk4 == 0) {
        return Struct_80026CAC();
    }
    float reachSq = fn_80236638();
    for (unsigned int i = 0; i < unk98.unk4; i++) {
        Struct_8022586C* j = fn_deref<Struct_8022586C>(unk98.unk0[i]);
        if (fn_isFree(j, idleOnly)) {
            Struct_802350B4_Home home = fn_homeOf(j);
            const Struct_80007C74& at = home.unk0;
            if (fn_flatDistanceSq(at, *pos) <= reachSq) {
                if (!keep) {
                    unk68.fn_80009A94(home);
                    unk98.fn_removeAt(i);
                }
                return j->fn_80061590();
            }
        }
    }
    return Struct_80026CAC();
}

// 0x80235C04
Struct_80026CAC Struct_802350B4::fn_80235C04(const Struct_80007C74* pos) {
    return fn_80237FDC(fn_80236630()->unk80, pos, fn_80235CB4, this);
}

// 0x80235C6C
bool Struct_802350B4::fn_80235C6C(const Struct_80021F3C* o) {
    return fn_802359CC(&o->fn_matrix().pos, true, false).unk0 != 0;
}

// 0x80235CB4
bool Struct_802350B4::fn_80235CB4(const Struct_80026CAC* h, Struct_802350B4* context) {
    Struct_80226574* o = fn_deref<Struct_80226574>(*h);
    return o->fn_802267B4()->fn_80243AE0();
}

// 0x80235D20
void Struct_802350B4::fn_80235D20(Struct_80021F3C* o) {
    if (unk88.fn_find(o->unk58) == -1) {
        unk88.fn_80009A94(o->unk58);
    }
    if (unk88.unk4 >= unkA8) {
        for (unsigned int i = 0; i < unk88.unk4; i++) {
            Struct_802263E0* j = fn_deref<Struct_802263E0>(unk88.unk0[i]);
            Struct_802384A8* player = j->fn_80226554();
            player->unk3EC.fn_resize(0);
        }
        unk88.fn_resize(0);
    }
}

// 0x80235EAC
Struct_80026CAC Struct_802350B4::fn_80235EAC() {
    if (unkD8.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unkD0);
        if (o != 0) {
            unkD8 = o->unk58;
        }
    }
    return unkD8;
}

// 0x80235F10
Struct_80026CAC Struct_802350B4::fn_80235F10() {
    if (unkDC.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unkD4);
        if (o != 0) {
            unkDC = o->unk58;
        }
    }
    return unkDC;
}

// 0x80235F74
const RwV3d& Struct_802350B4::fn_80235F74() {
    return fn_getObject(unkD8)->unk6C->unk10.pos;
}

// 0x80235FB4
void Struct_802350B4::fn_80235FB4(const Struct_80026CAC& h) {
    unk98.fn_80009A94(h);
}

// Steps the circling time; true when it's time to turn
static inline bool fn_stepTurn(float* t, float dt) {
    bool turn = false;
    *t += dt;
    if (*t > 2.5f) {
        turn = true;
    } else if (*t > 5.0f) {
        *t = 0.0f;
    }
    return turn;
}

void fn_80236644(Struct_80021F3C* o, Struct_80009DAC* c, Struct_80031DC8* mover,
                 Struct_80236024_State* s);
void fn_80236E40(Struct_80009DAC* c, const Struct_80009DAC* target, Struct_80031DC8* mover, int turn,
                 Struct_80236024_State* s, float dt);

// The variable an object that's being circled has
static const char lbl_8038E168[] = "im_isBeingCircled";

// 0x80236024
bool fn_80236024(Struct_80021F3C* o, int turn, Struct_80236024_State* s, float dt) {
    Struct_80031DC8* mover = o->unk28;
    Struct_80009DAC* c = o->unk2C->unk14;
    fn_80236644(o, c, mover, s);
    bool steered = false;
    Struct_8004729C* vars = o->fn_80022D64();
    float wait = vars->fn_8004766C(lbl_8038E168, 0.0f);
    if (mover->fn_vt50() == 1 && wait <= 0.0f) {
        Struct_80026ADC& slot = lbl_803ABC94.unk0[s->unk2C.unk0s.unk2];
        Struct_80021F3C* target = slot.fn_get(s->unk2C.unk0s.unk0);
        if (target != 0) {
            steered = true;
            fn_80236E40(c, target->unk2C->unk14, mover, turn, s, dt);
            target->fn_80022D64()->fn_80047570(lbl_8038E168, 0.5f);
        }
    }
    if (s->unk18 && !steered) {
        mover->fn_vt54(0);
        s->unk18 = false;
    }
    if (wait > 0.0f) {
        vars->fn_80047570(lbl_8038E168, wait - dt);
    }
    return s->unk2C.unk0 != 0;
}

// 0x802361C0
bool fn_802361C0(Struct_80021F3C* o, Struct_802361C0_State* s, float dt) {
    Struct_80031DC8* mover = o->unk28;
    bool held = false;
    if (mover->fn_vt50() == 1 || mover->fn_vt50() == 4) {
        Struct_80009DAC* c = o->unk2C->unk14;
        Struct_80007C74 aim = fn_8019B3F0(mover);
        if (s->unk20 && fn_near(s->unk0, aim, 0.1f)) {
            float dist = sqrtf((c->unk30 - aim).fn_lengthSq());
            Struct_80007C74 dir = fn_normalized(o->unk6C->unk10.at);
            if (dist < s->unk18 || fn_dot(dir, s->unkC) < 0.9f) {
                s->unk1C = 0.0f;
                s->unk18 = dist;
                s->unkC = dir;
            } else {
                s->unk1C += dt;
                if (s->unk1C > 1.5f) {
                    s->unk1C = 0.0f;
                } else if (s->unk1C > 0.5f) {
                    held = true;
                }
            }
        } else {
            s->unk0 = aim;
            s->unk18 = 3.4028235e38f;
            s->unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
            s->unk1C = 0.0f;
            s->unk20 = true;
        }
        if (held) {
            mover->fn_vt54(4);
        } else if (mover->fn_vt50() == 4) {
            mover->fn_vt54(1);
        }
    } else {
        s->unk20 = false;
    }
    return held;
}

// 0x80236630
Struct_80225C48* Struct_802350B4::fn_80236630() {
    return static_cast<Struct_80225C48*>(Struct_80023F8C::unk4);
}

// 0x80236638
float Struct_802350B4::fn_80236638() {
    return unkAC * unkAC;
}

static inline float fn_length2(float x, float z) {
    return sqrtf(x * x + z * z);
}

// Whether a and b (lenA and lenB long) point the same way, dist being past radius
static inline bool fn_hasPassed(const Struct_80007C74& a, const Struct_80007C74& b, float lenA,
                                float lenB, float dist, float radius) {
    if (dist < radius || lenA < 0.2f || lenB < 0.2f) {
        return false;
    }
    return fn_dot(b, a) / lenA / lenB > 0.6f;
}

// Sets out to x, y, z; to the sum of a and b; and to the way from b to a
static inline void fn_set(Struct_80007C74& out, float x, float y, float z) {
    out.x = x;
    out.y = y;
    out.z = z;
}
static inline void fn_setSum(Struct_80007C74& out, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(out, a.x + b.x, a.y + b.y, a.z + b.z);
}
static inline void fn_setDifference(Struct_80007C74& out, const Struct_80007C74& a,
                                    const Struct_80007C74& b) {
    fn_set(out, a.x - b.x, a.y - b.y, a.z - b.z);
}
// The same along the ground
static inline void fn_setFlatWay(Struct_80007C74& out, const Struct_80007C74& a,
                                 const Struct_80007C74& b) {
    fn_setDifference(out, a, b);
    out.y = 0.0f;
}
// Its direction; returns how long it was
static inline float fn_setFlatDirection(Struct_80007C74& out, const Struct_80007C74& a,
                                        const Struct_80007C74& b) {
    fn_setFlatWay(out, a, b);
    return fn_normalize(out);
}

// 0x80236644
// Picks what o goes round: something ahead of it among the things it has touched, or keeps the last
void fn_80236644(Struct_80021F3C* o, Struct_80009DAC* c, Struct_80031DC8* mover,
                 Struct_80236024_State* s) {
    Struct_8000A0B4* hit = 0;
    if (mover->fn_vt50() != 0) {
        hit = c->fn_8000A0B4();
    }
    Struct_80026CAC target;
    for (; hit != 0; hit = hit->unk2C) {
        Struct_80026CAC h = fn_8019CCF4(hit, &o->unk58);
        Struct_80021F3C* other = fn_getObject(h);
        const RwMatrixTag& m = o->fn_matrix();
        Struct_80007C74 aim = fn_8019B3F0(mover);
        Struct_80007C74 toAim;
        fn_setFlatWay(toAim, aim, m.pos);
        Struct_80007C74 toOther;
        fn_setFlatWay(toOther, other->fn_matrix().pos, o->fn_matrix().pos);
        if (fn_dot(toAim, toOther) > 0.0f
            && (other->fn_vt44() == 0x71 || other->fn_vt44() == 0x74 || other->fn_vt44() == 0x73)) {
            target = h;
            if (h == s->unk2C || s->unk2C.unk0 == 0) {
                break;
            }
        }
    }
    if (target.unk0 != 0) {
        Struct_80026CAC last = s->unk2C;
        if (last.unk0 == 0) {
            s->unk0 = 0;
            s->unk4 = fn_8019B3F0(mover);
            s->unk1C.fn_resize(0);
        }
        if (!(last == target) && s->unk1C.fn_find(target) == -1) {
            s->unk2C = target;
            s->unk30 = 0.0f;
            Struct_80021F3C* t = fn_getObject(s->unk2C);
            s->unk10 = fn_8019B5D4(o);
            s->unk14 = fn_8019B5D4(t);
            s->unk1C.fn_80009A94(target);
        }
        return;
    }
    Struct_80021F3C* t = fn_getObject(s->unk2C);
    if (t == 0) {
        return;
    }
    Struct_80009DAC* tc = t->unk2C->unk14;
    // Whether c is stopped by t's object (by their masks)
    int bits = c->unk58;
    bits = tc->unk5C & bits;
    if (bits <= 0) {
        s->unk2C.unk0 = 0;
        return;
    }
    Struct_80007C74 center = tc->unk30;
    Struct_80007C74 aim = fn_8019B3F0(mover);
    Struct_80007C74 d;
    float dist = fn_setFlatDirection(d, s->unk4, center);
    d = d * s->unk14;
    Struct_80007C74 edge;
    fn_setSum(edge, center, d);
    Struct_80007C74 a;
    fn_setFlatWay(a, edge, s->unk4);
    Struct_80007C74 b;
    fn_setFlatWay(b, edge, c->unk30);
    float lenA = fn_length(a);
    float lenB = fn_length(b);
    bool passed = fn_hasPassed(a, b, lenA, lenB, dist, s->unk14);
    float reach = 0.2f + (0.4f + (s->unk10 + s->unk14));
    Struct_80007C74 pos = o->fn_matrix().pos;
    if (passed || fn_length2(center.x - pos.x, center.z - pos.z) > reach) {
        s->unk2C.unk0 = 0;
    }
}

// Puts v, turned by angle about the vertical, in out
static inline void fn_turn(Struct_80007C74* out, const Struct_80007C74& v, float angle) {
    Struct_80007C74 turned;
    fn_8018D430(&turned, &v, angle);
    out->x = turned.x;
    out->y = turned.y;
    out->z = turned.z;
}

// Sends the mover a step on from where it is
static inline void fn_move(Struct_80031DC8* mover, const Struct_80007C74& from, const Struct_80007C74& step) {
    Struct_80007C74 pos = from + step;
    static_cast<Struct_800331EC*>(mover)->fn_vt8C(&pos);
}

// 0x80236E40
// Steers the mover round what's in its way
void fn_80236E40(Struct_80009DAC* c, const Struct_80009DAC* target, Struct_80031DC8* mover, int turn,
                 Struct_80236024_State* s, float dt) {
    float radius = s->unk10 + s->unk14;
    Struct_80007C74 d = target->unk30 - c->unk30;
    d.y = 0.0f;
    float dist = sqrtf(d.fn_lengthSq());
    float angle = fn_8019B0E4(dist, radius, 0.4f + radius, 110.0f, 80.0f);
    if (turn == 0) {
        if (s->unk0 == 0) {
            Struct_80007C74 side(-(s->unk4.z - target->unk30.z), 0.0f, s->unk4.x - target->unk30.x);
            const Struct_80007C74& at = target->unk30;
            const Struct_80007C74& to = at - c->unk30;
            if (fn_dot(to, side) < 0.0f) {
                s->unk0 = 1;
            } else {
                s->unk0 = 2;
            }
        }
        turn = s->unk0;
    }
    if (fn_stepTurn(&s->unk30, dt)) {
        if (turn == 1) {
            turn = 2;
        } else if (turn == 2) {
            turn = 1;
        }
    }
    if (turn == 2) {
        angle = -angle;
    }
    Struct_80007C74 dir;
    fn_turn(&dir, d, 0.017453292f * angle);
    fn_normalize(dir);
    s->unk18 = true;
    fn_move(mover, c->unk30, dir);
}

// 0x80237234
// Marks every object's render part to find its lights again, and hides the level's rooms
void Struct_802350B4::fn_80237234() {
    Struct_8005DF84* world = lbl_804E67C8;
    if (world == 0) {
        return;
    }
    for (Struct_80049D3C_Iter<Struct_80021F3C_Base> it(&world->unk78); it.fn_valid(); ++it) {
        Struct_80021F3C* o = static_cast<Struct_80021F3C*>(*it);
        if (o->unk38 != 0) {
            o->unk38->unk2C_10 = 1;
        }
    }
    for (int i = 0; i < fn_80236630()->unk5C; i++) {
        fn_80236630()->unk60[i]->fn_8006F570();
    }
}

// The smaller and larger of two floats
static inline float fn_min(const float& a, const float& b) {
    return a < b ? a : b;
}
static inline float fn_max(const float& a, const float& b) {
    return a > b ? a : b;
}

// 0x80237310
void Struct_802350B4::fn_80237310(Struct_80021F3C* o) {
    RwMatrixTag* m = &o->unk6C->unk10;
    unkE0 = fn_min(unkE0, m->pos.x);
    unkE4 = fn_max(unkE4, m->pos.x);
    unkE8 = fn_min(unkE8, m->pos.z);
    unkEC = fn_max(unkEC, m->pos.z);
}

// 0x80237388
void Struct_802350B4::fn_80237388(Struct_80021F3C* o, int which) {
    if (o != 0) {
        Struct_80007C74 pos = o->unk6C->unk10.pos;
        unk28[which].fn_80009A94(Struct_802350B4_Spot(false, pos));
    }
}

// 0x80237464
void Struct_802350B4::fn_80237464(Struct_80021F3C* o, int which) {
    if (o != 0) {
        Struct_80007C74 pos = o->unk6C->unk10.pos;
        Struct_80026CAC anchor = fn_802253C8<Struct_80007C74*>(
            fn_80236630()->unkA0, &pos,
            reinterpret_cast<float (*)(const Struct_80026CAC*, Struct_80007C74*)>(fn_8019B578),
            fn_801B2214, 0, 0, 0);
        unk48[which].fn_80009A94(Struct_802350B4_Home(pos, unk48[which].unk4, anchor));
    }
}

// 0x80237588
void Struct_802350B4::fn_80237588(Struct_80021F3C* o) {
    if (o != 0) {
        Struct_80007C74 pos = o->unk6C->unk10.pos;
        unk78.fn_80009A94(Struct_802350B4_Mark(pos, unk78.unk4));
    }
}

// 0x80237648
void Struct_802350B4::fn_80237648(Struct_80021F3C* o) {
    if (o != 0) {
        Struct_80007C74 pos = o->unk6C->unk10.pos;
        Struct_80026CAC anchor = fn_802253C8<Struct_80007C74*>(
            fn_80236630()->unkA0, &pos,
            reinterpret_cast<float (*)(const Struct_80026CAC*, Struct_80007C74*)>(fn_8019B578),
            fn_801B2214, 0, 0, 0);
        unk68.fn_80009A94(Struct_802350B4_Home(pos, unk68.unk4, anchor));
    }
}

// 0x80237748
void Struct_802350B4::fn_vt18() {
}

// 0x8023774C
Struct_8000DCDC fn_8023774C() {
    return fn_8010CF2C(lbl_804E6A20->fn_first());
}

// Where the line from p along dir meets plane (false if it runs along it)
static inline bool fn_rayPlane(const Struct_80007C74& p, const Struct_80007C74& dir,
                               const Struct_8000DCDC& plane, float* t) {
    float d = fn_dot(plane.unk0, dir);
    if (fabsf(d) < 0.000001f) {
        return false;
    }
    *t = -((fn_dot(plane.unk0, p) - plane.unkC) / d);
    return true;
}

// 0x80237794
Struct_80007C74 fn_80237794(const Struct_80007C74& v) {
    Struct_8000DCDC plane = fn_8023774C();
    float t;
    if (!fn_rayPlane(v, Struct_80007C74(0.0f, 1.0f, 0.0f), plane, &t)) {
        t = 25.0f;
    } else {
        float max = 25.0f;
        if (t >= max) {
            t = max;
        }
    }
    return Struct_80007C74(v.x, v.y + t, v.z);
}

// The mode part of the manager o (0 if it isn't one)
static inline Struct_802350B4* fn_field(Struct_80021F3C* o) {
    if (o == 0 || o->fn_vt44() != 0x72) {
        return 0;
    }
    return static_cast<Struct_802350B4*>(o->unk34);
}

// 0x80237898
// Script: the number of inmates left
int fn_80237898(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_802350B4* p = fn_field(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->fn_80236630()->unk90.unk4);
    return GM_OK;
}

// Spawns an inmate named name at one of the spawn places
inline Struct_80021F3C* Struct_802350B4::fn_spawn(const char* name) {
    unsigned int count = unk68.unk4;
    if (count == 0) {
        return 0;
    }
    const char* model = name;
    if (model == 0) {
        return 0;
    }
    int i = rand() % count;
    Struct_802350B4_Home& home = unk68[i];
    Struct_80021F3C* j = fn_8019C7C4(fn_80236630(), model, true);
    Struct_80104D88_Matrix m = fn_matrix(j);
    m.unk0.pos.x = home.unk0.x;
    m.unk0.pos.y = home.unk0.y;
    m.unk0.pos.z = home.unk0.z;
    lbl_804E67C8->fn_8005F8B8(j, fn_80236630()->unk60[0], &m.unk0);
    fn_inmate(j)->unk8C = home;
    // (the check that i is in range is a guess)
    if (i < unk68.unk4) {
        unk68.fn_erase(i);
    }
    return j;
}

// 0x80237960
// Script: spawns an inmate, giving the object for it
int fn_80237960(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_802350B4* p = fn_field(o);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* j = p->fn_spawn("TMP_jailfish");
    if (j != 0) {
        a_thread->PushUser(j->fn_80022D64()->fn_8004724C());
    } else {
        a_thread->PushNull();
    }
    return GM_OK;
}

gmFunctionEntry lbl_803A0178[] = {
    {"BOGetJailFishCount", fn_80237898},
    {"BOSpawnJailFish", fn_80237960},
};

// 0x80237C1C
void fn_80237C1C(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A0178, 2);
}
