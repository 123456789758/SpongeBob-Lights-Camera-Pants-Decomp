// The file name is made up (the original's isn't known).
// An object's particle effect: the RenderWare particle emitters in its model, warmed up when it's
// switched on (or started at a random point), stopped after one shot, and the scripts' functions
// for its emitters' settings. The names are made up.
// NON-MATCHING: fn_80044B78 (the new-expression keeps the allocation in a register the target
// doesn't), fn_80044E1C, fn_80045128, fn_vt2C and the emission-params binding: register allocation.
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "game/rendering/unk_800AEF4C.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <stdlib.h>

// RenderWare (only the parts used)
struct RpAtomic;
struct RpClump;

// A particle emitter: its class's property table says where each of its parts is
struct RpPrtStdEmitterClass {
    int unk0[4];
    void* unk10;
};

struct RpPrtStdEmitter {
    int unk0;
    unsigned int unk4;
    int unk8;
    RpPrtStdEmitterClass* unkC;
};

// An emitter's standard settings
struct RpPrtStdEmitterStandard {
    int unk0;
    int unk4;
    float unk8;
    float unkC;
    RwV3d unk10;
    int unk1C[6];
    float unk34;
    float unk38;
    float unk3C;
    float unk40;
    int unk44;
    int unk48;
    float unk4C;
    float unk50;
    float unk54;
    float unk58;
    RwV3d unk5C;
    RwV3d unk68;
    int unk74[3];
    float unk80;
};

// An emitter's particle tank
struct RpPrtStdEmitterPTank {
    int unk0[6];
    RpAtomic* unk18;
};

struct RpPTankLockStruct {
    unsigned char* data;
    int stride;
};

struct RpPTankData {
    int unk0;
    int unk4;
};

extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
bool RpPTankAtomicLock(RpAtomic* atomic, RpPTankLockStruct* lock, unsigned int fields, unsigned int flags);
RpAtomic* RpPTankAtomicUnlock(RpAtomic* atomic);
extern int _rpPTankAtomicDataOffset;
// The atomic's emitter, where a property is in an emitter, and steps an atomic's emitter on
RpPrtStdEmitter* fn_80342E30(RpAtomic* atomic);
int fn_8033E8E8(void* propTab, int prop);
RpAtomic* fn_80342EA4(RpAtomic* atomic, void* dt);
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
static inline RpPrtStdEmitterStandard* fn_standard(RpPrtStdEmitter* e) {
    return (RpPrtStdEmitterStandard*)((char*)e + fn_8033E8E8(e->unkC->unk10, 1));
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

Struct_80042090* fn_80044B78(Struct_80021F3C* o, Struct_80024768* data) {
    // NON-MATCHING: register moves; register allocation (1 more instruction than the original)
    Struct_80044C10* p = new (fn_800959F4(sizeof(Struct_80044C10), 0)) Struct_80044C10(0);
    if (!p->fn_80044CFC(o, data)) {
        p->~Struct_80044C10();
        fn_80095A24(p);
        p = 0;
    }
    return p;
}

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

void Struct_80044C10::fn_vt0C() {
    this->~Struct_80044C10();
    fn_80095A24(this);
}

// Warms an atomic's emitter up (or just restarts it)
static RpAtomic* fn_80044E1C(RpAtomic* atomic, void* data) {
    // NON-MATCHING: register moves, branch layout; register allocation (integer and float), stack layout (1 fewer instruction than the original)
    Struct_80044C10* p = (Struct_80044C10*)data;
    RpPrtStdEmitter* e = fn_80342E30(atomic);
    if (e != 0) {
        RpPrtStdEmitterStandard* s = fn_standard(e);
        float gap = s->unk34 + s->unk38;
        float life = s->unk54 + s->unk58;
        float time = life > gap ? life : gap;
        if (p->unk58_40) {
            if (p->unk58_80) {
                time *= (rand() % 10000) / 10000.0f;
            }
            float dt = lbl_804E54F8 > gap ? lbl_804E54F8 : gap;
            if (time <= gap) {
                time = gap;
            }
            for (float t = 0.0f; t <= time; t += dt) {
                fn_80342EA4(atomic, &dt);
                p->fn_vt74();
            }
            s->unk40 = 0.0f;
            s->unk8 = 0.0f;
            s->unk3C = 0.0f;
        } else {
            float dt = 0.0f;
            e->unk4 &= ~0x18;
            fn_80342EA4(atomic, &dt);
            e->unk4 |= 0x18;
        }
    }
    return atomic;
}

void Struct_80044C10::fn_80044FD8(bool restart) {
    if (restart) {
        unk58_40 = unk58_20;
    }
    RpClumpForAllAtomics((RpClump*)fn_vt58(), fn_80044E1C, this);
}

bool Struct_80044C10::fn_vt14() {
    if (Struct_8011B778::fn_vt14()) {
        fn_800454D4(unk58_10);
        int x = unk5C;
        if (x != 0) {
            fn_800AA144(fn_vt58(), x);
        }
        RpClumpForAllAtomics((RpClump*)fn_vt58(), fn_80044E1C, this);
        fn_800AF02C(fn_vt58(), unk60, unk64);
        return true;
    }
    return false;
}

void Struct_80044C10::fn_vt18() {
    Struct_8011B778::fn_vt18();
}

// What stepping the emitters on works with: the effect, the step, how many emitters there are and
// how many have no particles left
struct Struct_80045128 {
    Struct_80044C10* unk0;
    float unk4;
    int unk8;
    int unkC;
};

// Steps an atomic's emitter on, keeping its particles' rotations within a turn
static RpAtomic* fn_80045128(RpAtomic* atomic, void* data) {
    // NON-MATCHING: loads and stores, comparisons, integer arithmetic; float register allocation
    Struct_80045128* d = (Struct_80045128*)data;
    RpPrtStdEmitter* e = fn_80342E30(atomic);
    if (e != 0) {
        d->unk8++;
        if (d->unk0->unk58_04 && d->unk0->unk58_10) {
            RpPrtStdEmitterStandard* s = fn_standard(e);
            if (s->unk40 != 0.0f && s->unk40 <= s->unk8 + d->unk4) {
                d->unk0->unk58_10 = false;
            }
        }
        if (!d->unk0->unk58_10) {
            e->unk4 &= ~8;
        }
        fn_80342EA4(atomic, &d->unk4);
        int offset = fn_8033E8E8(e->unkC->unk10, 6);
        if (offset != -1) {
            RpPrtStdEmitterPTank* t = (RpPrtStdEmitterPTank*)((char*)e + offset);
            RpPTankLockStruct lock;
            if (RpPTankAtomicLock(t->unk18, &lock, 0x20, 0x80000000)) {
                int n = (*(RpPTankData**)((char*)t->unk18 + _rpPTankAtomicDataOffset))->unk4;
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
            RpPrtStdEmitterPTank* t = (RpPrtStdEmitterPTank*)((char*)e + fn_8033E8E8(e->unkC->unk10, 6));
            if ((*(RpPTankData**)((char*)t->unk18 + _rpPTankAtomicDataOffset))->unk4 == 0) {
                d->unkC++;
            }
        }
    }
    return atomic;
}

void Struct_80044C10::fn_vt2C(float dt) {
    // NON-MATCHING: branch layout (1 more instruction than the original)
    if (lbl_804E6751 || !unk2C_80 || !(unk58_04 || unk58_08) || Struct_8011B778::unk44 == 0) {
        return;
    }
    Struct_80045128 d;
    d.unk0 = this;
    d.unk4 = dt;
    d.unk8 = 0;
    d.unkC = 0;
    RpClumpForAllAtomics((RpClump*)fn_vt58(), fn_80045128, &d);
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

bool Struct_80044C10::fn_vt44() {
    return Struct_8011B778::fn_vt44();
}

void Struct_80044C10::fn_800454D4(bool on) {
    unk58_10 = on;
    if (unk58_10) {
        unk58_08 = true;
    }
}

// Collects the atomics with emitters
static RpAtomic* fn_800454FC(RpAtomic* atomic, void* data) {
    if (fn_80342E30(atomic) != 0) {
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
static inline RpPrtStdEmitterStandard* fn_firstStandard(const Struct_80009A94<RpAtomic*>& atomics) {
    return fn_standard(fn_80342E30(atomics.unk0[0]));
}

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

// IPfxGetEmitting()
int fn_80045678(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        a_thread->PushInt(p->unk58_10 != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// IPfxSetEmissionParams(rate, rateBias, gap, gapBias)
int fn_80045754(gmThread* a_thread) {
    // NON-MATCHING: register moves, branch layout; register allocation
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(4);
        GM_CHECK_INT_PARAM(rate, 0);
        GM_CHECK_INT_PARAM(rateBias, 1);
        GM_CHECK_FLOAT_PARAM(gap, 2);
        GM_CHECK_FLOAT_PARAM(gapBias, 3);
        rate = fn_clamp(rate, lbl_804E54FC, lbl_804E5500);
        rateBias = fn_clamp(rateBias, lbl_804E5504, lbl_804E5508);
        gap = fn_clamp(gap, lbl_804E550C, lbl_804E5510);
        gapBias = fn_clamp(gapBias, lbl_804E5514, lbl_804E5518);
        Struct_80009A94<RpAtomic*> atomics;
        RpClumpForAllAtomics((RpClump*)p->fn_vt58(), fn_800454FC, &atomics);
        for (unsigned int i = 0; i < atomics.unk4; i++) {
            RpPrtStdEmitterStandard* s = fn_standard(fn_80342E30(atomics.unk0[i]));
            s->unk44 = rate;
            s->unk48 = rateBias;
            s->unk34 = gap;
            s->unk38 = gapBias;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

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
            RpClumpForAllAtomics((RpClump*)p->fn_vt58(), fn_800454FC, &atomics);
            RpPrtStdEmitterStandard* s = fn_firstStandard(atomics);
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

// IPfxSetPrtInitVel(vel, velBias)
int fn_80045C38(gmThread* a_thread) {
    // NON-MATCHING: register moves; register allocation
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(vel, 0);
        GM_CHECK_FLOAT_PARAM(velBias, 1);
        vel = fn_clamp(vel, lbl_804E551C, lbl_804E5520);
        velBias = fn_clamp(velBias, lbl_804E5524, lbl_804E5528);
        Struct_80009A94<RpAtomic*> atomics;
        RpClumpForAllAtomics((RpClump*)p->fn_vt58(), fn_800454FC, &atomics);
        for (unsigned int i = 0; i < atomics.unk4; i++) {
            RpPrtStdEmitterStandard* s = fn_standard(fn_80342E30(atomics.unk0[i]));
            s->unk4C = vel;
            s->unk50 = velBias;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// IPfxGetPrtInitVel(): a table of them
int fn_80045E98(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        float vel;
        float velBias;
        {
            Struct_80009A94<RpAtomic*> atomics;
            RpClumpForAllAtomics((RpClump*)p->fn_vt58(), fn_800454FC, &atomics);
            RpPrtStdEmitterStandard* s = fn_firstStandard(atomics);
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

// IPfxSetPrtLife(life, lifeBias)
int fn_8004604C(gmThread* a_thread) {
    // NON-MATCHING: register moves; register allocation
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(life, 0);
        GM_CHECK_FLOAT_PARAM(lifeBias, 1);
        life = fn_clamp(life, lbl_804E552C, lbl_804E5530);
        lifeBias = fn_clamp(lifeBias, lbl_804E5534, lbl_804E5538);
        Struct_80009A94<RpAtomic*> atomics;
        RpClumpForAllAtomics((RpClump*)p->fn_vt58(), fn_800454FC, &atomics);
        for (unsigned int i = 0; i < atomics.unk4; i++) {
            RpPrtStdEmitterStandard* s = fn_standard(fn_80342E30(atomics.unk0[i]));
            s->unk54 = life;
            s->unk58 = lifeBias;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// IPfxGetPrtLife(): a table of them
int fn_800462AC(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        float life;
        float lifeBias;
        {
            Struct_80009A94<RpAtomic*> atomics;
            RpClumpForAllAtomics((RpClump*)p->fn_vt58(), fn_800454FC, &atomics);
            RpPrtStdEmitterStandard* s = fn_firstStandard(atomics);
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

// IPfxSetPrtInitDir(dir, dirBias)
int fn_80046460(gmThread* a_thread) {
    // NON-MATCHING: register moves; register allocation
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, dir, 0);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, dirBias, 1);
        Struct_80009A94<RpAtomic*> atomics;
        RpClumpForAllAtomics((RpClump*)p->fn_vt58(), fn_800454FC, &atomics);
        for (unsigned int i = 0; i < atomics.unk4; i++) {
            RpPrtStdEmitterStandard* s = fn_standard(fn_80342E30(atomics.unk0[i]));
            s->unk5C = *dir;
            s->unk68 = *dirBias;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// IPfxGetPrtInitDir(): a table of them
int fn_80046608(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        RwV3d dir;
        RwV3d dirBias;
        {
            Struct_80009A94<RpAtomic*> atomics;
            RpClumpForAllAtomics((RpClump*)p->fn_vt58(), fn_800454FC, &atomics);
            RpPrtStdEmitterStandard* s = fn_firstStandard(atomics);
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

// IPfxSetPrtGlobalParams(rotate, force): the rotation in degrees
int fn_800467DC(gmThread* a_thread) {
    // NON-MATCHING: register moves; register allocation
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(rotate, 0);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, force, 1);
        rotate = fn_clamp(rotate, lbl_804E553C, lbl_804E5540);
        Struct_80009A94<RpAtomic*> atomics;
        RpClumpForAllAtomics((RpClump*)p->fn_vt58(), fn_800454FC, &atomics);
        for (unsigned int i = 0; i < atomics.unk4; i++) {
            RpPrtStdEmitterStandard* s = fn_standard(fn_80342E30(atomics.unk0[i]));
            s->unk80 = 3.1415927f * rotate / 180.0f;
            s->unk10 = *force;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// IPfxGetPrtGlobalParams(): a table of them
int fn_80046A04(gmThread* a_thread) {
    Struct_80044C10* p = fn_getEffect(a_thread);
    if (p != 0) {
        RwV3d force;
        float rotate;
        {
            Struct_80009A94<RpAtomic*> atomics;
            RpClumpForAllAtomics((RpClump*)p->fn_vt58(), fn_800454FC, &atomics);
            RpPrtStdEmitterStandard* s = fn_firstStandard(atomics);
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

// Registers the scripts' functions for objects of a_type
void fn_80046CBC(gmMachine* a_machine, gmType a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393EB0, sizeof(lbl_80393EB0) / sizeof(lbl_80393EB0[0]));
}
// Kills the threads of the object ctx
bool fn_80046E6C(gmThread* a_thread, void* ctx) {
    if (a_thread->m_user == (int)ctx) {
        a_thread->GetMachine()->KillThread(a_thread->GetId());
    }
    return true;
}
