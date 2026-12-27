// Goo-ladiators: The pinball table's part: it keeps the pinballs and the power-ups on the table,
// drops the power-ups, lets go of the objects that have fallen away, signals the script when
// they've all landed or been cleared, and bounces the pinballs off each other. Also the scripts'
// functions that make power-ups and register pinballs. The file name and the names in it are made
// up.
#include "game/minigames/boatingschool/gooladiators/unk_8014AAD8.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DBDC.h"
#include "game/minigames/boatingschool/gooladiators/unk_8014DEFC.h"
#include "game/minigames/boatingschool/gooladiators/unk_801506B8.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016B468.h"
#include "game/minigames/boatingschool/gooladiators/unk_8015C524.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016CE00.h"
#include "game/minigames/boatingschool/gooladiators/unk_8016D018.h"
#include "game/util/unk_8019B028.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/physics/unk_800122D4.h"

// RenderWare
extern "C" RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);

// The scripts' functions for the table (below)
extern gmFunctionEntry lbl_8039C920[];

// The scripts' type for vectors
extern gmType GM_VECTOR3;
// The script variable set once a pinball has landed
static const char lbl_803890F0[] = "m_internalOnceOffLandState";
inline Struct_80007C74::Struct_80007C74() {}

// The object h is for (0 if it's gone)
static inline Struct_80021F3C* fn_objectOf(Struct_80026CAC h) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return o;
    }
    return 0;
}

// The value of o's script variable name (def if it has no such variable)
static inline int fn_variable(Struct_80021F3C* o, const char* name, const int& def) {
    return o->unk24->fn_80047610(name, def);
}

// The height of o
static inline float fn_height(Struct_80021F3C* o) {
    return o->unk6C->unk10.pos.y;
}

// The object a script function was called on
static inline Struct_80021F3C* fn_thisObject(gmThread* a_thread) {
    return (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
}

// The part of the object a script's function was called on, if it's a table object
static inline Struct_8014AAD8* fn_tablePart(gmThread* a_thread) {
    Struct_80021F3C* o = fn_thisObject(a_thread);
    if (o == 0) {
        return 0;
    }
    if ((unsigned int)o->fn_vt44() != 0x49) {
        return 0;
    }
    return static_cast<Struct_8014AAD8*>(o->unk34);
}

// 0x8014AAD8
Struct_8014AAD8::Struct_8014AAD8() : Struct_8002CE84(0, 4, 0) {
    unk96 = false;
    unk95 = false;
    unk90 = -3.4028235e38f;
    unk70 = 0;
    unk74 = 0.7853982f;
    unk78 = 0;
    unk7C = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk88 = 5.5f;
    unk8C = 0.05f;
    unk94 = false;
}

// 0x8014AC78
Struct_8014AAD8::~Struct_8014AAD8() {
}

// 0x8014ADA0
// Makes the table's part for o from its data
Struct_8014AAD8* fn_8014ADA0(Struct_80021F3C* o, Struct_8014DA88_Data* data) {
    Struct_8014AAD8* part = static_cast<Struct_8014AAD8*>(fn_800959F4(sizeof(Struct_8014AAD8), 0));
    fn_8014DA58(part);
    part->fn_vt10(o);
    part->unk70 = data->unk78;
    part->unk74 = 0.017453292f * data->unk7C;
    part->unk7C = data->unk88;
    part->unk88 = data->unk94;
    part->unk8C = data->unk98;
    fn_8016D12C(data);
    fn_8014D930(lbl_804E6770);
    return part;
}

// 0x8014AE5C
// Whether p is within its reach (across the table)
bool Struct_8014AAD8::fn_8014AE5C(const Struct_80007C74* p) const {
    float dz = unk7C.z - p->z;
    float dx = unk7C.x - p->x;
    return sqrtf(dx * dx + dz * dz) <= unk88;
}

// 0x8014AF74
// Releases it
void Struct_8014AAD8::fn_vt0C() {
    this->~Struct_8014AAD8();
    fn_80095A24(this);
}

// 0x8014AFB8
// The i'th pinball's object (0 if it's gone)
Struct_80021F3C* Struct_8014AAD8::fn_8014AFB8(int i) const {
    Struct_80026CAC* h = unk28.unk0 + i;
    return fn_objectOf(*h);
}

// 0x8014B014
// The i'th pinball's ball part (0 if it has none)
Struct_8016B468* Struct_8014AAD8::fn_8014B014(int i) const {
    Struct_80021F3C* o = fn_8014AFB8(i);
    if (o != 0) {
        Struct_8015C524* part = fn_8014DE5C(o)->fn_80152E80();
        if (part != 0 && part->fn_8015C73C()) {
            Struct_80021F3C* ball = fn_objectOf(part->unk28);
            if (ball != 0) {
                return fn_8016CFF8(ball);
            }
        }
    }
    return 0;
}

// 0x8014B108
// Steps it on by dt: forgets what's gone, drops the pinballs and power-ups that have fallen away,
// and bounces them
void Struct_8014AAD8::fn_vt2C(float dt) {
    unk78 = 0;
    for (Struct_8014B108_Node* n = unk38.unk0; n != 0;) {
        if (fn_getObject(n->unk0) == 0) {
            unk38.fn_erase(n);
        } else {
            fn_step(n);
        }
    }
    if (unk94) {
        if (unk38.fn_count() == 0) {
            unkA8.fn_8006CA64("Complete");
            unk94 = false;
        }
    }
    if (unk90 > -3.4028235e38f) {
        bool done = true;
        for (unsigned int i = 0; i < unk40.unk4; i++) {
            Struct_80021F3C* o = fn_getObject(unk40.unk0[i]);
            if (o != 0 && fn_height(o) < unk90) {
                done = false;
                break;
            }
        }
        if (done) {
            unk90 = -3.4028235e38f;
            unk98.fn_8006CA64("Clear");
        }
    }
    if (unk96) {
        unsigned int i = 0;
        while (i < unk40.unk4) {
            Struct_80021F3C* o = fn_getObject(unk40.unk0[i]);
            if (o == 0 || fn_height(o) > 15.0f) {
                unk40.fn_removeAt(i);
                fn_8014C650(unk50.unk0[i]);
                unk50.fn_removeAt(i);
            } else {
                i++;
            }
        }
        if (unk40.unk4 == 0) {
            unk96 = false;
        }
    }
    fn_8014C9B0(dt);
    unsigned int i = 0;
    while (i < unk60.unk4) {
        if (!fn_8014C6B4(unk60.unk0[i].unk0, unk60.unk0[i].unk4)) {
            fn_8014C650(unk60.unk0[i].unk4);
            unk60.fn_removeAt(i);
        } else {
            i++;
        }
    }
}

// 0x8014B4F0
// Counts a step, and bounces the pinballs off each other on the last one
void Struct_8014AAD8::fn_8014B4F0() {
    if (++unk78 == (int)(unk28.unk4 * 2)) {
        fn_8014B52C();
    }
}

// 0x8014B52C
// Bounces each pair of pinballs that will meet
void Struct_8014AAD8::fn_8014B52C() {
    for (int i = 0; i < unk28.unk4; i++) {
        Struct_8016B468* ballA = fn_8014B014(i);
        if (ballA == 0 || !ballA->fn_8016B780()) {
            continue;
        }
        for (int j = i + 1; j < unk28.unk4; j++) {
            Struct_8016B468* ballB = fn_8014B014(j);
            if (ballB == 0 || !ballB->fn_8016B780()) {
                continue;
            }
            Struct_800059D4 posA;
            Struct_800059D4 stepA;
            Struct_800059D4 posB;
            Struct_800059D4 stepB;
            ballA->fn_8016BEB0(&posA, &stepA);
            ballB->fn_8016BEB0(&posB, &stepB);
            float tA;
            float tB;
            if (fn_8014C2D4(&posA, &stepA, &posB, &stepB, &tA, &tB, ballA->unk218, ballB->unk218) != 0) {
                continue;
            }
            // The angle between the two directions
            float dot = fn_dot(stepA, stepB);
            float lenA = sqrtf(fn_dot(stepA, stepA));
            float lenB = sqrtf(stepB.fn_lengthSq());
            float cosine = fn_clamp((dot / lenA) / lenB, -1.0f, 1.0f);
            float angle = acos(cosine);
            bool movingA = ballA->fn_8016BCB0(&stepA, tA);
            bool movingB = ballB->fn_8016BCB0(&stepB, tB);
            if (3.1415927f - angle <= unk74 && movingA && movingB) {
                Struct_800059D4 contact = posA + stepA * tA;
                Struct_80021F3C* objA = fn_8014AFB8(i);
                Struct_80021F3C* objB = fn_8014AFB8(j);
                fn_8014DE5C(objA)->fn_8015899C(ballA, fn_8014DE5C(objB), ballB, contact, tA,
                                               tB);
            }
            if (movingA) {
                ballA->fn_8016BCFC(tA);
            }
            if (movingB) {
                ballB->fn_8016BCFC(tB);
            }
        }
    }
}

// 0x8014BB70
// Switches it on
bool Struct_8014AAD8::fn_vt14() {
    return true;
}

// 0x8014BB78
void Struct_8014AAD8::fn_vt18() {
}

// Puts in nearest and best the object of list closest to p, if one is closer than best
static inline void fn_nearestIn(const Struct_8014B108_List& list, const Struct_80007C74& p,
                                Struct_80021F3C*& nearest, float& best) {
    for (Struct_8014B108_Node* n = list.unk0; n != 0; fn_step(n)) {
        Struct_80021F3C* o = fn_getObject(n->unk0);
        float distSq = (p - fn_posOf(o)).fn_lengthSq();
        if (distSq < best) {
            nearest = o;
            best = distSq;
        }
    }
}

// 0x8014BB7C
// The power-up nearest p
Struct_80021F3C* Struct_8014AAD8::fn_8014BB7C(const Struct_80007C74* p) const {
    Struct_80021F3C* nearest = 0;
    float best = 3.4028235e38f;
    fn_nearestIn(unk38, *p, nearest, best);
    return nearest;
}

// 0x8014BC34
// The pinball nearest p (or farthest from it), leaving out the one with the handle exclude
Struct_80021F3C* Struct_8014AAD8::fn_8014BC34(const Struct_80007C74* p, Struct_80026CAC exclude, bool far) const {
    float best = far ? 0.0f : 3.4028235e38f;
    Struct_80021F3C* found = 0;
    for (int i = 0; i < unk28.unk4; i++) {
        Struct_80026CAC* h = unk28.unk0 + i;
        if (h->unk0 != exclude.unk0) {
            if (!fn_80170D08(this, unk28.unk0[i], 0)) {
                Struct_80021F3C* o = fn_8014AFB8(i);
                if (fn_8014DE64(o)) {
                    float distSq = (*p - fn_posOf(o)).fn_lengthSq();
                    if (far ? distSq >= best : distSq <= best) {
                        found = o;
                        best = distSq;
                    }
                }
            }
        }
    }
    return found;
}

// 0x8014BDCC
// Collects the collision objects of the pinballs that can be hit, leaving out exclude
void Struct_8014AAD8::fn_8014BDCC(Struct_80009A94<Struct_80009DAC*>* out, Struct_80026CAC exclude) const {
    out->fn_resize(4);
    out->fn_resize(0);
    for (unsigned int i = 0; i < unk28.unk4; i++) {
        Struct_80026CAC* h = unk28.unk0 + i;
        if (h->unk0 != exclude.unk0) {
            Struct_80021F3C* o = fn_objectOf(unk28.unk0[i]);
            if (fn_8014DE5C(o)->fn_80151280()) {
                Struct_80009DAC* collision = o->unk2C->unk14;
                out->fn_80009A94(collision);
            }
        }
    }
}

// 0x8014BF10
// Adds a pinball
void Struct_8014AAD8::fn_8014BF10(Struct_80021F3C* o) {
    if (o != 0) {
        unk28.fn_80009A94(o->unk58);
        if (fn_8014DE5C(o) != 0) {
            fn_8014DE5C(o)->fn_80158D14(&unk7C);
        }
    }
}

// 0x8014BFA4
// Makes a power-up from the object named for the pinballs, and gives it its target
bool Struct_8014AAD8::fn_8014BFA4(Struct_80026CAC h) {
    if (unk70 == 0) {
        return false;
    }
    Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_vt48(unk70, 0, Struct_80023F8C::unk4->unk60[0]->unk2C->unk8, true);
    if (o == 0) {
        return false;
    }
    Struct_8014DEFC* part = static_cast<Struct_8014DEFC*>(o->unk34);
    part->fn_8014E9DC(&h);
    part->unk70 = 15.0f + fn_height(o);
    return true;
}

// 0x8014C058
// Makes a power-up of the type (1 force, 2 length) at p
bool Struct_8014AAD8::fn_8014C058(const Struct_80007C74* p, int type) {
    Struct_80030D80* collision;
    Struct_80021F3C* o = 0;
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    const char* layer = self->unk60[0]->unk2C->unk8;
    switch (type) {
    case 1:
        o = self->unk50->fn_vt48("PowerUpForce", 0, layer, true);
        break;
    case 2:
        o = self->unk50->fn_vt48("PowerUpLength", 0, layer, true);
        break;
    }
    if (o != 0) {
        Struct_80031DC8* mover = o->unk28;
        collision = o->unk2C;
        Struct_80007C74 ground = fn_8014CC98(*p);
        if (collision != 0 && mover != 0 && mover->fn_vt4C() == 1) {
            Struct_80031DC8_Matrix m = o->fn_matrix();
            m.pos.x = p->x;
            m.pos.y = p->y;
            m.pos.z = p->z;
            m.flags &= 0xFFFDFFFF;
            RwFrameTransform(o->unk6C, &m, 0);
            collision->fn_vt20(false);
            collision->unk14->fn_80009F0C(p);
            collision->fn_vt20(true);
            unk38.fn_add(o->unk58);
            return true;
        }
    }
    return false;
}

// 0x8014C2D4
// Whether two moving spheres meet: where along each one's move they do (0-1), and 0 if both
// are within it, 1 if not, 2 if they don't touch
int fn_8014C2D4(const Struct_800059D4* p0, const Struct_800059D4* v0, const Struct_800059D4* p1, const Struct_800059D4* v1,
                float* t0, float* t1, float r0, float r1) {
    Struct_800059D4 end0 = *p0 + *v0;
    Struct_800059D4 end1 = *p1 + *v1;
    float t;
    Struct_800059D4 hit;
    if (fn_80013784(r0, p0, &end0, p1, &end1, &t, &hit)) {
        *t0 = t;
        Struct_800059D4 dir = *v1;
        float len = sqrtf(dir.fn_lengthSq());
        if (len == 0.0f) {
            dir.x = dir.y = dir.z = 0.0f;
        } else {
            float s = 1.0f / len;
            dir.x *= s;
            dir.y *= s;
            dir.z *= s;
        }
        hit -= dir * r1;
        Struct_800059D4 step = end1 - *p1;
        Struct_800059D4 rel = hit - *p1;
        *t1 = fn_dot(step, rel) / step.fn_lengthSq();
        if (*t0 >= 0.0 && *t0 <= 1.0 && *t1 >= 0.0 && *t1 <= 1.0) {
            return 0;
        }
        return 1;
    }
    return 2;
}

// 0x8014C5AC
// Tells every power-up it's been cleared
void Struct_8014AAD8::fn_8014C5AC() {
    unk94 = true;
    for (Struct_8014B108_Node* n = unk38.unk0; n != 0; fn_step(n)) {
        Struct_80021F3C* o = fn_getObject(n->unk0);
        if (o != 0) {
            fn_800DA790(o, "OnClearPowerup");
        }
    }
}

// 0x8014C650
// Lets go of the object with the handle h
void Struct_8014AAD8::fn_8014C650(Struct_80026CAC h) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        o->fn_vt20();
    }
}

// 0x8014C6B4
// Drops the power-up a towards the pinball it fell on b (false once it's done), fading out
bool Struct_8014AAD8::fn_8014C6B4(Struct_80026CAC a, Struct_80026CAC b) {
    Struct_80021F3C* oa = fn_findObject(a);
    Struct_80021F3C* ob = fn_findObject(b);
    if (oa == 0 || ob == 0) {
        return false;
    }
    float drop = oa->unk6C->unk10.pos.y - ob->unk6C->unk10.pos.y;
    float scale = fn_8019B0E4(drop, 0.0f, 15.0f, 1.0f, 0.3f);
    Struct_80031DC8_Matrix m = ob->unk6C->unk10;
    Struct_80007C74 pos(m.pos.x, m.pos.y, m.pos.z);
    fn_80094B58((Struct_80007BC8*)&m, 0);
    // Scales the whole matrix, a column at a time
    m.up.x *= scale;
    m.right.x *= scale;
    m.at.x *= scale;
    m.pos.x *= scale;
    m.right.y *= scale;
    m.up.y *= scale;
    m.at.y *= scale;
    m.pos.y *= scale;
    m.right.z *= scale;
    m.up.z *= scale;
    m.at.z *= scale;
    m.pos.z *= scale;
    m.pos.x = pos.x;
    m.pos.y = pos.y;
    m.pos.z = pos.z;
    RwMatrixOptimize(&m, 0);
    m.flags &= 0xFFFDFFFF;
    RwFrameTransform(ob->unk6C, &m, 0);
    float fade = 1.0f - fn_clamp(drop / 15.0f, 0.0f, 1.0f);
    unsigned char rgba[4] = {255, 255, 255, 0};
    rgba[3] = (unsigned char)(255.0f * fade);
    ob->unk38->fn_vt4C(true, rgba);
    return true;
}

// 0x8014C9B0
// Signals the script when the objects waiting to land have
void Struct_8014AAD8::fn_8014C9B0(float dt) {
    if (unk95) {
        bool moving = false;
        for (unsigned int i = 0; i < unk40.unk4; i++) {
            Struct_80021F3C* o = fn_getObject(unk40.unk0[i]);
            if (o != 0) {
                RwFrame* frame = o->unk6C;
                Struct_80031DC8_Pos p = o->unk28->fn_vt78();
                float dx, dy, dz;
                dz = p.z - frame->unk10.pos.z;
                dy = p.y - frame->unk10.pos.y;
                dx = p.x - frame->unk10.pos.x;
                if (fn_height(o) < unk8C + lbl_804E5978 && fn_variable(o, lbl_803890F0, 0) == 0) {
                    o->unk24->fn_80047530(lbl_803890F0, 1);
                    fn_800DA790(o, "OnLand");
                }
                float speed = sqrtf(dx * dx + dy * dy + dz * dz);
                if (speed > 0.000001f || fn_height(o) > unk8C + lbl_804E5978) {
                    moving = true;
                }
            }
        }
        if (!moving) {
            unk95 = false;
            unkB8.fn_8006CA64("Done");
        }
    }
}

// Dummy, not in the game: the linker stripped whatever used this string. What it did is unknown.
static const char* dummy() {
    return "OnCollect";
}

// 0x8014CC50
// The plane of the view
static Struct_8000DCDC fn_8014CC50() {
    return fn_8010CF2C(lbl_804E6A20->fn_first());
}

// How far along dir from p the plane is (false if the line runs along it)
static inline bool fn_intersect(const Struct_8000DCDC& plane, const Struct_80007C74& p,
                                const Struct_80007C74& dir, float& t) {
    float d = fn_dot(plane.unk0, dir);
    if (fabsf(d) < 1e-6f) {
        return false;
    }
    t = -((fn_dot(plane.unk0, p) - plane.unkC) / d);
    return true;
}

// 0x8014CC98
// Where a vertical line through p meets the plane of the view (at most 25 above p)
Struct_80007C74 fn_8014CC98(const Struct_80007C74& p) {
    Struct_8000DCDC plane = fn_8014CC50();
    float up;
    if (!fn_intersect(plane, p, Struct_80007C74(0.0f, 1.0f, 0.0f), up)) {
        up = 25.0f;
    } else if (up >= 25.0f) {
        up = 25.0f;
    }
    return Struct_80007C74(p.x, p.y + up, p.z);
}

// 0x8014CD9C
// ClearAllPowerUps(): tells every power-up it's been cleared; returns the signal for when they have
int fn_8014CD9C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8014AAD8* part = fn_tablePart(a_thread);
    if (part != 0) {
        part->fn_8014C5AC();
        a_thread->PushUser(part->unkA8.fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8014CE98
// GetPinballCount(): how many pinballs there are waiting to drop
int fn_8014CE98(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8014AAD8* part = fn_tablePart(a_thread);
    if (part != 0) {
        a_thread->PushInt(part->unk40.unk4);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8014CF78
// RegisterPowerUp(object): puts the object on the list of power-ups
int fn_8014CF78(gmThread* a_thread) {
    Struct_8014AAD8* part = fn_tablePart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    if (o != 0) {
        part->unk38.fn_add(o->unk58);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8014D0CC
// CreatePowerUp(position, type): makes a power-up at the position
int fn_8014D0CC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, p, 0);
    GM_CHECK_INT_PARAM(type, 1);
    Struct_8014AAD8* part = fn_tablePart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (!part->fn_8014C058(p, type)) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// Takes off parent the children that have a group of their own; returns the last one's handle (an
// empty one if there are none)
static inline const Struct_80026CAC& fn_takeChild(Struct_80021F3C* parent) {
    Struct_80026CAC child;
    for (Struct_8002CF54* c = parent->fn_80022E30()->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
        if (c->fn_80023F9C()->unk68 != 0) {
            c->fn_8002D3D4();
            child = c->fn_80023F9C()->unk58;
        }
    }
    return child;  //! @bug: returns a reference to a local (a guess: the game shows no fault here)
}

// Copies v to out
static inline void fn_copy(Struct_80007C74& out, Struct_80007C74 v) {
    out.x = v.x;
    out.y = v.y;
    out.z = v.z;
}

// The larger of a and b
static inline float fn_max(const float& a, const float& b) {
    if (a > b) {
        return a;
    }
    return b;
}

// 0x8014D1D4
// RegisterPinball(object): puts the object on the list of pinballs waiting to drop, takes the
// object it carries off it, and starts it falling from above the table
int fn_8014D1D4(gmThread* a_thread) {
    Struct_8014AAD8* part = fn_tablePart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    if (o != 0) {
        Struct_80026CAC pinball = o->unk58;
        part->unk40.fn_80009A94(pinball);
        Struct_80021F3C* parent = fn_getObject(pinball);
        const Struct_80026CAC& child = fn_takeChild(parent);
        part->unk50.fn_80009A94(child);
        Struct_8014D960_Pair pair;
        pair.unk0 = pinball;
        pair.unk4 = child;
        part->unk60.fn_80009A94(pair);
        Struct_80007C74 top;
        fn_copy(top, fn_8014CC98(reinterpret_cast<const Struct_80007C74&>(o->unk6C->unk10.pos)));
        top.y += 5.0f;
        static const float minHeight = 15.0f;
        top.y = fn_max(minHeight, top.y);
        Struct_80031DC8_Matrix m = o->fn_matrix();
        m.pos.x = top.x;
        m.pos.y = top.y;
        m.pos.z = top.z;
        lbl_804E67C8->fn_8005F8B8(o, o->unk60[0], &m);
        o->unk24->fn_80047530(lbl_803890F0, 0);
        part->fn_8014C6B4(o->unk58, child);
        part->unk95 = true;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8014D60C
// WaitForPinballsToSettle(): returns the signal for when they have
int fn_8014D60C(gmThread* a_thread) {
    Struct_8014AAD8* part = fn_tablePart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    part->unk95 = true;
    a_thread->PushUser(part->unkB8.fn_8006CA14());
    return GM_OK;
}

// 0x8014D708
// DestroyRegisteredPinballs(height): starts letting go of the pinballs that go below the height;
// returns the signal for when they have
int fn_8014D708(gmThread* a_thread) {
    Struct_8014AAD8* part = fn_tablePart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(height, 0);
    part->unk96 = true;
    part->unk90 = height;
    for (unsigned int i = 0; i < part->unk40.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(part->unk40.unk0[i]);
        if (o != 0) {
            part->fn_8014BFA4(o->unk58);
        }
    }
    a_thread->PushUser(part->unk98.fn_8006CA14());
    return GM_OK;
}

// 0x8014D930
// Registers the scripts' functions for the table (on the game objects' type)
void fn_8014D930(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039C920, 7);
}

gmFunctionEntry lbl_8039C920[] = {
    {"GL_CreatePowerUp", fn_8014D0CC},
    {"GL_RegisterPowerUp", fn_8014CF78},
    {"GL_RegisterPinball", fn_8014D1D4},
    {"GL_WaitForPinballsToSettle", fn_8014D60C},
    {"GL_DestroyRegisteredPinballs", fn_8014D708},
    {"GL_ClearAllPowerUps", fn_8014CD9C},
    {"GL_GetPinballCount", fn_8014CE98},
};
