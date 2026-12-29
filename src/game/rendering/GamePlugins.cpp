// The file name is made up (the original's isn't known).
// The game's RenderWare plugins (their callbacks for atomic, clump and material data), emitter
// helpers and font files. The names are made up; unknown things keep their address names.
#include "game/rendering/GamePlugins.h"
#include "game/rendering/PluginData.h"
#include "game/rendering/MaterialManager.h"
#include "game/rendering/LightManager.h"
#include "game/effects/ParticleTrail.h"
#include "game/animation/PackedKeyFrames.h"
#include "game/animation/HalfKeyFrames.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/files/RwStreamTypes.h"
#include "engine/rendering/RwMaterial.h"
#include "engine/rendering/RwPTank.h"
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

// RenderWare (only the parts used)
struct RpAtomic;
struct RpClump;
struct RpWorld;
struct RwStream;
struct RwError {
    /* 0x00 */ int unk0[2];  // part of RenderWare's struct, not used here
};

// The blend modes to set, and a count of the emitters that got them
struct EmitterBlend {
    /* 0x00 */ int m_emitterCount;
    /* 0x04 */ int m_srcBlend;
    /* 0x08 */ int m_destBlend;
};

extern "C" {
RpAtomic* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
extern int _rpPTankAtomicDataOffset;
ParticleEmitter* RpPrtStdAtomicGetEmitter(RpAtomic* atomic);
void RpPrtStdParticleBatchDestroy(ParticleBatch* batch);
RpWorld* RpAtomicGetWorld(RpAtomic* atomic);
RpWorld* fn_8035CD58(RpWorld* world, RpAtomic* atomic);
RpWorld* fn_8035D024(RpClump* clump);
RpWorld* fn_8035CF28(RpWorld* world, RpClump* clump);
RwStream* RwStreamReadChunkHeaderInfo(RwStream* stream, RwChunkHeaderInfo* info);
RwStream* RwStreamReadInt32(RwStream* stream, int* data, unsigned int size);
RwStream* RwStreamReadInt16(RwStream* stream, short* data, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* data, unsigned int size);
RwStream* RwStreamWriteInt32(RwStream* stream, const int* data, unsigned int size);
RwStream* RwStreamWriteInt16(RwStream* stream, const short* data, unsigned int size);
RwStream* RwStreamWriteReal(RwStream* stream, const float* data, unsigned int size);
RwStream* RwStreamRead(RwStream* stream, void* data, unsigned int size);
RwStream* RwStreamWrite(RwStream* stream, const void* data, unsigned int size);
RwTexDictionary* RtPITexDictionaryStreamRead(RwStream* stream);
int RtPITexDictionaryStreamGetSize(RwTexDictionary* dict);
bool RwTexDictionaryDestroy(RwTexDictionary* dict);
RwError* RwErrorGet(RwError* error);
RpMaterialList* _rpMaterialListInitialize(RpMaterialList* list);
RpMaterialList* _rpMaterialListStreamRead(RwStream* stream, RpMaterialList* list);
bool _rpMaterialListDeinitialize(RpMaterialList* list);
int RpAtomicRegisterPlugin(int size, unsigned int id, void* (*ctor)(void*, int, int),
                           void* (*dtor)(void*, int, int), void* (*copy)(void*, const void*, int, int));
int RpAtomicRegisterPluginStream(unsigned int id, RwStream* (*read)(RwStream*, int, void*, int, int),
                                 RwStream* (*write)(RwStream*, int, const void*, int, int),
                                 int (*size)(const void*, int, int));
int RpClumpRegisterPlugin(int size, unsigned int id, void* (*ctor)(void*, int, int),
                          void* (*dtor)(void*, int, int), void* (*copy)(void*, const void*, int, int));
// Registers a clump plugin's stream callbacks
int fn_80353854(unsigned int id, RwStream* (*read)(RwStream*, int, void*, int, int),
                RwStream* (*write)(RwStream*, int, const void*, int, int),
                int (*size)(const void*, int, int));
int RpMaterialRegisterPlugin(int size, unsigned int id, void* (*ctor)(void*, int, int),
                             void* (*dtor)(void*, int, int), void* (*copy)(void*, const void*, int, int));
int RpMaterialRegisterPluginStream(unsigned int id, RwStream* (*read)(RwStream*, int, void*, int, int),
                                   RwStream* (*write)(RwStream*, int, const void*, int, int),
                                   int (*size)(const void*, int, int));
}
// Registers the texture animation schemes (game/system/ResetAndDisc.cpp)
void RegisterTextureAnimScheme();

// 0x800AEF4C
static RpAtomic* SetAtomicEmitterBlend(RpAtomic* a_atomic, void* a_data) {
    EmitterBlend* blend = (EmitterBlend*)a_data;
    ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
    // without a PTank the offset is -1: there is no tank to set the blend of
#if AVOID_UB
    if (emitter != 0 && RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6) != -1)
#else
    if (emitter != 0)
#endif
    {
        ParticleEmitterPTank* tank =
            (ParticleEmitterPTank*)((char*)emitter + RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6));
        RpPTankAtomicExtPrv* tankData =
            *(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset);
        tankData->publicData.srcBlend = blend->m_srcBlend;
        (*(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset))
            ->publicData.dstBlend = blend->m_destBlend;
        // RenderWare's flag for changed blend modes
        (*(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset))->instFlags |= 0x10000000;
        bool isBlended = blend->m_srcBlend != 2 || blend->m_destBlend != 1;
        (*(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset))
            ->publicData.vertexAlphaBlend = isBlended;
        blend->m_emitterCount++;
    }
    return a_atomic;
}

// 0x800AF02C
int SetClumpEmitterBlend(void* a_clump, int a_srcBlend, int a_destBlend) {
    EmitterBlend blend;
    blend.m_destBlend = a_destBlend;
    blend.m_srcBlend = a_srcBlend;
    blend.m_emitterCount = 0;
    RpClumpForAllAtomics((RpClump*)a_clump, SetAtomicEmitterBlend, &blend);
    return blend.m_emitterCount;
}

// 0x800AF070
// Destroys all of an emitter's particle batches
void ClearEmitterParticles(ParticleEmitter* a_emitter) {
    ParticleBatch* first = 0;
    int offset = RpPrtStdPropTabGetPropOffset(a_emitter->m_class->m_properties, 6);
#if AVOID_UB
    // without a PTank the offset is -1: there's no particle count to clear
    if (offset != -1) {
        ((ParticleEmitterPTank*)((char*)a_emitter + offset))->m_particleCount = 0;
    }
#else
    ((ParticleEmitterPTank*)((char*)a_emitter + offset))->m_particleCount = 0;
#endif
    ParticleBatch* batch;
    while ((batch = a_emitter->m_batches) != first) {
        if (first == 0) {
            first = batch;
        }
        a_emitter->m_batches = batch->m_next;
        RpPrtStdParticleBatchDestroy(batch);
    }
    a_emitter->m_batches = 0;
    a_emitter->m_batchCount = 0;
}

// 0x800AF0F4
static void* AtomicDataConstruct(void* a_atomic, int a_offset, int a_size) {
    AtomicData* data = (AtomicData*)((char*)a_atomic + a_offset);
    data->m_pass = 0xFF;
    data->m_savedPass = 0xFF;
    data->m_manager = 0;
    data->m_material = 0;
    data->m_flags = 0;
    data->unk12 = 0;
    data->m_drawStamp = -1;
    data->m_spinSpeed = 0.0f;
    data->m_cullRadius = 0.0f;
    data->m_fadeMaterialData = 0;
    data->m_renderCallBack = 0;
    data->m_allLights = -1;
    data->m_alphaScale = 0;
    data->unk17 = 0;
    data->m_tint[0] = 0;
    data->m_tint[1] = 0;
    data->m_tint[2] = 0;
    data->m_tint[3] = 0;
    return a_atomic;
}

// 0x800AF154
// Releases the material entry and takes the atomic out of its world
static void* AtomicDataDestruct(void* a_atomic, int a_offset, int a_size) {
    AtomicData* data = (AtomicData*)((char*)a_atomic + a_offset);
    if (data->m_manager != 0) {
        data->m_manager->RemoveAtomic((RpAtomic*)a_atomic);
    }
    if (RpAtomicGetWorld((RpAtomic*)a_atomic) != 0) {
        fn_8035CD58(RpAtomicGetWorld((RpAtomic*)a_atomic), (RpAtomic*)a_atomic);
    }
    return a_atomic;
}

// 0x800AF1B8
static void* AtomicDataCopy(void* a_dest, const void* a_source, int a_offset, int a_size) {
    AtomicData* to = (AtomicData*)((char*)a_dest + a_offset);
    const AtomicData* from = (const AtomicData*)((const char*)a_source + a_offset);
    MaterialManager* manager = from->m_manager;
    RpAtomic* atomic = (RpAtomic*)a_dest;
    if (manager != 0) {
        manager->AddAtomic(atomic, to->m_material);
    } else {
        to->m_material = 0;
    }
    to->m_manager = manager;
    to->m_spinSpeed = from->m_spinSpeed;
    to->m_cullRadius = from->m_cullRadius;
    to->m_flags = from->m_flags;
    to->unk12 = from->unk12;
    to->m_pass = from->m_pass;
    to->m_savedPass = from->m_savedPass;
    to->m_tint[0] = from->m_tint[0];
    to->m_tint[1] = from->m_tint[1];
    to->m_tint[2] = from->m_tint[2];
    to->m_tint[3] = from->m_tint[3];
    to->m_allLights = from->m_allLights;
    to->m_drawStamp = from->m_drawStamp;
    to->m_fadeMaterialData = from->m_fadeMaterialData;
    to->m_renderCallBack = from->m_renderCallBack;
    return a_dest;
}

// 0x800AF2A0
static RwStream* AtomicDataRead(RwStream* a_stream, int a_length, void* a_atomic, int a_offset, int a_size) {
    AtomicData* data = (AtomicData*)((char*)a_atomic + a_offset);
    int version;
    RwStreamReadInt32(a_stream, &version, 4);
    if ((unsigned int)version >= 13) {
        RwStreamRead(a_stream, &data->m_pass, 1);
    } else {
        int value;
        RwStreamReadInt32(a_stream, &value, 4);
        data->m_pass = (signed char)value;
    }
    if ((unsigned int)version < 15) {
        int unused;
        RwStreamReadInt32(a_stream, &unused, 4);
    }
    if ((unsigned int)version >= 9) {
        RwStreamReadInt16(a_stream, (short*)&data->m_flags, 2);
        if ((unsigned int)version >= 10) {
            if ((unsigned int)version < 11) {
                unsigned char unused;
                RwStreamRead(a_stream, &unused, 1);
            }
            if ((unsigned int)version < 12) {
                unsigned char unused;
                RwStreamRead(a_stream, &unused, 1);
            }
            if ((unsigned int)version >= 14) {
                RwStreamReadInt16(a_stream, (short*)&data->unk12, 2);
            }
        } else {
            short unused;
            RwStreamReadInt16(a_stream, &unused, 2);
        }
    } else {
        RwStreamReadInt32(a_stream, (int*)&data->m_flags, 4);
    }
    if (data->m_flags & ATOMIC_BILLBOARD) {
        RwStreamReadReal(a_stream, &data->m_spinSpeed, 4);
    }
    RwStreamReadReal(a_stream, &data->m_cullRadius, 4);
    return a_stream;
}

// 0x800AF404
static RwStream* AtomicDataWrite(RwStream* a_stream, int a_length, const void* a_atomic, int a_offset, int a_size) {
    int version = 0xF;
    RwStreamWriteInt32(a_stream, &version, 4);
    const AtomicData* data = (const AtomicData*)((const char*)a_atomic + a_offset);
    RwStreamWrite(a_stream, &data->m_pass, 1);
    RwStreamWriteInt16(a_stream, (const short*)&data->m_flags, 2);
    RwStreamWriteInt16(a_stream, (const short*)&data->unk12, 2);
    if (data->m_flags & ATOMIC_BILLBOARD) {
        RwStreamWriteReal(a_stream, &data->m_spinSpeed, 4);
    }
    RwStreamWriteReal(a_stream, &data->m_cullRadius, 4);
    return a_stream;
}

// 0x800AF4BC
static int AtomicDataGetSize(const void* a_atomic, int a_offset, int a_size) {
    int bytes = 0xD;
    if (((const AtomicData*)((const char*)a_atomic + a_offset))->m_flags & ATOMIC_BILLBOARD) {
        bytes = 0x11;
    }
    return bytes;
}

// 0x800AF4DC
static void* ClumpDataConstruct(void* a_clump, int a_offset, int a_size) {
    ClumpData* data = (ClumpData*)((char*)a_clump + a_offset);
    data->m_cullSphere = 0;
    data->m_collisionMesh = 0;
    return a_clump;
}

// 0x800AF4F0
// Takes the clump out of its world and releases its collision mesh
static void* ClumpDataDestruct(void* a_clump, int a_offset, int a_size) {
    RpClump* clump = (RpClump*)a_clump;
    ClumpData* data = (ClumpData*)((char*)a_clump + a_offset);
    if (fn_8035D024(clump) != 0) {
        fn_8035CF28(fn_8035D024(clump), clump);
    }
    if (data->m_collisionMesh != 0) {
        data->m_collisionMesh->Release();
    }
    return a_clump;
}

// 0x800AF554
// The copy shares the collision mesh
static void* ClumpDataCopy(void* a_dest, const void* a_source, int a_offset, int a_size) {
    ClumpData* to = (ClumpData*)((char*)a_dest + a_offset);
    const ClumpData* from = (const ClumpData*)((const char*)a_source + a_offset);
    CollisionMeshData* mesh = from->m_collisionMesh;
    to->m_cullSphere = from->m_cullSphere;
    to->m_collisionMesh = mesh;
    if (mesh != 0) {
        mesh->AddRef();
    }
    return a_dest;
}

// 0x800AF5A4
static RwStream* ClumpDataRead(RwStream* a_stream, int a_length, void* a_clump, int a_offset, int a_size) {
    ClumpData* data = (ClumpData*)((char*)a_clump + a_offset);
    int version;
    RwStreamReadInt32(a_stream, &version, 4);
    if ((unsigned int)version < 5) {
        int unused;
        RwStreamReadInt32(a_stream, &unused, 4);
    }
    if ((unsigned int)version >= 2 && (unsigned int)version < 6) {
        // An old material list, read and dropped
        RwChunkHeaderInfo header;
        RwStreamReadChunkHeaderInfo(a_stream, &header);
        RpMaterialList list;
        _rpMaterialListInitialize(&list);
        _rpMaterialListStreamRead(a_stream, &list);
        _rpMaterialListDeinitialize(&list);
    }
    if ((unsigned int)version >= 4) {
        int hasMesh;
        RwStreamReadInt32(a_stream, &hasMesh, 4);
        if (hasMesh != 0) {
            data->m_collisionMesh = new CollisionMeshData;
            if (!data->m_collisionMesh->Serialize(a_stream, false)) {
                delete data->m_collisionMesh;
                data->m_collisionMesh = 0;
            }
        }
    }
    return a_stream;
}

// 0x800AF6B0
static RwStream* ClumpDataWrite(RwStream* a_stream, int a_length, const void* a_clump, int a_offset, int a_size) {
    int version = 6;
    RwStreamWriteInt32(a_stream, &version, 4);
    const ClumpData* data = (const ClumpData*)((const char*)a_clump + a_offset);
    int hasMesh = 0;
    if (data->m_collisionMesh != 0) {
        hasMesh = 1;
    }
    RwStreamWriteInt32(a_stream, &hasMesh, 4);
    if (hasMesh != 0) {
        data->m_collisionMesh->Serialize(a_stream, true);
    }
    return a_stream;
}

// 0x800AF754
static int ClumpDataGetSize(const void* a_clump, int a_offset, int a_size) {
    CollisionMeshData* mesh = ((const ClumpData*)((const char*)a_clump + a_offset))->m_collisionMesh;
    int bytes = 8;
    if (mesh != 0) {
        bytes = mesh->GetStreamSize() + 8;
    }
    return bytes;
}

// Writes and reads bits a_shift and up of a material data word (see MaterialData)
static inline void SetBits(unsigned int& a_word, int a_shift, int a_count, unsigned int a_value) {
    a_word = (a_word & ~(((1 << a_count) - 1) << a_shift)) | (a_value << a_shift);
}

static inline int GetBits(unsigned int a_word, int a_shift, int a_count) {
    return (a_word >> a_shift) & ((1 << a_count) - 1);
}

// 0x800AF790
static void* MaterialDataConstruct(void* a_material, int a_offset, int a_size) {
    unsigned int& flags = *(unsigned int*)((char*)a_material + a_offset);
    flags = 0;
    SetBits(flags, MATERIAL_CULL_MODE_SHIFT, 3, 1);
    SetBits(flags, MATERIAL_SRC_BLEND_SHIFT, 4, 2);
    SetBits(flags, MATERIAL_DEST_BLEND_SHIFT, 4, 1);
    SetBits(flags, MATERIAL_ALPHA_FUNC_SHIFT, 4, 8);
    SetBits(flags, MATERIAL_ALPHA_REF_SHIFT, 8, 0x80);
    SetBits(flags, MATERIAL_Z_TEST_SHIFT, 1, 1);
    SetBits(flags, MATERIAL_ANIM_TYPE_SHIFT, 2, 0);
    SetBits(flags, MATERIAL_PLAYING_SHIFT, 1, 1);
    SetBits(flags, MATERIAL_LOOPED_SHIFT, 1, 1);
    return a_material;
}

// 0x800AF828
static void* MaterialDataDestruct(void* a_material, int a_offset, int a_size) {
    return a_material;
}

// 0x800AF82C
static void* MaterialDataCopy(void* a_dest, const void* a_source, int a_offset, int a_size) {
    *(unsigned int*)((char*)a_dest + a_offset) = *(const unsigned int*)((const char*)a_source + a_offset);
    return a_dest;
}

// 0x800AF838
// Version 3 stored the fields one by one
static RwStream* MaterialDataRead(RwStream* a_stream, int a_length, void* a_material, int a_offset, int a_size) {
    unsigned int* flags = (unsigned int*)((char*)a_material + a_offset);
    int version;
    RwStreamReadInt32(a_stream, &version, 4);
    if ((unsigned int)version >= 3) {
        if ((unsigned int)version >= 4) {
            RwStreamReadInt32(a_stream, (int*)flags, 4);
        } else {
            int value;
            unsigned char byte;
            //! @bug: the fields are ORed onto the constructor's defaults, so a version 3 source
            //! blend of 5 loads as 7. Nothing uses this: the game's materials are version 5.
#if FIX_BUGS
            // the stored values replace the defaults
            SetBits(*flags, MATERIAL_SRC_BLEND_SHIFT, 4, 0);
            SetBits(*flags, MATERIAL_DEST_BLEND_SHIFT, 4, 0);
            SetBits(*flags, MATERIAL_ALPHA_FUNC_SHIFT, 4, 0);
            SetBits(*flags, MATERIAL_ALPHA_REF_SHIFT, 8, 0);
            SetBits(*flags, MATERIAL_ANIM_TYPE_SHIFT, 2, 0);
#endif
            RwStreamReadInt32(a_stream, &value, 4);
            *flags |= value << MATERIAL_SRC_BLEND_SHIFT;
            RwStreamReadInt32(a_stream, &value, 4);
            *flags |= value << MATERIAL_DEST_BLEND_SHIFT;
            RwStreamReadInt32(a_stream, &value, 4);
            *flags |= value << MATERIAL_ALPHA_FUNC_SHIFT;
            RwStreamRead(a_stream, &byte, 1);
            *flags |= byte << MATERIAL_ALPHA_REF_SHIFT;
            RwStreamRead(a_stream, &byte, 1);
            *flags |= byte << MATERIAL_ANIM_TYPE_SHIFT;
        }
    }
    return a_stream;
}

// 0x800AF958
static RwStream* MaterialDataWrite(RwStream* a_stream, int a_length, const void* a_material, int a_offset, int a_size) {
    int version = 5;
    RwStreamWriteInt32(a_stream, &version, 4);
    RwStreamWriteInt32(a_stream, (const int*)((const char*)a_material + a_offset), 4);
    return a_stream;
}

// 0x800AF9C0
static int MaterialDataGetSize(const void* a_material, int a_offset, int a_size) {
    return 8;
}

// 0x800AF9C8
// Compares the fields but not the z test, unk27 and whether each atomic gets its own copy
int CompareMaterialData(const MaterialData* a_first, const MaterialData* a_second) {
    int first = *(const unsigned int*)a_first;
    int second = *(const unsigned int*)a_second;
    int order = GetBits(first, MATERIAL_CULL_MODE_SHIFT, 3) - GetBits(second, MATERIAL_CULL_MODE_SHIFT, 3);
    if (order != 0) {
        return order;
    }
    order = GetBits(first, MATERIAL_SRC_BLEND_SHIFT, 4) - GetBits(second, MATERIAL_SRC_BLEND_SHIFT, 4);
    if (order != 0) {
        return order;
    }
    order = GetBits(first, MATERIAL_DEST_BLEND_SHIFT, 4) - GetBits(second, MATERIAL_DEST_BLEND_SHIFT, 4);
    if (order != 0) {
        return order;
    }
    order = GetBits(first, MATERIAL_ALPHA_FUNC_SHIFT, 4) - GetBits(second, MATERIAL_ALPHA_FUNC_SHIFT, 4);
    if (order != 0) {
        return order;
    }
    order = GetBits(first, MATERIAL_ALPHA_REF_SHIFT, 8) - GetBits(second, MATERIAL_ALPHA_REF_SHIFT, 8);
    if (order != 0) {
        return order;
    }
    order = GetBits(first, MATERIAL_ANIM_TYPE_SHIFT, 2) - GetBits(second, MATERIAL_ANIM_TYPE_SHIFT, 2);
    if (order != 0) {
        return order;
    }
    order = GetBits(first, MATERIAL_LOOPED_SHIFT, 1) - GetBits(second, MATERIAL_LOOPED_SHIFT, 1);
    if (order != 0) {
        return order;
    }
    order = GetBits(first, MATERIAL_PLAYING_SHIFT, 1) - GetBits(second, MATERIAL_PLAYING_SHIFT, 1);
    if (order != 0) {
        return order;
    }
    // Whether it overrides the cull mode, then unk28
    order = GetBits(first, MATERIAL_OVERRIDES_CULL_SHIFT, 1) - GetBits(second, MATERIAL_OVERRIDES_CULL_SHIFT, 1);
    int lastOrder = GetBits(first, MATERIAL_UNK28_SHIFT, 1) - GetBits(second, MATERIAL_UNK28_SHIFT, 1);
    if (order != 0) {
        lastOrder = order;
    }
    return lastOrder;
}

// 0x800AFA74
int AttachGamePlugins(int a_id, ...) {
    va_list args;
    va_start(args, a_id);
    unsigned int plugin = a_id;
    while (plugin != 0) {
        switch (plugin) {
        case 0xCAFE30:
            g_clumpDataOffset =
                RpClumpRegisterPlugin(8, 0xCAFE30, ClumpDataConstruct, ClumpDataDestruct, ClumpDataCopy);
            if (g_clumpDataOffset < 0) {
                return 0;
            }
            if (fn_80353854(0xCAFE30, ClumpDataRead, ClumpDataWrite, ClumpDataGetSize) < 0) {
                return 0;
            }
            break;
        case 0xCAFE40:
            g_atomicDataOffset = RpAtomicRegisterPlugin(0x2C, 0xCAFE40, AtomicDataConstruct, AtomicDataDestruct,
                                                        AtomicDataCopy);
            if (g_atomicDataOffset < 0) {
                return 0;
            }
            if (RpAtomicRegisterPluginStream(0xCAFE40, AtomicDataRead, AtomicDataWrite, AtomicDataGetSize) < 0) {
                return 0;
            }
            break;
        case 0xCAFE45:
            g_materialDataOffset = RpMaterialRegisterPlugin(4, 0xCAFE45, MaterialDataConstruct, MaterialDataDestruct,
                                                            MaterialDataCopy);
            RpMaterialRegisterPluginStream(0xCAFE45, MaterialDataRead, MaterialDataWrite, MaterialDataGetSize);
            break;
        }
        plugin = va_arg(args, int);
    }
    RegisterTextureAnimScheme();
    RegisterHalfKeyScheme();
    RegisterScaleKeyScheme();
    RegisterPackedKeyScheme();
    return 1;
}

// 0x800AFC88
Font::Font() {
    m_textures = 0;
    m_block = 0;
    Clear();
    m_refCount = 1;
}

// 0x800AFCCC
void Font::Clear() {
    if (m_block != 0) {
        delete[] m_block;
    }
    if (m_textures != 0) {
        RwTexDictionaryDestroy(m_textures);
    }
    m_pointSize = 0;
    m_pageCount = 0;
    m_glyphCount = 0;
    m_ascent = 0;
    m_descent = 0;
    m_defaultChar = 0x3F;
    m_defaultGlyph = 0;
    m_block = 0;
    m_name = 0;
    m_glyphs = 0;
    m_hash = 0;
    m_textures = 0;
    m_resource = 0;
}

// 0x800AFD50
void Font::Release() {
    if (--m_refCount == 0 && this != 0) {
        Clear();
        operator delete(this);
    }
}

// 0x800AFDF4
bool Font::Load(RwStream* a_stream, bool a_hasHeader) {
    Clear();
    RwChunkHeaderInfo header;
    if (a_hasHeader) {
        RwStreamReadChunkHeaderInfo(a_stream, &header);
        if (header.type != 0xCAFE20) {
            return false;
        }
    }
    int nameBytes = 0;
    // m_pointSize to m_descent at once
#if AVOID_UB
    // one read through a single member would write past it: read the six values into an array
    int values[6] = {m_pointSize, m_pageCount, m_defaultChar, m_glyphCount, m_ascent, m_descent};
    RwStreamReadInt32(a_stream, values, sizeof(values));
    m_pointSize = values[0];
    m_pageCount = values[1];
    m_defaultChar = values[2];
    m_glyphCount = values[3];
    m_ascent = values[4];
    m_descent = values[5];
#else
    RwStreamReadInt32(a_stream, &m_pointSize, 0x18);
#endif
    RwStreamReadInt32(a_stream, &nameBytes, 4);
    Allocate(m_glyphCount, nameBytes);
    RwStreamRead(a_stream, m_name, nameBytes);
    for (int i = 0; i < m_glyphCount; i++) {
        RwStreamReadInt16(a_stream, (short*)&m_glyphs[i], sizeof(Glyph));
    }
    RwStreamReadChunkHeaderInfo(a_stream, &header);
    if (header.type != 0x23) { // a platform independent texture dictionary
        return false;
    }
    m_textures = RtPITexDictionaryStreamRead(a_stream);
    if (m_textures == 0) {
        RwError error;
        RwErrorGet(&error);
        return false;
    }
    BuildHash();
    return true;
}

// 0x800AFF94
int Font::GetStreamSize() {
    if (m_name == 0 || m_textures == 0 || m_glyphs == 0) {
        return 0;
    }
    int bytes = strlen(m_name) + 1;
    bytes += m_glyphCount * sizeof(Glyph);
    bytes += 0x24;
    bytes += RtPITexDictionaryStreamGetSize(m_textures);
    return bytes;
}

// 0x800B0018
const Glyph* FindGlyph(const Font* a_font, short a_char) {
    if (a_font->m_glyphCount == 0) {
        return 0;
    }
    int code = a_char;
#if AVOID_UB
    // characters from 0x8000 up are negative here, which would index before the table
    short index = a_font->m_hash[(unsigned short)code % Font::HASH_SIZE];
#else
    short index = a_font->m_hash[code % Font::HASH_SIZE];
#endif
    while (index != -1) {
        const Glyph* glyph = &a_font->m_glyphs[index];
        if (glyph->m_char == code) {
            return glyph;
        }
        index = glyph->m_next;
    }
    return &a_font->m_glyphs[a_font->m_defaultGlyph];
}

// -1 if the font lacks the character
static inline int FindGlyphIndex(Font* a_font, short a_char) {
    if (a_font->m_glyphCount == 0) {
        return -1;
    }
#if AVOID_UB
    short index = a_font->m_hash[(unsigned short)a_char % Font::HASH_SIZE];
#else
    short index = a_font->m_hash[a_char % Font::HASH_SIZE];
#endif
    while (index != -1) {
        const Glyph* glyph = &a_font->m_glyphs[index];
        if (glyph->m_char == a_char) {
            return index;
        }
        index = a_font->m_glyphs[index].m_next;
    }
    return -1;
}

// 0x800B00AC
// Also finds the default character's glyph
void Font::BuildHash() {
    int i;
    for (i = 0; i < HASH_SIZE; i++) {
        m_hash[i] = -1;
    }
    for (i = 0; i < m_glyphCount; i++) {
        m_glyphs[i].m_next = -1;
    }
    for (i = 0; i < m_glyphCount; i++) {
#if AVOID_UB
        int slot = (unsigned short)m_glyphs[i].m_char % HASH_SIZE;
#else
        int slot = m_glyphs[i].m_char % HASH_SIZE;
#endif
        if (m_hash[slot] != -1) {
            m_glyphs[i].m_next = m_hash[slot];
        }
        m_hash[slot] = i;
    }
    m_defaultGlyph = FindGlyphIndex(this, m_defaultChar);
    if (m_defaultGlyph == -1) {
        m_defaultGlyph = 0;
    }
}

// 0x800B0298
void Font::Allocate(int a_glyphCount, int a_nameBytes) {
    int glyphBytes = a_glyphCount * sizeof(Glyph);
    char* block = new char[a_nameBytes + glyphBytes + 0x10B];
    m_block = block;
    m_glyphs = (Glyph*)block;
    char* hash = block + glyphBytes;
    hash = (char*)(((uintptr_t)hash + 3) & ~3);
    m_hash = (short*)hash;
    m_name = (char*)(((uintptr_t)hash + 0x101) & ~3);
}
