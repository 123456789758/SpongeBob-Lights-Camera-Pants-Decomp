// The file name is made up (the original's isn't known).
// The effect that plays a model: a clone of a clump, with its animation, how long its particle
// emitters last and a fade that sets the alpha of its particles and materials. The names are made
// up.
#include "game/effects/unk_800A6384.h"
#include "game/effects/unk_800A900C.h"
#include "game/rendering/unk_800AD704.h"
#include "game/rendering/unk_800AEF4C.h"
#include "game/rendering/unk_80175B84.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/rendering/unk_803538F8.h"
#include "engine/objects/unk_803508D0.h"
#include "engine/rendering/unk_80342E30.h"
#include "engine/rendering/unk_80342FBC.h"
#include <math.h>

// What a model's atomics keep for the fade: flags, how it's drawn, and the alpha
struct Struct_800A6958_Atomic {
    /* 0x00 */ int unk0[4];
    /* 0x10 */ unsigned short unk10;
    /* 0x12 */ unsigned char unk12[2];
    /* 0x14 */ unsigned char unk14;
    /* 0x15 */ unsigned char unk15;
    /* 0x16 */ unsigned char unk16;
    /* 0x17 */ unsigned char unk17[13];
    /* 0x24 */ unsigned int unk24;
};

// A key frame of a model's animation: only the three scales are used
struct Struct_800A6860_Key {
    /* 0x00 */ int unk0[9];
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
};

// RenderWare (only the parts used)
extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*callback)(RpAtomic* atomic, void* data),
                              void* data);
bool RpClumpDestroy(RpClump* clump);
int RpPTankAtomicLock(RpAtomic* atomic, RpPTankLockStruct* lock, unsigned int fields, unsigned int flags);
RpAtomic* RpPTankAtomicUnlock(RpAtomic* atomic);
extern int _rpPTankAtomicDataOffset;
void RpHAnimFrameSetHierarchy(RpHAnimHierarchy* h);
void RpHAnimHierarchyDestroy(RpHAnimHierarchy* h);
RwStream* RwStreamReadInt32(RwStream* stream, int* ints, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* reals, unsigned int size);
RwStream* RwStreamRead(RwStream* stream, void* bytes, unsigned int size);
// The atomic's emitter, and steps an atomic's emitter on
Struct_80342E30* RpPrtStdAtomicGetEmitter(RpAtomic* atomic);
RpAtomic* RpPrtStdAtomicUpdate(RpAtomic* atomic, void* dt);
void fn_80351788(RpClump* clump);
RpClump* fn_80351C54(RpClump* clump);
}
char* strlwr(char* s);

// The alpha the fade has worked out (0-255)
unsigned int lbl_804E6930;

// The larger of a and b
static inline float fn_max(float a, float b) {
    return a > b ? a : b;
}

// The emitter's standard settings
static inline Struct_80342E30_Standard* fn_standard(Struct_80342E30* e) {
    return (Struct_80342E30_Standard*)((char*)e + RpPrtStdPropTabGetPropOffset(e->unkC->unk10, 1));
}

// 0x800A6384
Struct_800A6F80::Struct_800A6F80() {
    unk8 = 0;
    unk1C = 0;
    unk20 = 0;
    unk24 = 0.0f;
    unk28 = 1.0f;
    unk2C = 1.0f;
    unk30 = 0;
    unk34 = 5;
    unk38 = 6;
    unk3C = false;
    unk3D = false;
    unk3E = false;
    unkC.center.x = unkC.center.y = unkC.center.z = 0.0f;
    unkC.radius = 0.0f;
}

// 0x800A63F8
Struct_800A6F80::~Struct_800A6F80() {
    fn_800A6710(0);
}

// 0x800A646C
Struct_800A62A4* Struct_800A6F80::fn_vt0C() {
    Struct_800A6F80* o = (Struct_800A6F80*)Struct_800A62A4::fn_vt0C();
    o->unk0 = unk0;
    o->unk24 = unk24;
    o->unk28 = unk28;
    o->unk2C = unk2C;
    o->unk30 = unk30;
    o->unk3C = unk3C;
    o->unk3D = unk3D;
    o->unk3E = unk3E;
    o->unk34 = unk34;
    o->unk38 = unk38;
    o->fn_800A6710(unk8);
    return o;
}

// 0x800A6500
// Restarts an atomic's emitter
static RpAtomic* fn_800A6500(RpAtomic* atomic, void* data) {
    Struct_80342E30* e = RpPrtStdAtomicGetEmitter(atomic);
    if (e != 0) {
        Struct_80342E30_Standard* s = fn_standard(e);
        s->unk40 = 0.0f;
        s->unk8 = 0.0f;
        s->unk3C = 0.0f;
    }
    return atomic;
}

// 0x800A6564
// Works out how long an atomic's emitter lasts (the longest of them, into *data)
static RpAtomic* fn_800A6564(RpAtomic* atomic, void* data) {
    float* longest = (float*)data;
    Struct_80342E30* e = RpPrtStdAtomicGetEmitter(atomic);
    if (e != 0) {
        Struct_80342E30_Standard* s = fn_standard(e);
        float life = s->unk54 + s->unk58;
        float gap = s->unk34 + s->unk38;
        gap = life > gap ? life : gap;
        *longest = *longest > gap ? *longest : gap;
    }
    return atomic;
}

// 0x800A6600
// Steps an atomic's emitter on by *data, keeping its particles' rotations within a turn
static RpAtomic* fn_800A6600(RpAtomic* atomic, void* data) {
    Struct_80342E30* e = RpPrtStdAtomicGetEmitter(atomic);
    if (e != 0) {
        RpPrtStdAtomicUpdate(atomic, data);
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
    }
    return atomic;
}

// 0x800A6710
void Struct_800A6F80::fn_800A6710(RpClump* clump) {
    if (clump == unk8) {
        return;
    }
    fn_800A6860(0);
    if (unk8 != 0) {
        if (unk20 != 0) {
            RpHAnimFrameSetHierarchy(unk20);
            RpHAnimHierarchyDestroy(unk20);
            unk20 = 0;
        }
        RpClumpDestroy(unk8);
    }
    unk24 = 0.0f;
    unk8 = clump;
    if (unk8 != 0) {
        unk8 = fn_80351C54(unk8);
        RpClump* mine = unk8;
        if (mine != 0) {
            fn_80176014()->fn_80176220(mine, 0);
            unk20 = fn_800AE670(unk8);
            if (unk20 != 0) {
                unk20->unk0 |= 0x1000;
            }
            RpClumpForAllAtomics(unk8, fn_800A6564, &unk24);
            if (unk8 != 0) {
                fn_800AF02C(unk8, unk34, unk38);
            }
            RpHAnimHierarchy* original = fn_800AE670(clump);
            if (original != 0 && original->unk20->pCurrentAnim != 0) {
                fn_800A6860(original->unk20->pCurrentAnim);
            }
        } else {
            unk20 = 0;
        }
    } else {
        unk20 = 0;
    }
}

// 0x800A6860
void Struct_800A6F80::fn_800A6860(RtAnimAnimation* anim) {
    if (anim != unk1C) {
        unk1C = anim;
    }
    if (unk1C == 0) {
        return;
    }
    fn_8037CF68(unk20->unk20, unk1C);
    fn_8032C154(unk20);
    if (unk8 != 0 && anim->interpInfo->typeID == 0x101) {
        Struct_800A6860_Key* keys = (Struct_800A6860_Key*)anim->pFrames;
        fn_800ADF84(unk8, &unkC);
        Struct_800A6860_Key* key = keys;
        float reach = 0.0f;
        for (int i = 0; i < unk1C->numFrames; i++, key++) {
            float scale = key->unk24 > key->unk28 ? key->unk24 : key->unk28;
            scale = scale > key->unk2C ? scale : key->unk2C;
            reach = fn_max(reach, unkC.radius * scale);
        }
        unkC.radius = reach;
    }
}

// 0x800A6958
// Sets the alpha of an atomic's particles and materials from the fade
static RpAtomic* fn_800A6958(RpAtomic* atomic, void* data) {
    Struct_800A6F80* fx = (Struct_800A6F80*)data;
    atomic->geometry->flags |= 0x40;
    Struct_800A6958_Atomic* plugin = (Struct_800A6958_Atomic*)((char*)atomic + lbl_804E6940);
    if (!(plugin->unk10 & 0x4000)) {
        unsigned int* flags = (unsigned int*)((char*)atomic->geometry->matList.materials[0] + lbl_804E6948);
        plugin->unk10 |= 0x280;
        plugin->unk16 = lbl_804E6930;
        plugin->unk14 = 7;
        unsigned int old = *flags;
        *flags = (*flags & 0xFFFF87FF) | 0x4000;
        int source = (*flags >> 7) & 0xF;
        if (source == 1) {
            *flags = (*flags & 0xFFFFFF87) | 0x28;
            *flags = (*flags & 0xFFFFF87F) | 0x300;
        }
        plugin->unk24 = *flags;
        *flags = old;
    } else if (fx->unk3D) {
        Struct_80342E30* e = RpPrtStdAtomicGetEmitter(atomic);
        Struct_80342E30_PTank* t = (Struct_80342E30_PTank*)((char*)e + RpPrtStdPropTabGetPropOffset(e->unkC->unk10, 6));
        RpPTankLockStruct lock;
        RpPTankAtomicLock(t->unk18, &lock, 2, 0xC0000000);
        unsigned int n = (*(RpPTankAtomicExtPrv**)((char*)t->unk18 + _rpPTankAtomicDataOffset))->actPCount;
        unsigned char* colour = lock.data;
        int stride = lock.stride;
        for (unsigned int i = 0; i < n; i++) {
            colour[3] = (colour[3] * lbl_804E6930) >> 8;
            colour += stride;
        }
        RpPTankAtomicUnlock(t->unk18);
    }
    return atomic;
}

// 0x800A6BA0
void Struct_800A6F80::fn_vt14(float dt) {
    float step = dt;
    float time;
    unk0 += dt;
    float length = fn_800A6F80();
    if (unk3E && unk0 > length) {
        unk0 = length;
    }
    if (unk0 > length) {
        unk0 = fmod(unk0, length);
        if (unk8 != 0) {
            RpClumpForAllAtomics(unk8, fn_800A6500, 0);
        }
    }
    if (unk1C != 0) {
        time = unk0;
        float duration = unk1C->duration;
        if (time >= duration && unk24 < duration) {
            step = 0.0f;
            if (unk8 != 0) {
                RpClumpForAllAtomics(unk8, fn_800A6500, 0);
            }
        }
        duration = unk1C->duration;
        if (unk24 > duration && time > duration) {
            time = duration;
        }
        RtAnimInterpolatorSetCurrentTime(unk20->unk20, time);
        RpHAnimHierarchyUpdateMatrices(unk20);
    }
    if (unk8 != 0) {
        if (step) {
            RpClumpForAllAtomics(unk8, fn_800A6600, &step);
        }
        time = unk0;
        RpClump* clump = unk8;
        length = fn_800A6F80();
        float phase = time == length ? length : (float)fmod(time, length);
        float f = phase / length;
        f = f < 0.0f ? 0.0f : (f > 1.0f ? 1.0f : f);
        switch (unk30) {
        case 0:
            break;
        case 1:
            f = sin(1.5707964f * f);
            break;
        case 2:
            f = 1.0f - (float)cos(1.5707964f * f);
            break;
        }
        float alpha = f * unk2C + (1.0f - f) * unk28;
        if (unk3C) {
            alpha *= (float)exp(1.0f - alpha);
        }
        lbl_804E6930 = (unsigned int)(255.0f * alpha);
        RpClumpForAllAtomics(clump, fn_800A6958, this);
    }
}

// 0x800A6E0C
void Struct_800A6F80::fn_vt18() {
    if (unk8 != 0) {
        fn_80351788(unk8);
    }
}

// 0x800A6E38
bool Struct_800A6F80::fn_vt1C(RwStream* stream, bool b) {
    Struct_800A62A4::fn_vt1C(stream, b);
    int version;
    RwStreamReadInt32(stream, &version, sizeof(int));
    if (version >= 2) {
        RwStreamReadReal(stream, &unk28, sizeof(float));
        RwStreamReadReal(stream, &unk2C, sizeof(float));
        RwStreamReadInt32(stream, &unk30, sizeof(int));
        RwStreamRead(stream, &unk3C, 1);
    }
    if (version >= 3) {
        RwStreamRead(stream, &unk3D, 1);
    }
    int length;
    char name[0x100];
    RwStreamReadInt32(stream, &length, sizeof(int));
    RwStreamRead(stream, name, length);
    name[length] = 0;
    if (version >= 4) {
        RwStreamReadInt32(stream, &unk34, sizeof(int));
        RwStreamReadInt32(stream, &unk38, sizeof(int));
    }
    strlwr(name);
    Struct_8006784C* r = fn_8006784C(name);
    if (r != 0) {
        RpClump* clump = (RpClump*)r->fn_80067BF0();
        fn_800A6710(clump);
    } else {
        return false;
    }
    return true;
}

// 0x800A6F80
float Struct_800A6F80::fn_800A6F80() {
    float length = unk24;
    if (unk1C != 0) {
        length = unk1C->duration > length ? unk1C->duration : length;
    }
    if (length == 0.0f) {
        return 1.0f;
    }
    return length;
}

// 0x800A6FBC
int Struct_800A6F80::fn_vt10() {
    return 2;
}
