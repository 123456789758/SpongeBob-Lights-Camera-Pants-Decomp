// The file name is made up (the original's isn't known).
// The game's RenderWare plugins: the data on each atomic (the animated material it uses, how it
// fades, the lights lighting it), on each clump (its collision mesh) and on each material (how its
// animation plays), each with the callbacks that make, copy, free, read, write and size it; the call
// that starts them; the font file (its glyphs are found through a hash); and the key frames of the
// texture animations (making a matrix, blending). Clearing an emitter's particles and setting its
// particle textures are in here as well. The names are made up.
// NON-MATCHING: 9 functions
#include "game/rendering/unk_800AEF4C.h"
#include "game/rendering/unk_800AF0F4.h"
#include "game/rendering/unk_800AB6D8.h"
#include "game/rendering/unk_800AAD20.h"
#include "game/effects/unk_800A900C.h"
#include "game/animation/unk_802BA79C.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_8000C478.h"
#include <stdarg.h>
#include <string.h>

// RenderWare (only the parts used)
struct RpAtomic;
struct RpClump;
struct RpWorld;
struct RwStream;
struct RwError {
    /* 0x00 */ int unk0[2];
};

// What a stream's chunk header tells
struct RwChunkHeaderInfo {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ int unk10;
};

// A list of materials
struct RpMaterialList {
    /* 0x00 */ void* unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

// An atomic's particle tank's data
struct RpPTankData {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8[14];
    /* 0x40 */ unsigned int unk40;
    /* 0x44 */ int unk44[24];
    // How many pictures across and down its textures have, and whether it's more than the
    // usual 2 by 1
    /* 0xA4 */ int unkA4;
    /* 0xA8 */ int unkA8;
    /* 0xAC */ int unkAC;
};

// What the game keeps in each clump: its collision mesh
struct Struct_800AF4DC {
    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_8000C478* unk4;
};

// The pictures to set, and how many emitters have been given them
struct Struct_800AF02C_Data {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

extern "C" {
RpAtomic* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
extern int _rpPTankAtomicDataOffset;
RpPrtStdEmitter* fn_80342E30(RpAtomic* atomic);
// Frees a batch of particles
void fn_8033C030(RpPrtStdParticleBatch* batch);
// The world an atomic or a clump is in, and takes it out of it
RpWorld* RpAtomicGetWorld(RpAtomic* atomic);
RpWorld* fn_8035CD58(RpWorld* world, RpAtomic* atomic);
RpWorld* fn_8035D024(RpClump* clump);
RpWorld* fn_8035CF28(RpWorld* world, RpClump* clump);
// The stream
RwStream* RwStreamReadChunkHeaderInfo(RwStream* stream, RwChunkHeaderInfo* info);
RwStream* RwStreamReadInt32(RwStream* stream, int* data, unsigned int size);
RwStream* RwStreamReadInt16(RwStream* stream, short* data, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* data, unsigned int size);
RwStream* RwStreamWriteInt32(RwStream* stream, const int* data, unsigned int size);
RwStream* RwStreamWriteInt16(RwStream* stream, const short* data, unsigned int size);
RwStream* RwStreamWriteReal(RwStream* stream, const float* data, unsigned int size);
// Reads and writes bytes
RwStream* fn_80307F24(RwStream* stream, void* data, unsigned int size);
RwStream* fn_803080C0(RwStream* stream, const void* data, unsigned int size);
RwTexDictionary* fn_80380864(RwStream* stream);
int fn_8038082C(RwTexDictionary* dict);
bool RwTexDictionaryDestroy(RwTexDictionary* dict);
RwError* RwErrorGet(RwError* error);
RpMaterialList* _rpMaterialListInitialize(RpMaterialList* list);
RpMaterialList* _rpMaterialListStreamRead(RwStream* stream, RpMaterialList* list);
bool _rpMaterialListDeinitialize(RpMaterialList* list);
// The plugins
int RpAtomicRegisterPlugin(int size, unsigned int id, void* (*ctor)(void*, int, int),
                           void* (*dtor)(void*, int, int), void* (*copy)(void*, const void*, int, int));
int RpAtomicRegisterPluginStream(unsigned int id, RwStream* (*read)(RwStream*, int, void*, int, int),
                                 RwStream* (*write)(RwStream*, int, const void*, int, int),
                                 int (*size)(const void*, int, int));
int RpClumpRegisterPlugin(int size, unsigned int id, void* (*ctor)(void*, int, int),
                          void* (*dtor)(void*, int, int), void* (*copy)(void*, const void*, int, int));
// RpClumpRegisterPluginStream
int fn_80353854(unsigned int id, RwStream* (*read)(RwStream*, int, void*, int, int),
                RwStream* (*write)(RwStream*, int, const void*, int, int),
                int (*size)(const void*, int, int));
int RpMaterialRegisterPlugin(int size, unsigned int id, void* (*ctor)(void*, int, int),
                             void* (*dtor)(void*, int, int), void* (*copy)(void*, const void*, int, int));
int RpMaterialRegisterPluginStream(unsigned int id, RwStream* (*read)(RwStream*, int, void*, int, int),
                                   RwStream* (*write)(RwStream*, int, const void*, int, int),
                                   int (*size)(const void*, int, int));
// The matrices
RwMatrix* RwMatrixUpdate(RwMatrix* m);
RwMatrix* RwMatrixTranslate(RwMatrix* m, const RwV3d* v, int combine);
RwMatrix* RwMatrixRotate(RwMatrix* m, const RwV3d* axis, float angle, int combine);
// What the texture animations' scheme calls to read, write and size an animation
void fn_8034ED64();
void fn_8034EE48();
void fn_8034EF3C();
}
// The calls the plugins' start ends with: unk_800B04CC.cpp, unk_802BC1DC.cpp (its header
// declares a second RtAnimInterpolatorInfo) and unk_802BA79C.cpp
void fn_800B04CC();
void fn_802BD284();

extern const RwV3d lbl_80392D44;
extern const RwV3d lbl_80392D50;

// 0x800AEF4C
// Sets the particle textures of an atomic's emitter (counting how many)
static RpAtomic* fn_800AEF4C(RpAtomic* atomic, void* data) {
    // NON-MATCHING: first draft
    Struct_800AF02C_Data* d = (Struct_800AF02C_Data*)data;
    RpPrtStdEmitter* emitter = fn_80342E30(atomic);
    if (emitter != 0) {
        RpPrtStdEmitterPTank* tank = (RpPrtStdEmitterPTank*)((char*)emitter + fn_8033E8E8(emitter->unkC->unk10, 6));
        RpPTankData* ptank = *(RpPTankData**)((char*)tank->unk18 + _rpPTankAtomicDataOffset);
        ptank->unkA4 = d->unk4;
        (*(RpPTankData**)((char*)tank->unk18 + _rpPTankAtomicDataOffset))->unkA8 = d->unk8;
        (*(RpPTankData**)((char*)tank->unk18 + _rpPTankAtomicDataOffset))->unk40 |= 0x10000000;
        bool custom = false;
        if (d->unk4 != 2 || d->unk8 != 1) {
            custom = true;
        }
        (*(RpPTankData**)((char*)tank->unk18 + _rpPTankAtomicDataOffset))->unkAC = custom;
        d->unk0++;
    }
    return atomic;
}

// 0x800AF02C
// Sets how many pictures across and down the particle textures of a clump's emitters have (gives how
// many emitters there are)
int fn_800AF02C(void* clump, int x, int y) {
    Struct_800AF02C_Data data;
    data.unk8 = y;
    data.unk4 = x;
    data.unk0 = 0;
    RpClumpForAllAtomics((RpClump*)clump, fn_800AEF4C, &data);
    return data.unk0;
}

// 0x800AF070
// Clears an emitter's particles
void fn_800AF070(RpPrtStdEmitter* emitter) {
    RpPrtStdParticleBatch* first = 0;
    int offset = fn_8033E8E8(emitter->unkC->unk10, 6);
    ((RpPrtStdEmitterPTank*)((char*)emitter + offset))->unk8 = 0;
    RpPrtStdParticleBatch* batch;
    while ((batch = emitter->unk20) != first) {
        if (first == 0) {
            first = batch;
        }
        emitter->unk20 = batch->unk0;
        fn_8033C030(batch);
    }
    emitter->unk20 = 0;
    emitter->unk10 = 0;
}

// 0x800AF0F4
// Starts an atomic's data
static void* fn_800AF0F4(void* atomic, int offset, int size) {
    Struct_800AF0F4* d = (Struct_800AF0F4*)((char*)atomic + offset);
    d->unk14 = 0xFF;
    d->unk15 = 0xFF;
    d->unk4 = 0;
    d->unk0 = 0;
    d->unk10 = 0;
    d->unk12 = 0;
    d->unk20 = -1;
    d->unk8 = 0.0f;
    d->unkC = 0.0f;
    d->unk24 = 0;
    d->unk28 = 0;
    d->unk1CAll = -1;
    d->unk16 = 0;
    d->unk17 = 0;
    d->unk18 = 0;
    d->unk19 = 0;
    d->unk1A = 0;
    d->unk1B = 0;
    return atomic;
}

// 0x800AF154
// Frees an atomic's data: lets go of its material's entry and takes it out of its world
static void* fn_800AF154(void* atomic, int offset, int size) {
    Struct_800AF0F4* d = (Struct_800AF0F4*)((char*)atomic + offset);
    if (d->unk4 != 0) {
        d->unk4->fn_800ABC20((RpAtomic*)atomic);
    }
    if (RpAtomicGetWorld((RpAtomic*)atomic) != 0) {
        fn_8035CD58(RpAtomicGetWorld((RpAtomic*)atomic), (RpAtomic*)atomic);
    }
    return atomic;
}

// 0x800AF1B8
// Copies an atomic's data (the copy shares the material's entry)
static void* fn_800AF1B8(void* dst, const void* src, int offset, int size) {
    // NON-MATCHING: first draft
    Struct_800AF0F4* to = (Struct_800AF0F4*)((char*)dst + offset);
    const Struct_800AF0F4* from = (const Struct_800AF0F4*)((const char*)src + offset);
    Struct_800ABC78* manager = from->unk4;
    if (manager != 0) {
        manager->fn_800AB9FC((RpAtomic*)dst, to->unk0);
    } else {
        to->unk0 = 0;
    }
    to->unk4 = manager;
    to->unk8 = from->unk8;
    to->unkC = from->unkC;
    to->unk10 = from->unk10;
    to->unk12 = from->unk12;
    to->unk14 = from->unk14;
    to->unk15 = from->unk15;
    to->unk18 = from->unk18;
    to->unk19 = from->unk19;
    to->unk1A = from->unk1A;
    to->unk1B = from->unk1B;
    to->unk1CAll = from->unk1CAll;
    to->unk20 = from->unk20;
    to->unk24 = from->unk24;
    to->unk28 = from->unk28;
    return dst;
}

// 0x800AF2A0
// Reads an atomic's data from a stream (older versions kept it differently)
static RwStream* fn_800AF2A0(RwStream* stream, int length, void* atomic, int offset, int size) {
    Struct_800AF0F4* d = (Struct_800AF0F4*)((char*)atomic + offset);
    int version;
    RwStreamReadInt32(stream, &version, 4);
    if ((unsigned int)version >= 13) {
        fn_80307F24(stream, &d->unk14, 1);
    } else {
        int value;
        RwStreamReadInt32(stream, &value, 4);
        d->unk14 = (signed char)value;
    }
    if ((unsigned int)version < 15) {
        int unused;
        RwStreamReadInt32(stream, &unused, 4);
    }
    if ((unsigned int)version >= 9) {
        RwStreamReadInt16(stream, (short*)&d->unk10, 2);
        if ((unsigned int)version >= 10) {
            if ((unsigned int)version < 11) {
                unsigned char unused;
                fn_80307F24(stream, &unused, 1);
            }
            if ((unsigned int)version < 12) {
                unsigned char unused;
                fn_80307F24(stream, &unused, 1);
            }
            if ((unsigned int)version >= 14) {
                RwStreamReadInt16(stream, (short*)&d->unk12, 2);
            }
        } else {
            short unused;
            RwStreamReadInt16(stream, &unused, 2);
        }
    } else {
        RwStreamReadInt32(stream, (int*)&d->unk10, 4);
    }
    if (d->unk10 & 2) {
        RwStreamReadReal(stream, &d->unk8, 4);
    }
    RwStreamReadReal(stream, &d->unkC, 4);
    return stream;
}

// 0x800AF404
// Writes an atomic's data to a stream
static RwStream* fn_800AF404(RwStream* stream, int length, const void* atomic, int offset, int size) {
    int version = 0xF;
    RwStreamWriteInt32(stream, &version, 4);
    const Struct_800AF0F4* d = (const Struct_800AF0F4*)((const char*)atomic + offset);
    fn_803080C0(stream, &d->unk14, 1);
    RwStreamWriteInt16(stream, (const short*)&d->unk10, 2);
    RwStreamWriteInt16(stream, (const short*)&d->unk12, 2);
    if (d->unk10 & 2) {
        RwStreamWriteReal(stream, &d->unk8, 4);
    }
    RwStreamWriteReal(stream, &d->unkC, 4);
    return stream;
}

// 0x800AF4BC
// How many bytes an atomic's data takes in a stream
static int fn_800AF4BC(const void* atomic, int offset, int size) {
    int bytes = 0xD;
    if (((const Struct_800AF0F4*)((const char*)atomic + offset))->unk10 & 2) {
        bytes = 0x11;
    }
    return bytes;
}

// 0x800AF4DC
// Starts a clump's data
static void* fn_800AF4DC(void* clump, int offset, int size) {
    Struct_800AF4DC* d = (Struct_800AF4DC*)((char*)clump + offset);
    d->unk0 = 0;
    d->unk4 = 0;
    return clump;
}

// 0x800AF4F0
// Frees a clump's data: takes it out of its world and lets go of its collision mesh
static void* fn_800AF4F0(void* clump, int offset, int size) {
    // NON-MATCHING: first draft
    Struct_800AF4DC* d = (Struct_800AF4DC*)((char*)clump + offset);
    if (fn_8035D024((RpClump*)clump) != 0) {
        fn_8035CF28(fn_8035D024((RpClump*)clump), (RpClump*)clump);
    }
    if (d->unk4 != 0) {
        d->unk4->fn_8000C524();
    }
    return clump;
}

// 0x800AF554
// Copies a clump's data (the copy shares the collision mesh)
static void* fn_800AF554(void* dst, const void* src, int offset, int size) {
    Struct_800AF4DC* to = (Struct_800AF4DC*)((char*)dst + offset);
    const Struct_800AF4DC* from = (const Struct_800AF4DC*)((const char*)src + offset);
    Struct_8000C478* mesh = from->unk4;
    to->unk0 = from->unk0;
    to->unk4 = mesh;
    if (mesh != 0) {
        mesh->fn_8000C514();
    }
    return dst;
}

// 0x800AF5A4
// Reads a clump's data from a stream (older versions kept other things first)
static RwStream* fn_800AF5A4(RwStream* stream, int length, void* clump, int offset, int size) {
    Struct_800AF4DC* d = (Struct_800AF4DC*)((char*)clump + offset);
    int version;
    RwStreamReadInt32(stream, &version, 4);
    if ((unsigned int)version < 5) {
        int unused;
        RwStreamReadInt32(stream, &unused, 4);
    }
    if ((unsigned int)version >= 2 && (unsigned int)version < 6) {
        RwChunkHeaderInfo header;
        RwStreamReadChunkHeaderInfo(stream, &header);
        RpMaterialList list;
        _rpMaterialListInitialize(&list);
        _rpMaterialListStreamRead(stream, &list);
        _rpMaterialListDeinitialize(&list);
    }
    if ((unsigned int)version >= 4) {
        int hasMesh;
        RwStreamReadInt32(stream, &hasMesh, 4);
        if (hasMesh != 0) {
            d->unk4 = new Struct_8000C478;
            if (!d->unk4->fn_8000C5B0(stream, false)) {
                delete d->unk4;
                d->unk4 = 0;
            }
        }
    }
    return stream;
}

// 0x800AF6B0
// Writes a clump's data to a stream
static RwStream* fn_800AF6B0(RwStream* stream, int length, const void* clump, int offset, int size) {
    int version = 6;
    RwStreamWriteInt32(stream, &version, 4);
    const Struct_800AF4DC* d = (const Struct_800AF4DC*)((const char*)clump + offset);
    int hasMesh = 0;
    if (d->unk4 != 0) {
        hasMesh = 1;
    }
    RwStreamWriteInt32(stream, &hasMesh, 4);
    if (hasMesh != 0) {
        d->unk4->fn_8000C5B0(stream, true);
    }
    return stream;
}

// 0x800AF754
// How many bytes a clump's data takes in a stream
static int fn_800AF754(const void* clump, int offset, int size) {
    Struct_8000C478* mesh = ((const Struct_800AF4DC*)((const char*)clump + offset))->unk4;
    int bytes = 8;
    if (mesh != 0) {
        bytes = mesh->fn_8000CACC() + 8;
    }
    return bytes;
}

// Sets, or gets, the bits of a material's flags from shift on (Struct_800AF790 names them)
static inline void fn_setBits(unsigned int& flags, int shift, int bits, unsigned int v) {
    // NON-MATCHING: first draft
    flags = (flags & ~(((1 << bits) - 1) << shift)) | (v << shift);
}

static inline int fn_bits(unsigned int flags, int shift, int bits) {
    // NON-MATCHING: first draft
    return (flags >> shift) & ((1 << bits) - 1);
}

// 0x800AF790
// Starts a material's data: how its animation plays
static void* fn_800AF790(void* material, int offset, int size) {
    unsigned int& flags = *(unsigned int*)((char*)material + offset);
    flags = 0;
    fn_setBits(flags, 0, 3, 1);
    fn_setBits(flags, 3, 4, 2);
    fn_setBits(flags, 7, 4, 1);
    fn_setBits(flags, 11, 4, 8);
    fn_setBits(flags, 15, 8, 0x80);
    fn_setBits(flags, 23, 1, 1);
    fn_setBits(flags, 24, 2, 0);
    fn_setBits(flags, 29, 1, 1);
    fn_setBits(flags, 30, 1, 1);
    return material;
}

// 0x800AF828
// Frees a material's data (there's nothing to free)
static void* fn_800AF828(void* material, int offset, int size) {
    return material;
}

// 0x800AF82C
// Copies a material's data
static void* fn_800AF82C(void* dst, const void* src, int offset, int size) {
    *(unsigned int*)((char*)dst + offset) = *(const unsigned int*)((const char*)src + offset);
    return dst;
}

// 0x800AF838
// Reads a material's data from a stream (version 3 kept it in pieces)
static RwStream* fn_800AF838(RwStream* stream, int length, void* material, int offset, int size) {
    unsigned int* flags = (unsigned int*)((char*)material + offset);
    int version;
    RwStreamReadInt32(stream, &version, 4);
    if ((unsigned int)version >= 3) {
        if ((unsigned int)version >= 4) {
            RwStreamReadInt32(stream, (int*)flags, 4);
        } else {
            int value;
            unsigned char byte;
            RwStreamReadInt32(stream, &value, 4);
            *flags |= value * 8;
            RwStreamReadInt32(stream, &value, 4);
            *flags |= value << 7;
            RwStreamReadInt32(stream, &value, 4);
            *flags |= value << 11;
            fn_80307F24(stream, &byte, 1);
            *flags |= byte << 15;
            fn_80307F24(stream, &byte, 1);
            *flags |= byte << 24;
        }
    }
    return stream;
}

// 0x800AF958
// Writes a material's data to a stream
static RwStream* fn_800AF958(RwStream* stream, int length, const void* material, int offset, int size) {
    int version = 5;
    RwStreamWriteInt32(stream, &version, 4);
    RwStreamWriteInt32(stream, (const int*)((const char*)material + offset), 4);
    return stream;
}

// 0x800AF9C0
// How many bytes a material's data takes in a stream
static int fn_800AF9C0(const void* material, int offset, int size) {
    return 8;
}

// 0x800AF9C8
// Orders two materials' data
int fn_800AF9C8(const Struct_800AF790* a, const Struct_800AF790* b) {
    // NON-MATCHING: first draft
    int x = *(const unsigned int*)a;
    int y = *(const unsigned int*)b;
    int r = fn_bits(x, 0, 3) - fn_bits(y, 0, 3);
    if (r != 0) {
        return r;
    }
    r = fn_bits(x, 3, 4) - fn_bits(y, 3, 4);
    if (r != 0) {
        return r;
    }
    r = fn_bits(x, 7, 4) - fn_bits(y, 7, 4);
    if (r != 0) {
        return r;
    }
    r = fn_bits(x, 11, 4) - fn_bits(y, 11, 4);
    if (r != 0) {
        return r;
    }
    r = fn_bits(x, 15, 8) - fn_bits(y, 15, 8);
    if (r != 0) {
        return r;
    }
    r = fn_bits(x, 24, 2) - fn_bits(y, 24, 2);
    if (r != 0) {
        return r;
    }
    r = fn_bits(x, 30, 1) - fn_bits(y, 30, 1);
    if (r != 0) {
        return r;
    }
    r = fn_bits(x, 29, 1) - fn_bits(y, 29, 1);
    if (r != 0) {
        return r;
    }
    r = fn_bits(x, 26, 1) - fn_bits(y, 26, 1);
    if (r != 0) {
        return r;
    }
    return fn_bits(x, 28, 1) - fn_bits(y, 28, 1);
}

// 0x800AFA74
// Starts the plugins named by the ids it's given (ended by 0)
int fn_800AFA74(int id, ...) {
    // NON-MATCHING: first draft
    va_list args;
    va_start(args, id);
    while (id != 0) {
        switch (id) {
        case 0xCAFE30:
            lbl_804E6944 = RpClumpRegisterPlugin(8, 0xCAFE30, fn_800AF4DC, fn_800AF4F0, fn_800AF554);
            if (lbl_804E6944 < 0) {
                return 0;
            }
            if (fn_80353854(0xCAFE30, fn_800AF5A4, fn_800AF6B0, fn_800AF754) < 0) {
                return 0;
            }
            break;
        case 0xCAFE40:
            lbl_804E6940 = RpAtomicRegisterPlugin(0x2C, 0xCAFE40, fn_800AF0F4, fn_800AF154, fn_800AF1B8);
            if (lbl_804E6940 < 0) {
                return 0;
            }
            if (RpAtomicRegisterPluginStream(0xCAFE40, fn_800AF2A0, fn_800AF404, fn_800AF4BC) < 0) {
                return 0;
            }
            break;
        case 0xCAFE45:
            lbl_804E6948 = RpMaterialRegisterPlugin(4, 0xCAFE45, fn_800AF790, fn_800AF828, fn_800AF82C);
            RpMaterialRegisterPluginStream(0xCAFE45, fn_800AF838, fn_800AF958, fn_800AF9C0);
            break;
        }
        id = va_arg(args, int);
    }
    fn_800B04CC();
    fn_802BD284();
    fn_800AAC74();
    fn_802BC0F0();
    return 1;
}

// 0x800AFC88
// Starts the font
Struct_800AFC88::Struct_800AFC88() {
    unk30 = 0;
    unk20 = 0;
    fn_800AFCCC();
    unk34 = 1;
}

// 0x800AFCCC
// Frees what the font holds and clears it
void Struct_800AFC88::fn_800AFCCC() {
    if (unk20 != 0) {
        delete[] unk20;
    }
    if (unk30 != 0) {
        RwTexDictionaryDestroy(unk30);
    }
    unk4 = 0;
    unk8 = 0;
    unk10 = 0;
    unk14 = 0;
    unk18 = 0;
    unkC = 0x3F;
    unk1C = 0;
    unk20 = 0;
    unk24 = 0;
    unk28 = 0;
    unk2C = 0;
    unk30 = 0;
    unk0 = 0;
}

// 0x800AFD50
// Gives a reference up (the last one frees the font)
void Struct_800AFC88::fn_800AFD50() {
    if (--unk34 == 0 && this != 0) {
        fn_800AFCCC();
        operator delete(this);
    }
}

// 0x800AFDF4
// Reads the font from a stream (an fx chunk comes first if b is set; false if it can't)
bool Struct_800AFC88::fn_800AFDF4(RwStream* stream, bool b) {
    fn_800AFCCC();
    RwChunkHeaderInfo header;
    if (b) {
        RwStreamReadChunkHeaderInfo(stream, &header);
        if (header.unk0 != 0xCAFE20) {
            return false;
        }
    }
    int nameBytes = 0;
    RwStreamReadInt32(stream, &unk4, 0x18);
    RwStreamReadInt32(stream, &nameBytes, 4);
    fn_800B0298(unk10, nameBytes);
    fn_80307F24(stream, unk24, nameBytes);
    for (int i = 0; i < unk10; i++) {
        RwStreamReadInt16(stream, (short*)&unk28[i], 0x18);
    }
    RwStreamReadChunkHeaderInfo(stream, &header);
    if (header.unk0 != 0x23) {
        return false;
    }
    unk30 = fn_80380864(stream);
    if (unk30 == 0) {
        RwError error;
        RwErrorGet(&error);
        return false;
    }
    fn_800B00AC();
    return true;
}

// 0x800AFF94
// How many bytes the font takes in a stream (0 if it isn't whole)
int Struct_800AFC88::fn_800AFF94() {
    if (unk24 == 0 || unk30 == 0 || unk28 == 0) {
        return 0;
    }
    int bytes = strlen(unk24) + 1;
    bytes += unk10 * 0x18;
    bytes += 0x24;
    bytes += fn_8038082C(unk30);
    return bytes;
}

// 0x800B0018
// The glyph for a character (the default one if the font hasn't it, 0 if it has no glyphs)
const Struct_800B0018* fn_800B0018(Struct_800AFC88* font, short c) {
    // NON-MATCHING: first draft
    if (font->unk10 == 0) {
        return 0;
    }
    const Struct_800B0018* glyphs = font->unk28;
    short i = font->unk2C[c % 127];
    while (i != -1) {
        const Struct_800B0018* glyph = &glyphs[i];
        if (glyph->unk0 == c) {
            return glyph;
        }
        i = glyph->unk12;
    }
    return &font->unk28[font->unk1C];
}

// The index of the glyph for a character (-1 if the font hasn't it)
static inline int fn_findGlyph(Struct_800AFC88* font, short c) {
    // NON-MATCHING: first draft
    if (font->unk10 == 0) {
        return -1;
    }
    short i = font->unk2C[c % 127];
    while (i != -1) {
        if (font->unk28[i].unk0 == c) {
            return i;
        }
        i = font->unk28[i].unk12;
    }
    return -1;
}

// 0x800B00AC
// Makes the hash of the glyphs (127 chains, newest first), and finds the default character's glyph
void Struct_800AFC88::fn_800B00AC() {
    // NON-MATCHING: first draft
    int i;
    for (i = 0; i < 127; i++) {
        unk2C[i] = -1;
    }
    for (i = 0; i < unk10; i++) {
        unk28[i].unk12 = -1;
    }
    for (i = 0; i < unk10; i++) {
        Struct_800B0018* glyph = &unk28[i];
        int slot = glyph->unk0 % 127;
        short next = unk2C[slot];
        if (next != -1) {
            glyph->unk12 = next;
        }
        unk2C[slot] = i;
    }
    unk1C = fn_findGlyph(this, unkC);
    if (unk1C == -1) {
        unk1C = 0;
    }
}

// 0x800B0298
// Makes room for count glyphs and bytes of name: the glyphs, the hash and the name in one block
void Struct_800AFC88::fn_800B0298(int count, int bytes) {
    // NON-MATCHING: first draft
    int glyphBytes = count * 0x18;
    char* block = new char[bytes + glyphBytes + 0x10B];
    unk20 = block;
    unk28 = (Struct_800B0018*)block;
    char* hash = (char*)(((int)(block + glyphBytes) + 3) & ~3);
    unk2C = (short*)hash;
    unk24 = (char*)(((int)hash + 0x101) & ~3);
}

// 0x800B02FC
// The texture animation's key frame as a matrix: its scale and shear, turning about the texture's
// middle, then its move
void fn_800B02FC(void* result, void* frame) {
    // NON-MATCHING: first draft
    RwMatrix* m = (RwMatrix*)result;
    Struct_800B02FC_Key* key = (Struct_800B02FC_Key*)frame;
    const RwV3d axis = {0.0f, 0.0f, 1.0f};
    m->unk0.x = key->unkC;
    m->unk0.y = key->unk14;
    m->unk0.z = 0.0f;
    m->unk10.x = 0.0f;
    m->unk10.y = key->unk10;
    m->unk10.z = 0.0f;
    m->unk20.x = 0.0f;
    m->unk20.y = 0.0f;
    m->unk20.z = 0.0f;
    m->unk30.x = key->unk18;
    m->unk30.y = key->unk1C;
    m->unk30.z = 0.0f;
    RwMatrixUpdate(m);
    RwMatrixTranslate(m, &lbl_80392D44, 2);
    RwMatrixRotate(m, &axis, 180.0f * (key->unk8 / 3.1415927f), 2);
    RwMatrixTranslate(m, &lbl_80392D50, 2);
}

// 0x800B03E8
// Copies a key frame's values
void fn_800B03E8(void* to, void* from) {
    Struct_800B02FC_Key* out = (Struct_800B02FC_Key*)to;
    Struct_800B02FC_Key* in = (Struct_800B02FC_Key*)from;
    out->unk8 = in->unk8;
    out->unkC = in->unkC;
    out->unk10 = in->unk10;
    out->unk14 = in->unk14;
    out->unk18 = in->unk18;
    out->unk1C = in->unk1C;
}

// 0x800B041C
// Blends two key frames (t is how far between; the turn goes the short way round)
void fn_800B041C(void* to, void* from1, void* from2, float t) {
    Struct_800B02FC_Key* out = (Struct_800B02FC_Key*)to;
    Struct_800B02FC_Key* a = (Struct_800B02FC_Key*)from1;
    Struct_800B02FC_Key* b = (Struct_800B02FC_Key*)from2;
    float turn = b->unk8 - a->unk8;
    if (turn < -3.1415927f) {
        turn += 6.2831855f;
    } else if (turn > 3.1415927f) {
        turn -= 6.2831855f;
    }
    out->unk8 = t * turn + a->unk8;
    out->unkC = t * (b->unkC - a->unkC) + a->unkC;
    out->unk10 = t * (b->unk10 - a->unk10) + a->unk10;
    out->unk14 = t * (b->unk14 - a->unk14) + a->unk14;
    out->unk18 = t * (b->unk18 - a->unk18) + a->unk18;
    out->unk1C = t * (b->unk1C - a->unk1C) + a->unk1C;
}

// 0x800B04C4
// Does nothing (what the texture animation scheme calls where it has nothing to do)
void fn_800B04C4() {
}

// 0x800B04C8
void fn_800B04C8() {
}

// What the texture animations' scheme gives RenderWare
Struct_803960A8 lbl_803960A8 = {
    0xCAFE71, 0x20, 0x20, fn_800B02FC, fn_800B041C, fn_800B03E8, fn_800B04C8, fn_800B04C4,
    fn_8034ED64, fn_8034EE48, fn_8034EF3C, 0x44,
};
