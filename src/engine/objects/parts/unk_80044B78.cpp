// The file name is made up (the original's isn't known).
// An object's particle effect: the RenderWare particle emitters in its model, warmed up when it's
// switched on (or started at a random point), stopped after one shot, and the scripts' functions
// for its emitters' settings. The names are made up.
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "game/rendering/unk_800AEF4C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/rendering/unk_80342E30.h"
#include "engine/rendering/unk_80342FBC.h"
#include "engine/world/unk_8005C3B0.h"
#include <stdlib.h>

// RenderWare (only the parts used)
struct RpAtomic;
struct RpClump;

extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
int RpPTankAtomicLock(RpAtomic* atomic, RpPTankLockStruct* lock, unsigned int fields, unsigned int flags);
RpAtomic* RpPTankAtomicUnlock(RpAtomic* atomic);
extern int _rpPTankAtomicDataOffset;
// The atomic's emitter, where a property is in an emitter, and steps an atomic's emitter on
Struct_80342E30* RpPrtStdAtomicGetEmitter(RpAtomic* atomic);
int RpPrtStdPropTabGetPropOffset(void* propTab, int prop);
RpAtomic* RpPrtStdAtomicUpdate(RpAtomic* atomic, void* dt);
}

// Sets a clump's emitters' materials and colours (from the effect's data)
extern "C" {
void fn_800AA144(void* clump, int x);
}

// Script functions of the object's resources, and their threads waiting on them
void fn_8006C540(Struct_80021F3C* o);
void fn_8006C770(Struct_80021F3C* o);

extern gmMachine* lbl_804E6770;
extern gmType lbl_804E6800;
// Whether the game is paused
extern bool lbl_804E6751;

// The emitter's standard settings
static inline Struct_80342E30_Standard* fn_standard(Struct_80342E30* e) {
    return (Struct_80342E30_Standard*)((char*)e + RpPrtStdPropTabGetPropOffset(e->unkC->unk10, 1));
}

// The shortest step the emitters are warmed up by
float lbl_804E54F8 = 1.0f / 60.0f;

// The limits of the scripts' settings
int lbl_804E54FC = 1;
int lbl_804E5500 = 500;
#pragma explicit_zero_data on
int lbl_804E5504 = 0;
#pragma explicit_zero_data off
int lbl_804E5508 = 500;
#pragma explicit_zero_data on
float lbl_804E550C = 0.0f;
#pragma explicit_zero_data off
float lbl_804E5510 = 10.0f;
#pragma explicit_zero_data on
float lbl_804E5514 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E5518 = 10.0f;
float lbl_804E551C = -100.0f;
float lbl_804E5520 = 100.0f;
float lbl_804E5524 = -100.0f;
float lbl_804E5528 = 100.0f;
#pragma explicit_zero_data on
float lbl_804E552C = 0.0f;
#pragma explicit_zero_data off
float lbl_804E5530 = 100.0f;
#pragma explicit_zero_data on
float lbl_804E5534 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E5538 = 100.0f;
float lbl_804E553C = -180.0f;
float lbl_804E5540 = 180.0f;

// 0x80044B78
Struct_80042090* fn_80044B78(Struct_80021F3C* o, Struct_80024768* data) {
    Struct_80044C10* p = (Struct_80044C10*)fn_800959F4(sizeof(Struct_80044C10), 0);
    new (p) Struct_80044C10(0);
    if (!p->fn_80044CFC(o, data)) {
        p->~Struct_80044C10();
        fn_80095A24(p);
        p = 0;
    }
    return p;
}

// 0x80044C10
Struct_80044C10::Struct_80044C10(Struct_80021F3C* o) : Struct_8011B778(o, 4) {
    unk58_08 = true;
    unk58_40 = false;
    unk58_20 = false;
    unk58_10 = true;
    unk58_80 = false;
    unk58_04 = false;
    unk58_02 = false;
    unk5C = 0;
}

// 0x80044CFC
bool Struct_80044C10::fn_80044CFC(Struct_80021F3C* o, Struct_80024768* data) {
    if (!fn_8011B87C(o, data)) {
        return false;
    }
    Struct_80044CFC_Data* d = (Struct_80044CFC_Data*)data;
    unk58_40 = d->unkA != 0;
    unk58_20 = unk58_40;
    unk58_10 = d->unkB != 0;
    unk58_08 = unk58_10;
    unk58_80 = d->unkC != 0;
    unk58_04 = d->unkD != 0;
    unk5C = d->unk10;
    unk60 = d->unk14;
    unk64 = d->unk18;
    return true;
}

// 0x80044DD8
void Struct_80044C10::fn_vt0C() {
    this->~Struct_80044C10();
    fn_80095A24(this);
}

// 0x80044E1C
// Warms an atomic's emitter up (or just restarts it)
static RpAtomic* fn_80044E1C(RpAtomic* atomic, void* data) {
    Struct_80342E30* e = RpPrtStdAtomicGetEmitter(atomic);
    if (e != 0) {
        float dt;
        Struct_80044C10* p = (Struct_80044C10*)data;
        Struct_80342E30_Standard* s = (Struct_80342E30_Standard*)((char*)e + RpPrtStdPropTabGetPropOffset(e->unkC->unk10, 1));
        float gap = s->unk34 + s->unk38;
        float time = s->unk54 + s->unk58;
        time = time > gap ? time : gap;
        if (p->unk58_40) {
            if (p->unk58_80) {
                time *= (rand() % 10000) / 10000.0f;
            }
            dt = lbl_804E54F8 > gap ? lbl_804E54F8 : gap;
            time = time > gap ? time : gap;
            for (float t = 0.0f; t <= time; t += dt) {
                RpPrtStdAtomicUpdate(atomic, &dt);
                p->fn_vt74();
            }
            s->unk40 = 0.0f;
            s->unk8 = 0.0f;
            s->unk3C = 0.0f;
        } else {
            dt = 0.0f;
            e->unk4 &= ~0x18;
            RpPrtStdAtomicUpdate(atomic, &dt);
            e->unk4 |= 0x18;
        }
    }
    return atomic;
}

// 0x80044FD8
void Struct_80044C10::fn_80044FD8(bool restart) {
    if (restart) {
        unk58_40 = unk58_20;
    }
    RpClumpForAllAtomics(fn_vt58(), fn_80044E1C, this);
}

// 0x80045038
bool Struct_80044C10::fn_vt14() {
    if (Struct_8011B778::fn_vt14()) {
        fn_800454D4(unk58_10);
        int x = unk5C;
        if (x != 0) {
            fn_800AA144(fn_vt58(), x);
        }
        RpClumpForAllAtomics(fn_vt58(), fn_80044E1C, this);
        fn_800AF02C(fn_vt58(), unk60, unk64);
        return true;
    }
    return false;
}

// 0x80045108
void Struct_80044C10::fn_vt18() {
    Struct_8011B778::fn_vt18();
}

// What stepping the emitters on works with: the effect, the step, how many emitters there are and
// how many have no particles left
struct Struct_80045128 {
    /* 0x00 */ Struct_80044C10* unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
};

// An emitter's particle tank properties
static inline Struct_80342E30_PTank* fn_ptank(Struct_80342E30* e) {
    int offset = RpPrtStdPropTabGetPropOffset(e->unkC->unk10, 6);
    return (Struct_80342E30_PTank*)((char*)e + offset);
}

static inline RpPTankAtomicExtPrv* fn_ptankData(RpAtomic* atomic) {
    return *(RpPTankAtomicExtPrv**)((char*)atomic + _rpPTankAtomicDataOffset);
}

// 0x80045128
// Steps an atomic's emitter on, keeping its particles' rotations within a turn
static RpAtomic* fn_80045128(RpAtomic* atomic, void* data) {
    Struct_80045128* d = (Struct_80045128*)data;
    Struct_80342E30* e = RpPrtStdAtomicGetEmitter(atomic);
    if (e != 0) {
        d->unk8++;
        if (d->unk0->unk58_04 && d->unk0->unk58_10) {
            Struct_80342E30_Standard* s = fn_standard(e);
            if (s->unk40 && s->unk8 + d->unk4 >= s->unk40) {
                d->unk0->unk58_10 = false;
            }
        }
        if (!d->unk0->unk58_10) {
            e->unk4 &= ~8;
        }
        RpPrtStdAtomicUpdate(atomic, &d->unk4);
        int offset = RpPrtStdPropTabGetPropOffset(e->unkC->unk10, 6);
        if (offset != -1) {
            Struct_80342E30_PTank* t = (Struct_80342E30_PTank*)((char*)e + offset);
            RpPTankLockStruct lock;
            if (RpPTankAtomicLock(t->unk18, &lock, 0x20, 0x80000000)) {
                int n = (*(RpPTankAtomicExtPrv**)((char*)t->unk18 + _rpPTankAtomicDataOffset))->actPCount;
                for (int i = 0; i < n; i++) {
                    float* r = (float*)lock.data;
                    while (*r > 3.1415927f) {
                        *r -= 6.2831855f;
                    }
                    while (*r < -3.1415927f) {
                        *r += 6.2831855f;
                    }
                    lock.data += lock.stride;
                }
                RpPTankAtomicUnlock(t->unk18);
            }
        }
        if (!d->unk0->unk58_10) {
            e->unk4 |= 8;
            if (fn_ptankData(fn_ptank(e)->unk18)->actPCount == 0) {
                d->unkC++;
            }
        }
    }
    return atomic;
}

// 0x80045324
void Struct_80044C10::fn_vt2C(float dt) {
    if (!lbl_804E6751 && unk2C_80 && (unk58_04 || unk58_08) && Struct_8011B778::unk44 != 0) {
        Struct_80045128 d;
        d.unk0 = this;
        d.unk4 = dt;
        d.unk8 = 0;
        d.unkC = 0;
        RpClumpForAllAtomics(fn_vt58(), fn_80045128, &d);
        if (!unk58_10 && d.unkC == d.unk8) {
            unk58_08 = false;
            if (unk58_04) {
                // A one shot that's done: the world hears about it
                Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
                Struct_80026CAC h(Struct_80023F8C::unk4);
                if (world->unk100.fn_find(h) == -1) {
                    world->unk100.fn_80009A94(h);
                }
            }
        }
        fn_vt74();
    }
}

// 0x800454B4
bool Struct_80044C10::fn_vt44() {
    return Struct_8011B778::fn_vt44();
}

// 0x800454D4
void Struct_80044C10::fn_800454D4(bool on) {
    unk58_10 = on;
    if (unk58_10) {
        unk58_08 = true;
    }
}

// 0x800454FC
// Collects the atomics with emitters
static RpAtomic* fn_800454FC(RpAtomic* atomic, void* data) {
    if (RpPrtStdAtomicGetEmitter(atomic) != 0) {
        ((Struct_80009A94<RpAtomic*>*)data)->fn_80009A94(atomic);
    }
    return atomic;
}

// The object's particle effect (0 if it hasn't got one)
static inline Struct_80044C10* fn_getEffect(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && o->unk38 != 0 && o->unk38->fn_vt40() == 4) {
        return static_cast<Struct_80044C10*>(o->unk38);
    }
    return 0;
}

// The emitter of the first atomic with one
static inline Struct_80342E30_Standard* fn_firstStandard(const Struct_80009A94<RpAtomic*>& atomics) {
    return fn_standard(RpPrtStdAtomicGetEmitter(atomics.unk0[0]));
}

// x kept between lo and hi
static inline int fn_limit(const int& x, const int& lo, const int& hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// Sets how many particles every emitter makes, and how often
static inline void fn_setEmissionParams(Struct_80044C10* p, int rate, int rateBias, float gap, float gapBias) {
    Struct_80009A94<RpAtomic*> atomics;
    RpClumpForAllAtomics(p->fn_vt58(), fn_800454FC, &atomics);
    for (unsigned int i = 0; i < atomics.unk4; i++) {
        Struct_80342E30_Standard* s = fn_standard(RpPrtStdAtomicGetEmitter(atomics.unk0[i]));
        s->unk44 = rate;
        s->unk48 = rateBias;
        s->unk34 = gap;
        s->unk38 = gapBias;
    }
}

// Sets the particles' starting speed
static inline void fn_setVelocity(Struct_80044C10* p, float vel, float velBias) {
    Struct_80009A94<RpAtomic*> atomics;
    RpClumpForAllAtomics(p->fn_vt58(), fn_800454FC, &atomics);
    for (unsigned int i = 0; i < atomics.unk4; i++) {
        Struct_80342E30_Standard* s = fn_standard(RpPrtStdAtomicGetEmitter(atomics.unk0[i]));
        s->unk4C = vel;
        s->unk50 = velBias;
    }
}

// Sets how long the particles live
static inline void fn_setLife(Struct_80044C10* p, float life, float lifeBias) {
    Struct_80009A94<RpAtomic*> atomics;
    RpClumpForAllAtomics(p->fn_vt58(), fn_800454FC, &atomics);
    for (unsigned int i = 0; i < atomics.unk4; i++) {
        Struct_80342E30_Standard* s = fn_standard(RpPrtStdAtomicGetEmitter(atomics.unk0[i]));
        s->unk54 = life;
        s->unk58 = lifeBias;
    }
}

// Sets the particles' starting direction
static inline void fn_setDirection(Struct_80044C10* p, const RwV3d* dir, const RwV3d* dirBias) {
    Struct_80009A94<RpAtomic*> atomics;
    RpClumpForAllAtomics(p->fn_vt58(), fn_800454FC, &atomics);
    for (unsigned int i = 0; i < atomics.unk4; i++) {
        Struct_80342E30_Standard* s = fn_standard(RpPrtStdAtomicGetEmitter(atomics.unk0[i]));
        s->unk5C = *dir;
        s->unk68 = *dirBias;
    }
}

// Sets the emitters' turn (degrees) and the force on their particles
static inline void fn_setGlobalParams(Struct_80044C10* p, float rotate, const RwV3d* force) {
    Struct_80009A94<RpAtomic*> atomics;
    RpClumpForAllAtomics(p->fn_vt58(), fn_800454FC, &atomics);
    for (unsigned int i = 0; i < atomics.unk4; i++) {
        Struct_80342E30_Standard* s = fn_standard(RpPrtStdAtomicGetEmitter(atomics.unk0[i]));
        s->unk80 = 3.1415927f * rotate / 180.0f;
        s->unk10 = *force;
    }
}

// 0x80045578
// IPfxSetEmitting(on = 1)
int fn_80045578(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_INT_PARAM(on, 0, 1);
        p->fn_800454D4(on != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80045678
// IPfxGetEmitting()
int fn_80045678(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        a_thread->PushInt(p->unk58_10 != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80045754
// IPfxSetEmissionParams(rate, rateBias, gap, gapBias)
int fn_80045754(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(4);
        GM_CHECK_INT_PARAM(rate, 0);
        GM_CHECK_INT_PARAM(rateBias, 1);
        GM_CHECK_FLOAT_PARAM(gap, 2);
        GM_CHECK_FLOAT_PARAM(gapBias, 3);
        rate = fn_limit(rate, lbl_804E54FC, lbl_804E5500);
        rateBias = fn_limit(rateBias, lbl_804E5504, lbl_804E5508);
        gap = fn_clamp(gap, lbl_804E550C, lbl_804E5510);
        gapBias = fn_clamp(gapBias, lbl_804E5514, lbl_804E5518);
        fn_setEmissionParams(p, rate, rateBias, gap, gapBias);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80045A24
// IPfxGetEmissionParams(): a table of them
int fn_80045A24(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        int rate;
        int rateBias;
        float gap;
        float gapBias;
        {
            Struct_80009A94<RpAtomic*> atomics;
            RpClumpForAllAtomics(p->fn_vt58(), fn_800454FC, &atomics);
            Struct_80342E30_Standard* s = fn_firstStandard(atomics);
            rate = s->unk44;
            rateBias = s->unk48;
            gap = s->unk34;
            gapBias = s->unk38;
        }
        gmTableObject* t = a_thread->PushNewTable();
        t->Set(lbl_804E6770, "emissionRate", gmVariable(rate));
        t->Set(lbl_804E6770, "emissionRateBias", gmVariable(rateBias));
        t->Set(lbl_804E6770, "emissionGap", gmVariable(gap));
        t->Set(lbl_804E6770, "emissionGapBias", gmVariable(gapBias));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80045C38
// IPfxSetPrtInitVel(vel, velBias)
int fn_80045C38(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(vel, 0);
        GM_CHECK_FLOAT_PARAM(velBias, 1);
        vel = fn_clamp(vel, lbl_804E551C, lbl_804E5520);
        velBias = fn_clamp(velBias, lbl_804E5524, lbl_804E5528);
        fn_setVelocity(p, vel, velBias);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80045E98
// IPfxGetPrtInitVel(): a table of them
int fn_80045E98(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        float vel;
        float velBias;
        {
            Struct_80009A94<RpAtomic*> atomics;
            RpClumpForAllAtomics(p->fn_vt58(), fn_800454FC, &atomics);
            Struct_80342E30_Standard* s = fn_firstStandard(atomics);
            vel = s->unk4C;
            velBias = s->unk50;
        }
        gmTableObject* t = a_thread->PushNewTable();
        t->Set(lbl_804E6770, "vel", gmVariable(vel));
        t->Set(lbl_804E6770, "velBias", gmVariable(velBias));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004604C
// IPfxSetPrtLife(life, lifeBias)
int fn_8004604C(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(life, 0);
        GM_CHECK_FLOAT_PARAM(lifeBias, 1);
        life = fn_clamp(life, lbl_804E552C, lbl_804E5530);
        lifeBias = fn_clamp(lifeBias, lbl_804E5534, lbl_804E5538);
        fn_setLife(p, life, lifeBias);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800462AC
// IPfxGetPrtLife(): a table of them
int fn_800462AC(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        float life;
        float lifeBias;
        {
            Struct_80009A94<RpAtomic*> atomics;
            RpClumpForAllAtomics(p->fn_vt58(), fn_800454FC, &atomics);
            Struct_80342E30_Standard* s = fn_firstStandard(atomics);
            life = s->unk54;
            lifeBias = s->unk58;
        }
        gmTableObject* t = a_thread->PushNewTable();
        t->Set(lbl_804E6770, "life", gmVariable(life));
        t->Set(lbl_804E6770, "lifeBias", gmVariable(lifeBias));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80046460
// IPfxSetPrtInitDir(dir, dirBias)
int fn_80046460(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, dir, 0);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, dirBias, 1);
        fn_setDirection(p, dir, dirBias);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80046608
// IPfxGetPrtInitDir(): a table of them
int fn_80046608(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        RwV3d dir;
        RwV3d dirBias;
        {
            Struct_80009A94<RpAtomic*> atomics;
            RpClumpForAllAtomics(p->fn_vt58(), fn_800454FC, &atomics);
            Struct_80342E30_Standard* s = fn_firstStandard(atomics);
            dir = s->unk5C;
            dirBias = s->unk68;
        }
        gmTableObject* t = a_thread->PushNewTable();
        t->Set(a_thread->GetMachine(), "dir", gmVariable(gmVector3_Create(a_thread->GetMachine(), &dir.x)));
        t->Set(a_thread->GetMachine(), "dirBias", gmVariable(gmVector3_Create(a_thread->GetMachine(), &dirBias.x)));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800467DC
// IPfxSetPrtGlobalParams(rotate, force): the rotation in degrees
int fn_800467DC(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(rotate, 0);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, force, 1);
        rotate = fn_clamp(rotate, lbl_804E553C, lbl_804E5540);
        fn_setGlobalParams(p, rotate, force);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80046A04
// IPfxGetPrtGlobalParams(): a table of them
int fn_80046A04(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        RwV3d force;
        float rotate;
        {
            Struct_80009A94<RpAtomic*> atomics;
            RpClumpForAllAtomics(p->fn_vt58(), fn_800454FC, &atomics);
            Struct_80342E30_Standard* s = fn_firstStandard(atomics);
            rotate = 180.0f * s->unk80 / 3.1415927f;
            force = s->unk10;
        }
        gmTableObject* t = a_thread->PushNewTable();
        t->Set(lbl_804E6770, "globalRotate", gmVariable(rotate));
        t->Set(a_thread->GetMachine(), "force", gmVariable(gmVector3_Create(a_thread->GetMachine(), &force.x)));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80046BD4
// IPfxSetOneShot(on)
int fn_80046BD4(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(on, 0);
        p->unk58_04 = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_80393EB0[] = {
    {"IPfxSetEmitting", fn_80045578},
    {"IPfxGetEmitting", fn_80045678},
    {"IPfxSetEmissionParams", fn_80045754},
    {"IPfxGetEmissionParams", fn_80045A24},
    {"IPfxSetPrtInitVel", fn_80045C38},
    {"IPfxGetPrtInitVel", fn_80045E98},
    {"IPfxSetPrtLife", fn_8004604C},
    {"IPfxGetPrtLife", fn_800462AC},
    {"IPfxSetPrtInitDir", fn_80046460},
    {"IPfxGetPrtInitDir", fn_80046608},
    {"IPfxSetPrtGlobalParams", fn_800467DC},
    {"IPfxGetPrtGlobalParams", fn_80046A04},
    {"IPfxSetOneShot", fn_80046BD4},
};

// 0x80046CBC
// Registers the scripts' functions for objects of a_type
void fn_80046CBC(gmMachine* a_machine, gmType a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393EB0, sizeof(lbl_80393EB0) / sizeof(lbl_80393EB0[0]));
}
