// The file name is made up (the original's isn't known).
// The scrolling text part's release, and an object of type 0x27: it lets a particle effect (the
// emitters in a model) follow another object, found by name, and drift with that object's wind.
// Its particle part keeps the model's atomics and the object it belongs to. The names are made up.
// NON-MATCHING: 3 functions
#include "game/objects/unk_800B962C.h"
#include "game/rendering/unk_800AD704.h"
#include "game/objects/unk_800BA4D4.h"
#include "engine/math/unk_80007C74.h"
#include "engine/camera/unk_80023FF8.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/world/unk_8005C3B0.h"
#include <math.h>
#include <string.h>
#include <new>
#include "gmThread.h"
#include "gmVector3Lib.h"

extern "C" {
float RwV3dNormalize(RwV3d* out, const RwV3d* in);
bool RpPTankAtomicDestroy(RpAtomic* ptank);
// Makes an emitter's particle tank
RpPrtStdEmitter* fn_8033F13C(RpPrtStdEmitter* emitter);
// Clears an emitter's particles
void fn_800AF070(RpPrtStdEmitter* emitter);
}

inline Struct_80007C74::Struct_80007C74() {}

// unk_80020014.cpp: how many milliseconds the game has run for, and how long this step is
extern unsigned int lbl_804E6784;
extern float lbl_804E678C;

extern "C" {
RwMatrix* RwMatrixOrthoNormalize(RwMatrix* out, const RwMatrix* in);
}

// 0x800B962C
// Made as an object of its own type (flag 0x4000)
Struct_800B962C::Struct_800B962C(const Struct_80026CAC& h, int type) : Struct_80021F3C(h, type | 0x4000) {
}

// 0x800B9674
Struct_800B962C::~Struct_800B962C() {
}

// 0x800B96DC
// Sets it up from its data: the settings are copied, and the particle effect part is made (if the
// data has one)
bool Struct_800B962C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B962C_Data* d = static_cast<Struct_800B962C_Data*>(data);
    Struct_80021F3C::fn_vt24(world, data);
    memcpy(&unk70, d->unk64, sizeof(d->unk64));
    fn_80022A30();
    if (d->unk60 != 0) {
        unk38 = fn_800B9AE0(this, d->unk60);
    }
    return true;
}

// 0x800B9748
// Finds the object it follows (by name), makes the effect's particle tanks again with the number of
// particles its settings ask for, and puts the rest of the settings into its emitters
void Struct_800B962C::fn_vt0C() {
    // NON-MATCHING: first draft
    Struct_80021F3C::fn_vt0C();
    if (unk38 == 0 || unk38->fn_vt58() == 0) {
        return;
    }
    if (unkB0 != 0) {
        unkB4 = unk50->fn_8005E4E0(unkB0);
    } else {
        unkB4 = 0;
    }
    fn_800B9BF4(static_cast<Struct_800B9AE0*>(unk38));
    RpClumpForAllAtomics((RpClump*)unk38->fn_vt58(), fn_800BA0AC, 0);

    Struct_80009A94<RpPrtStdEmitter*> emitters;
    RpClumpForAllAtomics((RpClump*)unk38->fn_vt58(), fn_800BA104, &emitters);
    unsigned int i;
    for (i = 0; i < emitters.unk4; i++) {
        RpPrtStdEmitter* e = emitters.unk0[i];
        RpPrtStdEmitterPTank* tank = fn_emitterPTank(e);
        RpPrtStdEmitterStandard* standard = fn_emitterStandard(e);

        // Make the tank again with the new number of particles, blended as it was
        int src = fn_ptankData(tank->unk18)->unkA4;
        int dst = fn_ptankData(tank->unk18)->unkA8;
        fn_800AF070(e);
        RpPTankAtomicDestroy(tank->unk18);
        tank->unk18 = 0;
        e->unk14 = unk7C;
        standard->unk4 = unk7C;
        tank->unkC = unk7C;
        fn_8033F13C(e);
        fn_ptankData(tank->unk18)->unkA4 = src;
        fn_ptankData(tank->unk18)->unkA8 = dst;
        fn_ptankData(tank->unk18)->unk40 |= 0x10000000;
        bool blend = false;
        if (src != 2 || dst != 1) {
            blend = true;
        }
        fn_ptankData(tank->unk18)->unkAC = blend;

        int offset = fn_8033E8E8(e->unkC->unk10, 5);
        if (offset >= 0) {
            // The particles have sizes of their own
            RpPrtStdEmitterPrtSize* size = (RpPrtStdEmitterPrtSize*)((char*)e + offset);
            size->unk0.x = unk80;
            size->unk0.y = unk88;
            size->unk8.x = unk84;
            size->unk8.y = unk8C;
            size->unk10.x = size->unk0.x;
            size->unk10.y = size->unk0.y;
            size->unk18.x = 0.0f;
            size->unk18.y = 0.0f;
        } else {
            // They're all the same size. This uses the outer loop's counter too, as the original
            // does.
            Struct_80009A94<RpAtomic*> tanks;
            RpClumpForAllAtomics((RpClump*)unk38->fn_vt58(), fn_800BA010, &tanks);
            for (i = 0; i < tanks.unk4; i++) {
                RpAtomic* ptank = tanks.unk0[i];
                RwV2d size = {unk80, unk88};
                fn_ptankData(ptank)->unkB8 = size;
                fn_ptankData(ptank)->unk40 |= 0x4000;
            }
        }

        standard->unk28.x = unk70;
        standard->unk28.y = unk74 / 30.0f;
        standard->unk28.z = unk78;
        standard->unk34 = unk90;
        standard->unk38 = unk94;
        standard->unk44 = unk98;
        standard->unk48 = unk9C;
        standard->unk4C = unkA0;
        standard->unk50 = unkA4;
        standard->unk54 = unkA8;
        standard->unk58 = unkAC;
        if (unkB4 != 0) {
            Struct_800BA4D4* wind = static_cast<Struct_800BA4D4*>(unkB4);
            standard->unk10.x = wind->unk7C.x;
            standard->unk10.y = wind->unk7C.y;
            standard->unk10.z = wind->unk7C.z;
        }
    }
    static_cast<Struct_800B9AE0*>(unk38)->fn_80044FD8(true);
}

// 0x800B9AE0
// Makes the particle effect part for o, and sets it up from data
Struct_800B9AE0* fn_800B9AE0(Struct_800B962C* o, Struct_80024768* data) {
    Struct_800B9AE0* part = new (fn_800959F4(sizeof(Struct_800B9AE0), 0)) Struct_800B9AE0;
    part->fn_vt78(o, data);
    return part;
}

// 0x800B9B88
// Sets it up for o from data, and keeps o
bool Struct_800B9AE0::fn_vt78(Struct_80021F3C* o, Struct_80024768* data) {
    fn_80044CFC(o, data);
    unk58_20 = unk58_40;
    unk58_40 = false;
    unk78 = static_cast<Struct_800B962C*>(o);
    unk58_02 = true;
    return true;
}

// Moves p by d
static inline void fn_moveBy(RwV3d* p, const RwV3d* d) {
    // NON-MATCHING: first draft
    p->x += d->x;
    p->y += d->y;
    p->z += d->z;
}

// Makes m the identity (RwMatrixSetIdentity)
static inline void fn_setIdentity(RwMatrix* m) {
    // NON-MATCHING: first draft
    m->unk0.x = m->unk10.y = m->unk20.z = 1.0f;
    m->unk0.y = m->unk0.z = m->unk10.x = 0.0f;
    m->unk10.z = m->unk20.x = m->unk20.y = 0.0f;
    m->unk30.x = m->unk30.y = m->unk30.z = 0.0f;
    m->unkC |= 0x20000 | 3;
}

// 0x800B9BF4
// Moves the effect's emitters to where they should be: where the camera's player is (a little above
// it), moved back along the wind it follows, and turned the way the camera faces (but level)
void fn_800B9BF4(Struct_800B9AE0* part) {
    // NON-MATCHING: first draft
    RpClump* clump = (RpClump*)part->fn_vt58();
    if (clump != 0) {
        RwFrame* frame = *(RwFrame**)((char*)clump + 4);
        RwMatrix m;
        fn_setIdentity(&m);
        Struct_80023FF8* camera = lbl_804E6A18 != 0 ? lbl_804E6A18->fn_8010C1A0() : 0;
        const RwMatrix* ltm = RwFrameGetLTM(camera->unk6C);
        m.unk30.x = ltm->unk30.x;
        m.unk30.y = ltm->unk30.y;
        m.unk30.z = ltm->unk30.z;
        m.unk30.y += part->unk78->unk74;
        Struct_800BA4D4* wind = static_cast<Struct_800BA4D4*>(part->unk78->unkB4);
        if (wind != 0) {
            Struct_80007C74 dir(wind->unk7C);
            fn_normalize(dir);
            Struct_80007C74 back = dir * -wind->unk88.unk18;
            fn_moveBy(&m.unk30, (RwV3d*)&back);
        }
        m.unk0.x = ltm->unk0.x;
        m.unk0.y = ltm->unk0.y;
        m.unk0.z = ltm->unk0.z;
        m.unk0.y = 0.0f;
        RwV3dNormalize(&m.unk0, &m.unk0);
        m.unk0.x = -m.unk0.x;
        m.unk0.y = -m.unk0.y;
        m.unk0.z = -m.unk0.z;
        m.unk20.x = ltm->unk20.x;
        m.unk20.y = ltm->unk20.y;
        m.unk20.z = ltm->unk20.z;
        m.unk20.y = 0.0f;
        RwV3dNormalize(&m.unk20, &m.unk20);
        m.unkC = 3;
        fn_800AD7AC(frame, &m, 0);
    }
}

// 0x800B9EF0
// Gets the effect ready: puts the emitters where the object they follow is, and the wind it gives
// them
bool Struct_800B9AE0::fn_vt44() {
    // NON-MATCHING: first draft
    if (unk2C_80) {
        fn_800B9BF4(this);
        RpClump* clump = (RpClump*)fn_vt58();
        if (clump == 0) {
            return false;
        }
        unk68.fn_resize(0);
        RpClumpForAllAtomics(clump, fn_800BA104, &unk68);
        for (unsigned int i = 0; i < unk68.unk4; i++) {
            RpPrtStdEmitterStandard* standard = fn_emitterStandard(unk68.unk0[i]);
            Struct_800BA4D4* wind = static_cast<Struct_800BA4D4*>(unk78->unkB4);
            if (wind != 0) {
                standard->unk10.x = wind->unk7C.x;
                standard->unk10.y = wind->unk7C.y;
                standard->unk10.z = wind->unk7C.z;
            }
        }
    }
    return Struct_80044C10::fn_vt44();
}

// 0x800BA010
// Collects the particle tanks of a clump's emitters into an array
RpAtomic* fn_800BA010(RpAtomic* atomic, void* data) {
    Struct_80009A94<RpAtomic*>* tanks = static_cast<Struct_80009A94<RpAtomic*>*>(data);
    RpPrtStdEmitter* e = fn_80342E30(atomic);
    if (e != 0) {
        tanks->fn_80009A94(fn_emitterPTank(e)->unk18);
    }
    return atomic;
}

// 0x800BA0AC
// Makes the atomic's frame's matrix orthonormal again
RpAtomic* fn_800BA0AC(RpAtomic* atomic, void* data) {
    RwMatrix* m = &(*(RwFrame**)((char*)atomic + 4))->unk10;
    RwMatrixOrthoNormalize(m, m);
    RwFrameTransform(*(RwFrame**)((char*)atomic + 4), m, 0);
    return atomic;
}

// 0x800BA104
// Collects a clump's emitters into an array
RpAtomic* fn_800BA104(RpAtomic* atomic, void* data) {
    Struct_80009A94<RpPrtStdEmitter*>* emitters = static_cast<Struct_80009A94<RpPrtStdEmitter*>*>(data);
    RpPrtStdEmitter* e = fn_80342E30(atomic);
    if (e != 0) {
        emitters->fn_80009A94(e);
    }
    return atomic;
}

// Follows the wind object with a name, and gives it (0 if there's none)
static inline Struct_80021F3C* fn_setWind(Struct_800B962C* o, const char* name) {
    // NON-MATCHING: first draft
    Struct_80021F3C* wind = o->unk50->fn_8005E4E0(name);
    if (wind != 0) {
        o->unkB4 = wind;
        return o->unkB4;
    }
    return 0;
}

// 0x800BA188
// SetWind(name): follows the wind object with that name
int fn_800BA188(gmThread* a_thread) {
    Struct_800B962C* o = (Struct_800B962C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        if (fn_setWind(o, name) != 0) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800BA23C
// GetWind(): the script's view of the wind object it follows
int fn_800BA23C(gmThread* a_thread) {
    Struct_800B962C* o = (Struct_800B962C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (o->unkB4 != 0) {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unkB4->fn_80022D64());
            a_thread->PushUser(script->fn_8004724C());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// The functions of the particle follower
gmFunctionEntry lbl_80397118[] = {
    {"SetWind", fn_800BA188},
    {"GetWind", fn_800BA23C},
};

// 0x800BA2F0
// Registers the functions for objects of the particle follower
void fn_800BA2F0(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_80397118, 2);
}

// 0x800BA320
Struct_800B9AE0::~Struct_800B9AE0() {
}

// 0x800BA4CC
// The particle follower's type
unsigned int Struct_800B962C::fn_vt44() {
    return 0x27;
}
