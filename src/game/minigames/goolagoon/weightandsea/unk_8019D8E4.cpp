// Weight & Sea: The lifter, the lifting machine's part: it takes the weights of a load out on the
// two ends of the bar, lifts them or drops them, and calls the scripts as it does, with its script
// functions. The file name and the names in it are made up.

#include "game/minigames/goolagoon/weightandsea/unk_8019D8E4.h"
#include "game/players/unk_800BE874.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/goolagoon/weightandsea/unk_801A23D0.h"
#include "game/unk_ids.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"

inline Struct_80007C74::Struct_80007C74() {}

// The lifter part of o (0 if it isn't a lifting machine)
static inline Struct_8019D448* fn_getLifter(Struct_80021F3C* o)
{
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x5E) {
        return 0;
    }
    return static_cast<Struct_8019D448*>(o->unk34);
}

// Clears b if what's on the bar doesn't start the i'th load out
inline void Struct_8019D448::fn_compare(int i, bool& b) const
{
    int j;
    if (unk3D4[0] != 0) {
        j = strlen(unk3D4);
        int n = j;
        if (n <= (int)strlen(unk3EC[i].unk0)) {
            for (j = 0; j < n; j++) {
                if (unk3D4[j] != unk3EC[i].unk0[j]) {
                    b = false;
                    break;
                }
            }
        } else {
            b = false;
        }
    }
    if (unk3D9[0] != 0 && b) {
        j = strlen(unk3D9);
        int n = j;
        if (n <= (int)strlen(unk3EC[i].unk5)) {
            for (j = 0; j < n; j++) {
                if (unk3D9[j] != unk3EC[i].unk5[j]) {
                    b = false;
                    break;
                }
            }
        } else {
            b = false;
        }
    }
}

// How many load outs are left
static inline int fn_countLeft(const Struct_8019D448* p)
{
    int n = 0;
    for (int i = 0; i < 10; i++) {
        if (p->unk3EC[i].unk10) {
            n++;
        }
    }
    return n;
}

static inline bool fn_anyLeft(const Struct_8019D448* p)
{
    bool any = false;
    for (int i = 0; i < 10; i++) {
        if (p->unk3EC[i].unk10) {
            any = true;
            break;
        }
    }
    return any;
}

// Whether there's still a weight to lift and the game goes on
static inline bool fn_canGoOn(Struct_8019D448* p)
{
    return fn_anyLeft(p) && p->unk3E8;
}

// Takes the last weight off the first or the second end
static inline void fn_throwOff0(Struct_8019D448* p)
{
    Struct_80021F3C* station = fn_getObject(p->unk3C4);
    if (station != 0 && station->fn_vt44() == 0x5F) {
        static_cast<Struct_801A23A8*>(station->unk34)->fn_801A306C(p->fn_object(), p->unk3B4);
    }
    if (strlen(p->unk3D4) != 0) {
        p->unk3D4[strlen(p->unk3D4) - 1] = 0;
        p->unk3CC[0]--;
    }
}

static inline void fn_throwOff1(Struct_8019D448* p)
{
    Struct_80021F3C* station = fn_getObject(p->unk3C4);
    if (station != 0 && station->fn_vt44() == 0x5F) {
        static_cast<Struct_801A23A8*>(station->unk34)->fn_801A306C(p->fn_object(), p->unk3B8);
    }
    if (strlen(p->unk3D9) != 0) {
        p->unk3D9[strlen(p->unk3D9) - 1] = 0;
        p->unk3CC[1]--;
    }
}

// Takes all the weights off
static inline void fn_throwOffAll(Struct_8019D448* p, Struct_80021F3C* o)
{
    Struct_80021F3C* station = fn_findObject(p->unk3C4);
    if (station != 0 && station->fn_vt44() == 0x5F) {
        static_cast<Struct_801A23A8*>(station->unk34)->fn_801A2FF0(o);
    }
    p->unk3CC[1] = 0;
    p->unk3CC[0] = 0;
    p->unk3D4[0] = 0;
    p->unk3D9[0] = 0;
}

// Keeps the animation a playing on anim
static inline void fn_play(Struct_8001CAB8& c, Struct_8001DA18* anim, Struct_8001C9D4* a)
{
    c.fn_8001CE00(anim);
    a->unkC = 1.0f;
    c.fn_8001CE54();
}

// Starts it
static inline void fn_start(Struct_8001CAB8& c, Struct_8001DA18* anim, Struct_8001C9D4* a)
{
    c.fn_8001CE00(anim);
    c.fn_8001D09C(0.01f);
    a->unkC = 1.0f;
    c.fn_8001CE54();
}

// How far through its animation a is (0 if it isn't playing one)
static inline float fn_getPhase(Struct_8001C9D4* a)
{
    return a->unk4 != 0 ? a->unk4->fn_phase() : 0.0f;
}

// Back to idling: the mover (o's) is free again
static inline void fn_stop(Struct_8019D448* p, Struct_80021F3C* o)
{
    Struct_80031DC8* mover = o->unk28;
    if (p->unk39C != 0) {
        mover->fn_vt64(0);
        mover->fn_vt54(0);
        p->unk39C = 0;
    }
}

static inline void fn_stop(Struct_8019D448* p)
{
    fn_stop(p, p->fn_object());
}

static inline void fn_setAnim(Struct_8001C9D4& a, int flags, const char* name)
{
    a.unk14 = flags;
    a.unk28 = name;
}

// Pushes o along d, the way to it from a point, until it's r away from there
static inline void fn_pushAway(Struct_80021F3C* o, Struct_80007C74& d, float r)
{
    float len = sqrtf(d.fn_lengthSq());
    if (len < r && len > 1e-6f) {
        d *= 1.0f / len;
        d *= r - len;
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
        if (mover != 0) {
            mover->fn_vt118(&d, true);
        }
    }
}

// Makes a lifter, idle, with a random number from 0 to 9. Inlined everywhere
Struct_8019D448::Struct_8019D448() : unk3A0(0), unk3A4(0), unk3A8(0), unk3AC(0), unk3B0(0)
{
    unk39C = 0;
    unk3CC[1] = 0;
    unk3CC[0] = 0;
    unk3D4[0] = 0;
    unk3D9[0] = 0;
    unk3E0 = rand() % 10;
    unk3E4 = 0;
    unk3E8 = true;
}

// 0x8019D8E4
Struct_8019D448::~Struct_8019D448()
{
}

// 0x8019D968
Struct_8019D448* fn_8019D968(Struct_80021F3C* o, Struct_8019D448_Data* data)
{
    Struct_8019D448* p = (Struct_8019D448*)fn_800959F4(sizeof(Struct_8019D448), 0);
    new (p) Struct_8019D448;
    p->fn_vt10(o);
    p->fn_8019DAE0(data);
    p->unk3C0 = data->unkC4;
    p->unk3B4 = data->unkC8;
    p->unk3B8 = data->unkCC;
    p->unk3BC = data->unkD0;
    p->unk3C8 = data->unkD4;
    fn_801A235C(lbl_804E6770);
    return p;
}

// 0x8019DAE0
void Struct_8019D448::fn_8019DAE0(Struct_8019D448_Data* data)
{
    fn_800BF7F4();
    Struct_80031DC8* mover = fn_object()->unk28;
    if (mover != 0 && mover->fn_vt4C() == 3) {
        fn_object()->unk28->fn_vt64(9);
        unk144 = static_cast<Struct_800331EC*>(fn_object()->unk28)->fn_vt94();
        static_cast<Struct_800331EC*>(fn_object()->unk28)->fn_vt98(0.0f);
    }
    memcpy(&unk140, &data->unk78, sizeof(unk140));
    unk40 = data->unkB8;
}

// 0x8019DBB0
void Struct_8019D448::fn_vt0C()
{
    this->~Struct_8019D448();
    fn_80095A24(this);
}

// 0x8019DBF4
bool Struct_8019D448::fn_vt14()
{
    bool b = Struct_800BE874::fn_vt14();
    Struct_80021F3C* station = fn_object()->unk50->fn_8005E4E0(unk3C0);
    if (station != 0 && station->fn_vt44() == 0x5F) {
        unk3C4 = station;
    }
    return b;
}

// 0x8019DC74
void Struct_8019D448::fn_vt2C(float dt)
{
    fn_8019DD88();
    switch (unk39C) {
    case 0:
        fn_8019DD40(dt);
        break;
    case 1:
        fn_8019E760(dt);
        break;
    case 2:
        fn_8019E7A8(dt);
        break;
    case 3:
        fn_8019E934(dt);
        break;
    case 4:
        fn_8019F2D0(dt);
        break;
    }
    fn_vt70(dt);
}

// 0x8019DD40
void Struct_8019D448::fn_8019DD40(float dt)
{
    fn_play(unk68, fn_object()->unk30, &unk4B4[0]);
}

// Sets any if some load out can still be made without the last TRIM0 and TRIM1 weights on the ends
// (a macro as the uses share i, j, n and b)
#define CHECK_LOAD_OUTS(TRIM0, TRIM1)                         \
    for (i = 0; i < 10; i++) {                                \
        b = unk3EC[i].unk10;                                  \
        if (b) {                                              \
            if (unk3D4[0] != 0) {                             \
                n = strlen(unk3D4) - (TRIM0);                 \
                if (n <= (int)strlen(unk3EC[i].unk0)) {       \
                    for (j = 0; j < n; j++) {                 \
                        if (unk3D4[j] != unk3EC[i].unk0[j]) { \
                            b = false;                        \
                            break;                            \
                        }                                     \
                    }                                         \
                } else {                                      \
                    b = false;                                \
                }                                             \
            }                                                 \
            if (unk3D9[0] != 0 && b) {                        \
                n = strlen(unk3D9) - (TRIM1);                 \
                if (n <= (int)strlen(unk3EC[i].unk5)) {       \
                    for (j = 0; j < n; j++) {                 \
                        if (unk3D9[j] != unk3EC[i].unk5[j]) { \
                            b = false;                        \
                            break;                            \
                        }                                     \
                    }                                         \
                } else {                                      \
                    b = false;                                \
                }                                             \
            }                                                 \
            if (b) {                                          \
                any = true;                                   \
                break;                                        \
            }                                                 \
        }                                                     \
    }

// 0x8019DD88
void Struct_8019D448::fn_8019DD88()
{
    Struct_80021F3C* o = fn_object();
    if (fn_countLeft(this) > 0) {
        int i;
        bool any = false;
        int j;
        int n;
        bool b;
        CHECK_LOAD_OUTS(0, 0);
        if (!any) {
            if (unk3E4 == 0) {
                CHECK_LOAD_OUTS(1, 0);
                if (any) {
                    fn_throwOff0(this);
                } else {
                    CHECK_LOAD_OUTS(0, 1);
                    if (any) {
                        fn_throwOff1(this);
                    } else {
                        fn_throwOffAll(this, o);
                    }
                }
            } else {
                CHECK_LOAD_OUTS(0, 1);
                if (any) {
                    fn_throwOff1(this);
                } else {
                    CHECK_LOAD_OUTS(1, 0);
                    if (any) {
                        fn_throwOff0(this);
                    } else {
                        fn_throwOffAll(this, o);
                    }
                }
            }
        }
    }
}

// 0x8019E760
void Struct_8019D448::fn_8019E760(float dt)
{
    fn_play(unk68, fn_object()->unk30, &unk4B4[0]);
}

// 0x8019E7A8
void Struct_8019D448::fn_8019E7A8(float dt)
{
    Struct_8001DA18* anim = fn_object()->unk30;
    switch (unk3A0) {
    case 0:
        fn_start(unk68, anim, &unk4B4[1]);
        unk3A0 = 1;
        break;
    case 1:
        fn_play(unk68, anim, &unk4B4[1]);
        if (fn_getPhase(&unk4B4[1]) > 0.975f) {
            unk3A0 = 2;
        }
        break;
    case 2:
        fn_play(unk68, anim, &unk4B4[2]);
        break;
    default:
        fn_play(unk68, anim, &unk4B4[0]);
        fn_stop(this);
        break;
    }
}

// 0x8019E90C
bool Struct_8019D448::fn_8019E90C()
{
    if (unk39C == 2 && unk3A0 == 2) {
        return true;
    }
    return false;
}

// 0x8019E934
void Struct_8019D448::fn_8019E934(float dt)
{
    Struct_8001DA18* anim;
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    anim = o->unk30;
    if (unk3A8 == 0) {
        fn_stop(this, o);
        return;
    }
    switch (unk3A4) {
    case 0:
        unk68.fn_8001CE00(anim);
        unk68.fn_8001D09C(0.01f);
        unk3A8->unkC = 1.0f;
        unk68.fn_8001CE54();
        unk3A4 = 1;
        break;
    case 1:
        unk68.fn_8001CE00(anim);
        unk3A8->unkC = 1.0f;
        unk68.fn_8001CE54();
        if (fn_getPhase(unk3A8) > 0.975f) {
            int i = fn_801A0AE4();
            if (i >= 0) {
                unk3EC[i].unk10 = false;
            }
            if (fn_canGoOn(this)) {
                fn_throwOffAll(this, o);
            }
            fn_play(unk68, anim, &unk4B4[0]);
            fn_stop(this);
            fn_801A1738("OnEndLift");
            unk3E0 = rand() % 10;
        }
        break;
    default:
        fn_play(unk68, anim, &unk4B4[0]);
        fn_stop(this);
        break;
    }
}

// 0x8019ED00
void Struct_8019D448::fn_8019ED00(float x, float y, float rangeX, float rangeY)
{
    float dx = x - 0.5f;
    float dy = y - 0.5f;
    if (fabsf(dx) < rangeX && fabsf(dy) < rangeY) {
        if (unk39C != 3) {
            unk3A4 = 0;
            unk39C = 3;
        }
        if (fabsf(dx) < rangeX / 2.0f && fabsf(dy) < rangeY / 2.0f) {
            unk3A8 = &unk4B4[3];
        } else if (fabsf(dx) > fabsf(dy)) {
            unk3A8 = &unk4B4[4];
        } else if (fabsf(dx) > fabsf(dy)) {  // (the same test again)
            unk3A8 = &unk4B4[5];
        } else if (fn_randRange(0.0f, 1.0f) > 0.5f) {
            unk3A8 = &unk4B4[4];
        } else {
            unk3A8 = &unk4B4[5];
        }
    } else {
        if (unk39C != 4) {
            unk3AC = 0;
            unk39C = 4;
        }
        if (dx > rangeX) {
            if (dy > rangeY) {
                unk3B0 = &unk4B4[8];
            } else if (dy < -rangeY) {
                unk3B0 = &unk4B4[12];
            } else {
                unk3B0 = &unk4B4[6];
            }
        } else if (dx < -rangeX) {
            if (dy > rangeY) {
                unk3B0 = &unk4B4[13];
            } else if (dy < -rangeY) {
                unk3B0 = &unk4B4[11];
            } else {
                unk3B0 = &unk4B4[9];
            }
        } else {
            if (dy > rangeY) {
                unk3B0 = &unk4B4[7];
            } else if (dy < -rangeY) {
                unk3B0 = &unk4B4[10];
            }
        }
    }

    Struct_8004729C* script = fn_object()->unk24;
    if (script != 0) {
        if (gmCallScript::BeginObject("OnStartLift", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)fn_object();
            gmCallScript::AddParamInt(fn_801A0AE4());
            Struct_8001C9D4* a = unk39C == 3 ? unk3A8 : unk3B0;
            if (a != 0) {
                gmCallScript::AddParamString(a->unk28.fn_80069074());
            } else {
                gmCallScript::AddParamString("");
            }
            int kind = 0;
            if (a == &unk4B4[3]) {
                kind = 3;
            } else if (a == &unk4B4[4] || a == &unk4B4[5]) {
                kind = 2;
            } else if (a == &unk4B4[6] || a == &unk4B4[7] || a == &unk4B4[8] ||
                       a == &unk4B4[9] || a == &unk4B4[10]) {
                kind = 1;
            }
            gmCallScript::AddParamInt(kind);
            gmCallScript::End();
        }
    }
}

// 0x8019F2D0
void Struct_8019D448::fn_8019F2D0(float dt)
{
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8001DA18* anim = o->unk30;
    if (unk3B0 == 0) {
        fn_play(unk68, anim, &unk4B4[0]);
        fn_stop(this);
        return;
    }
    switch (unk3AC) {
    case 0:
        unk68.fn_8001CE00(anim);
        unk68.fn_8001D09C(0.01f);
        unk3B0->unkC = 1.0f;
        unk68.fn_8001CE54();
        unk3AC = 1;
        break;
    case 1:
        unk68.fn_8001CE00(anim);
        unk3B0->unkC = 1.0f;
        unk68.fn_8001CE54();
        if (fn_getPhase(unk3B0) > 0.975f) {
            fn_throwOffAll(this, o);
            fn_play(unk68, anim, &unk4B4[0]);
            fn_stop(this);
            fn_801A1738("OnEndLift");
            unk3E0 = rand() % 10;
        }
        break;
    default:
        fn_play(unk68, anim, &unk4B4[0]);
        fn_stop(this);
        break;
    }
}

// 0x8019F5C0
void Struct_8019D448::fn_vt58()
{
    fn_setAnim(unk4B4[0], 2, "Idle");
    fn_setAnim(unk4B4[1], 8, "ToReady");
    unk4B4[1].unk1C = 0.5f;
    fn_setAnim(unk4B4[2], 2, "Ready");
    fn_setAnim(unk4B4[3], 8, "PerfectLift");
    unk4B4[3].unk1C = 0.5f;
    fn_setAnim(unk4B4[4], 8, "WobblyLiftL");
    unk4B4[4].unk1C = 0.5f;
    fn_setAnim(unk4B4[5], 8, "WobblyLiftR");
    unk4B4[5].unk1C = 0.5f;
    fn_setAnim(unk4B4[6], 8, "HighFailL");
    unk4B4[6].unk1C = 0.5f;
    fn_setAnim(unk4B4[7], 8, "HighFailR");
    unk4B4[7].unk1C = 0.5f;
    fn_setAnim(unk4B4[8], 8, "MediumFail");
    unk4B4[8].unk1C = 0.5f;
    fn_setAnim(unk4B4[9], 8, "MediumFailL");
    unk4B4[9].unk1C = 0.5f;
    fn_setAnim(unk4B4[10], 8, "MediumFailR");
    unk4B4[10].unk1C = 0.5f;
    fn_setAnim(unk4B4[11], 8, "LowFail");
    unk4B4[11].unk1C = 0.5f;
    fn_setAnim(unk4B4[12], 8, "LowFailL");
    unk4B4[12].unk1C = 0.5f;
    fn_setAnim(unk4B4[13], 8, "LowFailR");
    unk4B4[13].unk1C = 0.5f;
}

// 0x8019F7D0
void Struct_8019D448::fn_vt5C(Struct_8001C9D4* s, const char* event)
{
    Struct_800BE874::fn_vt5C(s, event);
    if (unk39C == 3 || unk39C == 4) {
        if (event != 0 && s != 0) {
            fn_801A1968("HandleAnimEvent", s->unk28.fn_80069074(), event);
        }
    }
}

// 0x8019F854
int Struct_8019D448::fn_8019F854(Struct_80021F3C* o)
{
    Struct_80007C74 end0;
    Struct_80007C74 end1;
    fn_801A1314(&end0, &end1, 0);
    Struct_80007C74 pos(o->unk6C->unk10.pos);
    end0 -= pos;
    end0.y = 0.0f;
    if (sqrtf(end0.fn_lengthSq()) < unk3C8) {
        return 1;
    }
    end1 -= pos;
    end1.y = 0.0f;
    if (sqrtf(end1.fn_lengthSq()) < unk3C8) {
        return 2;
    }
    return 0;
}

// 0x8019FAFC
int Struct_8019D448::fn_8019FAFC(Struct_80021F3C* o)
{
    if (!fn_object()->Struct_8006440C::unk10) {
        return -1;
    }
    Struct_80007C74 end0;
    Struct_80007C74 end1;
    fn_801A1314(&end0, &end1, 0);
    Struct_80007C74 pos(o->unk6C->unk10.pos);
    end0 -= pos;
    end0.y = 0.0f;
    end1 -= pos;
    end1.y = 0.0f;
    float d0 = sqrtf(end0.fn_lengthSq());
    float d1 = sqrtf(end1.fn_lengthSq());
    return d0 < d1 ? 1 : 2;
}

// 0x8019FDA4
void Struct_8019D448::fn_8019FDA4(int end, Struct_80007C74* pos, Struct_80007C74* bar)
{
    Struct_80007C74 end0;
    Struct_80007C74 end1;
    Struct_80007C74 mid;
    fn_801A1314(&end0, &end1, &mid);
    if (end == 2) {
        *pos = end1;
    } else {
        *pos = end0;
    }
    *bar = mid;
}

// 0x8019FE48
void Struct_8019D448::fn_8019FE48(Struct_80021F3C* o, Struct_80021F3C* from, int end)
{
    Struct_80007C74 end0;
    Struct_80007C74 end1;
    Struct_80007C74 mid;
    fn_801A1314(&end0, &end1, &mid);
    Struct_80007C74 pos(o->unk6C->unk10.pos);
    float r = 0.1f + unk3C8;
    if (from == fn_object()) {
        Struct_80007C74 p;
        if (end == 1) {
            p = end1;
        } else {
            p = end0;
        }
        Struct_80007C74 d = pos - p;
        fn_pushAway(o, d, r);
    } else {
        Struct_80007C74 d = pos - end1;
        fn_pushAway(o, d, r);
        d = pos - end0;
        fn_pushAway(o, d, r);
    }
}

// 0x801A03D8
void Struct_8019D448::fn_801A03D8(int end, Struct_80021F3C* weight)
{
    Struct_80021F3C* s = fn_getObject(unk3C4);
    if (s != 0 && s->fn_vt44() == 0x5F) {
        Struct_801A23A8* station = static_cast<Struct_801A23A8*>(s->unk34);
        const char* bone = unk3B4;
        int side = 0;
        char letter[2];
        letter[1] = 0;
        letter[0] = station->fn_801A315C(weight);
        if (end == 2) {
            bone = unk3B8;
            side = 1;
            strcat(unk3D9, letter);
        } else {
            strcat(unk3D4, letter);
        }
        station->fn_801A2D24(weight, fn_object(), bone, unk3BC, unk3CC[side]);
        unk3CC[side]++;
        unk3E4 = side;
    }
    if (fn_801A0AE4() > -1 && unk39C != 2) {
        unk3A0 = 0;
        unk39C = 2;
    }
}

// 0x801A050C
bool Struct_8019D448::fn_801A050C(int end, Struct_80021F3C* weight)
{
    int i;
    bool any = false;
    Struct_80021F3C* s = fn_getObject(unk3C4);
    Struct_801A23A8* station = 0;
    if (s != 0 && s->fn_vt44() == 0x5F) {
        station = static_cast<Struct_801A23A8*>(s->unk34);
    }
    if (station == 0) {
        return false;
    }
    bool fits[10];
    for (int k = 0; k < 10; k++) {
        fits[k] = unk3EC[k].unk10;
        if (fits[k]) {
            fn_compare(k, fits[k]);
            if (fits[k]) {
                any = true;
            }
        }
    }
    if (any) {
        for (i = 0; i < 10; i++) {
            if (fits[i]) {
                char letters[2];
                letters[0] = station->fn_801A315C(weight);
                letters[1] = 0;
                if (end == 2) {
                    char buf[8];
                    strcpy(buf, unk3D9);
                    strcat(buf, letters);
                    int n = strlen(buf);
                    if (n <= (int)strlen(unk3EC[i].unk5)) {
                        int j;
                        for (j = 0; j < n; j++) {
                            if (buf[j] != unk3EC[i].unk5[j]) {
                                break;
                            }
                        }
                        if (j >= n) {
                            return true;
                        }
                    }
                } else {
                    char buf[8];
                    strcpy(buf, unk3D4);
                    strcat(buf, letters);
                    int n = strlen(buf);
                    if (n <= (int)strlen(unk3EC[i].unk0)) {
                        int j;
                        for (j = 0; j < n; j++) {
                            if (buf[j] != unk3EC[i].unk0[j]) {
                                break;
                            }
                        }
                        if (j >= n) {
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

// 0x801A0834
bool Struct_8019D448::fn_801A0834(int end, char letter)
{
    int i;
    bool any = false;
    bool fits[10];
    for (int k = 0; k < 10; k++) {
        fits[k] = unk3EC[k].unk10;
        if (fits[k]) {
            fn_compare(k, fits[k]);
            if (fits[k]) {
                any = true;
            }
        }
    }
    if (any) {
        for (i = 0; i < 10; i++) {
            if (fits[i]) {
                char letters[2];
                letters[0] = letter;
                letters[1] = 0;
                if (end == 2) {
                    char buf[8];
                    strcpy(buf, unk3D9);
                    strcat(buf, letters);
                    int n = strlen(buf);
                    if (n <= (int)strlen(unk3EC[i].unk5)) {
                        int j;
                        for (j = 0; j < n; j++) {
                            if (buf[j] != unk3EC[i].unk5[j]) {
                                break;
                            }
                        }
                        if (j >= n) {
                            return true;
                        }
                    }
                } else {
                    char buf[8];
                    strcpy(buf, unk3D4);
                    strcat(buf, letters);
                    int n = strlen(buf);
                    if (n <= (int)strlen(unk3EC[i].unk0)) {
                        int j;
                        for (j = 0; j < n; j++) {
                            if (buf[j] != unk3EC[i].unk0[j]) {
                                break;
                            }
                        }
                        if (j >= n) {
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

// 0x801A0AE4
int Struct_8019D448::fn_801A0AE4()
{
    for (int i = 0; i < 10; i++) {
        if (unk3EC[i].unk10) {
            bool b = true;
            size_t n = strlen(unk3D4);
            if (n == strlen(unk3EC[i].unk0)) {
                for (int j = 0; j < (int)n; j++) {
                    if (unk3D4[j] != unk3EC[i].unk0[j]) {
                        b = false;
                        break;
                    }
                }
            } else {
                b = false;
            }
            if (b) {
                n = strlen(unk3D9);
                if (n == strlen(unk3EC[i].unk5)) {
                    for (int j = 0; j < (int)n; j++) {
                        if (unk3D9[j] != unk3EC[i].unk5[j]) {
                            b = false;
                            break;
                        }
                    }
                } else {
                    b = false;
                }
            }
            if (b) {
                return i;
            }
        }
    }
    return -1;
}

// 0x801A0C10
float Struct_8019D448::fn_801A0C10()
{
    int i = fn_801A0AE4();
    if (i < 0) {
        return 1.0f;
    }
    return unk3EC[i].unkC;
}

// 0x801A0C58
Struct_80021F3C* Struct_8019D448::fn_801A0C58(Struct_80021F3C* o, Struct_80021F3C* holder)
{
    Struct_80021F3C* s = fn_getObject(unk3C4);
    if (s != 0 && s->fn_vt44() == 0x5F) {
        Struct_801A23A8* station = static_cast<Struct_801A23A8*>(s->unk34);
        Struct_80021F3C* held = station->fn_801A31D4(holder);
        bool any = false;
        bool fits[10];
        for (int k = 0; k < 10; k++) {
            fits[k] = unk3EC[k].unk10;
            if (fits[k]) {
                fn_compare(k, fits[k]);
                if (fits[k]) {
                    any = true;
                }
            }
        }
        if (any) {
            for (int n = 0; n < 10; n++) {
                int i = (n + unk3E0) % 10;
                if (!fits[i]) {
                    continue;
                }
                // The end with fewer weights comes first
                if (unk3CC[0] < unk3CC[1]) {
                    if (held != 0) {
                        char letter = station->fn_801A315C(held);
                        if (letter == unk3EC[i].unk0[unk3CC[0]]) {
                            if (unk3CC[1] < (int)strlen(unk3EC[i].unk5)) {
                                return station->fn_801A3268(unk3EC[i].unk5[unk3CC[1]], o);
                            }
                            if (unk3CC[0] < (int)strlen(unk3EC[i].unk0) - 1) {
                                return station->fn_801A3268(unk3EC[i].unk0[unk3CC[0] + 1], o);
                            }
                            return 0;
                        }
                        return station->fn_801A3268(unk3EC[i].unk0[unk3CC[0]], o);
                    }
                    return station->fn_801A3268(unk3EC[i].unk0[unk3CC[0]], o);
                } else {
                    if (held != 0) {
                        char letter = station->fn_801A315C(held);
                        if (letter == unk3EC[i].unk5[unk3CC[1]]) {
                            if (unk3CC[0] < (int)strlen(unk3EC[i].unk0)) {
                                return station->fn_801A3268(unk3EC[i].unk0[unk3CC[0]], o);
                            }
                            if (unk3CC[1] < (int)strlen(unk3EC[i].unk5) - 1) {
                                return station->fn_801A3268(unk3EC[i].unk5[unk3CC[1] + 1], o);
                            }
                            return 0;
                        }
                        return station->fn_801A3268(unk3EC[i].unk5[unk3CC[1]], o);
                    }
                    return station->fn_801A3268(unk3EC[i].unk5[unk3CC[1]], o);
                }
            }
        }
    }
    return 0;
}

// 0x801A1034
Struct_80021F3C* Struct_8019D448::fn_801A1034(Struct_80021F3C* o, int end)
{
    Struct_80021F3C* s = fn_getObject(unk3C4);
    if (s != 0 && s->fn_vt44() == 0x5F) {
        Struct_801A23A8* station = static_cast<Struct_801A23A8*>(s->unk34);
        bool any = false;
        bool fits[10];
        for (int k = 0; k < 10; k++) {
            fits[k] = unk3EC[k].unk10;
            if (fits[k]) {
                fn_compare(k, fits[k]);
                if (fits[k]) {
                    any = true;
                }
            }
        }
        if (any) {
            for (int n = 0; n < 10; n++) {
                int i = (n + unk3E0) % 10;
                if (!fits[i]) {
                    continue;
                }
                if (end == 1) {
                    if (unk3CC[0] < (int)strlen(unk3EC[i].unk0)) {
                        return station->fn_801A3268(unk3EC[i].unk0[unk3CC[0]], o);
                    }
                    return 0;
                } else {
                    if (unk3CC[1] < (int)strlen(unk3EC[i].unk5)) {
                        return station->fn_801A3268(unk3EC[i].unk5[unk3CC[1]], o);
                    }
                    return 0;
                }
            }
        }
    }
    return 0;
}

// 0x801A12D8
int Struct_8019D448::fn_801A12D8(Struct_80021F3C* weight, int end)
{
    return fn_801A050C(end, weight) != 0;
}

// 0x801A1314
void Struct_8019D448::fn_801A1314(Struct_80007C74* end0, Struct_80007C74* end1,
                                  Struct_80007C74* bar)
{
    Struct_80021F3C* o;
    Struct_8001DA18* anim;
    o = fn_object();
    anim = o->unk30;
    Struct_8002CF54* shape = o->fn_80022E30();
    float height = o->unk6C->unk10.pos.y;
    Struct_80007C74 a(0.0f, 0.0f, 0.0f);
    Struct_80007C74 b(0.0f, 0.0f, 0.0f);
    Struct_80007C74 mid(0.0f, 0.0f, 0.0f);

    int i = shape->fn_8002D820(unk3B4);
    if (i > -1) {
        Struct_80007C74 p = anim->fn_8002B0CC(i, false);
        a.x = p.x;
        a.y = height;
        a.z = p.z;
    }
    i = shape->fn_8002D820(unk3B8);
    if (i > -1) {
        Struct_80007C74 p = anim->fn_8002B0CC(i, false);
        b.x = p.x;
        b.y = height;
        b.z = p.z;
    }
    i = shape->fn_8002D820(unk3BC);
    if (i > -1) {
        Struct_80007C74 p = anim->fn_8002B0CC(i, false);
        mid.x = p.x;
        mid.y = height;
        mid.z = p.z;
    }

    Struct_80007C74 dir = a - b;
    float len = sqrtf(dir.fn_lengthSq());
    if (len > 1e-6f) {
        dir *= 1.0f / len;
    }

    float width = 0.0f;
    Struct_80021F3C* s = fn_getObject(unk3C4);
    if (s != 0 && s->fn_vt44() == 0x5F) {
        width = static_cast<Struct_801A23A8*>(s->unk34)->unk3C.unk4;
    }

    *end0 = a;
    *end0 += dir * (width * unk3CC[0] + unk3C8);
    *end1 = b;
    *end1 -= dir * (width * unk3CC[1] + unk3C8);
    if (bar != 0) {
        *bar = mid;
    }
}

// 0x801A1738
void Struct_8019D448::fn_801A1738(const char* event)
{
    Struct_8004729C* script = fn_object()->unk24;
    if (script != 0) {
        if (gmCallScript::BeginObject(event, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)fn_object();
            gmCallScript::End();
        }
    }
}

// 0x801A1968
void Struct_8019D448::fn_801A1968(const char* event, const char* a, const char* b)
{
    Struct_8004729C* script = fn_object()->unk24;
    if (script != 0) {
        if (gmCallScript::BeginObject(event, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)fn_object();
            gmCallScript::AddParamString(a);
            gmCallScript::AddParamString(b);
            gmCallScript::End();
        }
    }
}

// 0x801A1C24
// WS_Lifter_SetLoadOut(index, first end, second end, difficulty)
int fn_801A1C24(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_INT_PARAM(index, 0);
    GM_CHECK_STRING_PARAM(end0, 1);
    GM_CHECK_STRING_PARAM(end1, 2);
    float difficulty = a_thread->ParamFloat(3, 1.0f);
    Struct_8019D448* lifter = fn_getLifter((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (lifter == 0) {
        return GM_EXCEPTION;
    }
    if (index < 0 || index > 9) {
        return GM_EXCEPTION;
    }
    if (strlen(end0) > 4) {
        return GM_EXCEPTION;
    }
    if (strlen(end1) > 4) {
        return GM_EXCEPTION;
    }
    strcpy(lifter->unk3EC[index].unk0, end0);
    strcpy(lifter->unk3EC[index].unk5, end1);
    lifter->unk3EC[index].unk10 = true;
    lifter->unk3EC[index].unkC = 1.0f - difficulty;
    return GM_OK;
}

// 0x801A1E14
// WS_Lifter_GetLoadOutsRemaining()
int fn_801A1E14(gmThread* a_thread)
{
    Struct_8019D448* lifter = fn_getLifter((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (lifter == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(fn_countLeft(lifter));
    return GM_OK;
}

// 0x801A1F80
// WS_Lifter_IsLoadOutPossible(index)
int fn_801A1F80(gmThread* a_thread)
{
    Struct_8019D448* lifter = fn_getLifter((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (lifter == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    if (lifter->unk3EC[index].unk10) {
        if (lifter->unk3D4[0] != 0) {
            int n = strlen(lifter->unk3D4);
            if (n <= (int)strlen(lifter->unk3EC[index].unk0)) {
                for (int i = 0; i < n; i++) {
                    if (lifter->unk3D4[i] != lifter->unk3EC[index].unk0[i]) {
                        a_thread->PushInt(0);
                        return GM_OK;
                    }
                }
            } else {
                a_thread->PushInt(0);
                return GM_OK;
            }
        }
        if (lifter->unk3D9[0] != 0) {
            int n = strlen(lifter->unk3D9);
            if (n <= (int)strlen(lifter->unk3EC[index].unk5)) {
                for (int i = 0; i < n; i++) {
                    if (lifter->unk3D9[i] != lifter->unk3EC[index].unk5[i]) {
                        a_thread->PushInt(0);
                        return GM_OK;
                    }
                }
            } else {
                a_thread->PushInt(0);
                return GM_OK;
            }
        }
        a_thread->PushInt(1);
        return GM_OK;
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x801A2278
// WS_Lifter_SetGameOver(over)
int fn_801A2278(gmThread* a_thread)
{
    Struct_8019D448* lifter = fn_getLifter((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (lifter == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(over, 0);
    lifter->unk3E8 = over == 1;
    return GM_OK;
}

// The lifter's script functions
gmFunctionEntry lbl_8039DD30[] = {
    {"WS_Lifter_SetLoadOut", fn_801A1C24},
    {"WS_Lifter_GetLoadOutsRemaining", fn_801A1E14},
    {"WS_Lifter_IsLoadOutPossible", fn_801A1F80},
    {"WS_Lifter_SetGameOver", fn_801A2278},
};

// 0x801A235C
void fn_801A235C(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039DD30, sizeof(lbl_8039DD30) / sizeof(lbl_8039DD30[0]));
}
