// The file name is made up (the original's isn't known).
// The trail particles' callbacks (start a trail, add to it, draw it as a quad stretched back along
// it), and taking the trail off an emitter. The names are made up; unknown ones keep their addresses.
#include "game/effects/ParticleTrail.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/text/TextRenderer.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/PrimitivePasses.h"
#include "engine/rendering/RwTexture.h"
#include "engine/rendering/RwMaterial.h"
#include "engine/rendering/RwGeometry.h"
#include "engine/objects/RpClump.h"
#include "engine/rendering/RwPTank.h"
#include <math.h>
#include <string.h>
#include "engine/macros.h"

extern "C" {
extern int _rpPTankAtomicDataOffset;

RwMatrixTag* RwFrameGetLTM(RwFrame* a_frame);
RpAtomic* RpPTankAtomicUnlock(RpAtomic* a_atomic);

// Locks one of a particle tank's arrays (a_fields)
bool RpPTankAtomicLock(RpAtomic* a_atomic, RpPTankLockStruct* a_lock, unsigned int a_fields,
                       unsigned int a_flags);

// The square root, and one over it (approximated)
float fn_80309598(float a_value);
float fn_803095EC(float a_value);

// The default drawing of an emitter (RenderWare's)
void RpPrtStdEmitterStdRenderCB();
}

// The data a particle tank keeps with its atomic
#define PTANK_DATA(atomic) (*(RpPTankAtomicExtPrv**)((char*)(atomic) + _rpPTankAtomicDataOffset))

// Vector maths on RenderWare's vectors (only what's used)
#define RwV3dAssign(out, in) { \
    (out)->x = (in)->x;        \
    (out)->y = (in)->y;        \
    (out)->z = (in)->z;        \
}
#define RwV3dAdd(out, left, right) {   \
    (out)->x = (left)->x + (right)->x; \
    (out)->y = (left)->y + (right)->y; \
    (out)->z = (left)->z + (right)->z; \
}
#define RwV3dSub(out, left, right) {   \
    (out)->x = (left)->x - (right)->x; \
    (out)->y = (left)->y - (right)->y; \
    (out)->z = (left)->z - (right)->z; \
}
#define RwV3dScale(out, in, scale) { \
    (out)->x = (in)->x * (scale);    \
    (out)->y = (in)->y * (scale);    \
    (out)->z = (in)->z * (scale);    \
}
#define RwV3dCrossProduct(out, left, right) {                   \
    (out)->x = (left)->y * (right)->z - (left)->z * (right)->y; \
    (out)->y = (left)->z * (right)->x - (left)->x * (right)->z; \
    (out)->z = (left)->x * (right)->y - (left)->y * (right)->x; \
}
#define RwV3dDotProduct(left, right) \
    ((left)->x * (right)->x + (left)->y * (right)->y + (left)->z * (right)->z)

#define SET_VERTEX_POSITION(vertex, px, py, pz) {      \
    RwV3d position_;                                   \
    position_.x = (px);                                \
    position_.y = (py);                                \
    position_.z = (pz);                                \
    RwV3dAssign(&(vertex)->m_position, &position_);          \
}
#define SET_VERTEX_COLOR(vertex, r, g, b, a) {         \
    RwRGBA color_;                                     \
    color_.red = (r);                                  \
    color_.green = (g);                                \
    color_.blue = (b);                                 \
    color_.alpha = (a);                                \
    (vertex)->m_color = color_;                          \
}

// 0x800A900C
// Every position of a new particle's trail starts where the particle is
ParticleEmitter* StartTrail(RpAtomic* a_atomic, ParticleEmitter* a_emitter) {
    ParticleBatch* batch = a_emitter->m_batches;
    if (batch == 0) {
        return a_emitter;
    }
    char* particle = (char*)batch + batch->m_particleOffset;
    int ptank = RpPrtStdPropTabGetPropOffset(a_emitter->m_class->m_properties, 6);
    int lengthOffset = RpPrtStdPropTabGetPropOffset(a_emitter->m_class->m_properties, PROPERTY_TRAIL_LENGTH);
    int trailOffset = RpPrtStdPropTabGetPropOffset(a_emitter->m_particleClass->m_properties, PROPERTY_TRAIL);
    int headOffset = RpPrtStdPropTabGetPropOffset(a_emitter->m_particleClass->m_properties, PROPERTY_TRAIL_HEAD);
    if (ptank >= 0) {
        ParticleEmitterPTank* tank = (ParticleEmitterPTank*)((char*)a_emitter + ptank);
        RpPTankLockStruct positionLock, colorLock, sizeLock;
        // RenderWare's lock flags: the positions, colors and sizes
        RpPTankAtomicLock(tank->m_atomic, &positionLock, 1, 0x80000000);
        RpPTankAtomicLock(tank->m_atomic, &colorLock, 2, 0x80000000);
        RpPTankAtomicLock(tank->m_atomic, &sizeLock, 4, 0x80000000);
        unsigned char* positions = positionLock.data;
        unsigned char* colors =
 colorLock.data != 0
                                    ? colorLock.data
                                    : (unsigned char*)&PTANK_DATA(tank->m_atomic)->publicData.cColor;
        int stride = a_emitter->m_particleClass->m_particleSize;
        if (batch != 0 && batch->m_firstNew != -1) {
            // Only the particles made since the last time
            int first = batch->m_firstNew;
            unsigned int count = batch->m_count - first;
            particle += stride * first;
            unsigned char* position = positions + positionLock.stride * first;
            unsigned char* color = colors + colorLock.stride * first;
            for (unsigned int j = 0; j < count; j++) {
                unsigned int i = *(unsigned int*)((char*)a_emitter + lengthOffset);
                TrailPoint* trail = (TrailPoint*)(particle + trailOffset);
                while (i-- != 0) {
                    trail[i].m_position = *(RwV3d*)position;
                    trail[i].m_color = *(RwRGBA*)color;
                    trail[i].m_width = 0.0f;
                }
                *(unsigned char*)(particle + headOffset) = 0;
                position += positionLock.stride;
                if (colorLock.data != 0) {
                    color += colorLock.stride;
                }
                particle += stride;
            }
        }
        RpPTankAtomicUnlock(tank->m_atomic);
    }
    return a_emitter;
}

// 0x800A91FC
// Writes each of the batch's particles' place, color and width over the oldest in its trail
ParticleBatch* UpdateTrail(ParticleEmitter* a_emitter, ParticleBatch* a_batch) {
    char* particle = (char*)a_batch + a_batch->m_particleOffset;
    int stride = a_batch->m_particleClass->m_particleSize;
    unsigned int count = a_batch->m_count;
    int trailOffset = RpPrtStdPropTabGetPropOffset(a_emitter->m_particleClass->m_properties, PROPERTY_TRAIL);
    int headOffset = RpPrtStdPropTabGetPropOffset(a_emitter->m_particleClass->m_properties, PROPERTY_TRAIL_HEAD);
#if AVOID_UB
    // without a PTank the offset is -1: there are no places, colors or widths to record
    if (RpPrtStdPropTabGetPropOffset(a_emitter->m_class->m_properties, 6) == -1) {
        return a_batch;
    }
#endif
    ParticleEmitterPTank* tank =
        (ParticleEmitterPTank*)((char*)a_emitter +
                                RpPrtStdPropTabGetPropOffset(a_emitter->m_class->m_properties, 6));
    RpPTankLockStruct positionLock, colorLock, sizeLock;
    // RenderWare's lock flags: the positions, colors and sizes
    RpPTankAtomicLock(tank->m_atomic, &positionLock, 1, 0x80000000);
    RpPTankAtomicLock(tank->m_atomic, &colorLock, 2, 0x80000000);
    RpPTankAtomicLock(tank->m_atomic, &sizeLock, 4, 0x80000000);
    unsigned char* position = positionLock.data;
    unsigned char* color = colorLock.data != 0
                               ? colorLock.data
                               : (unsigned char*)&PTANK_DATA(tank->m_atomic)->publicData.cColor;
    float* size = sizeLock.data != 0 ? (float*)sizeLock.data : &PTANK_DATA(tank->m_atomic)->publicData.cSize.x;
    unsigned int* length =
        (unsigned int*)((char*)a_emitter +
                        RpPrtStdPropTabGetPropOffset(
                                                                  a_emitter->m_class->m_properties,
                                                                  PROPERTY_TRAIL_LENGTH));
    for (int remaining = count; remaining != 0; remaining--) {
        TrailPoint* trail = (TrailPoint*)(particle + trailOffset);
        unsigned char head = *(unsigned char*)(particle + headOffset);
        trail[head].m_position = *(RwV3d*)position;
        trail[head].m_color = *(RwRGBA*)color;
        trail[head].m_width =
            *(float*)(particle + 4) < 0.01f ? 0.0f : (size[0] < size[1] ? size[0] : size[1]);
        *(unsigned char*)(particle + headOffset) = (head + 1) % *length;
        position += positionLock.stride;
        if (colorLock.data != 0) {
            color += colorLock.stride;
        }
        if (sizeLock.data != 0) {
            size = (float*)((char*)size + sizeLock.stride);
        }
        particle += stride;
    }
    RpPTankAtomicUnlock(tank->m_atomic);
    return a_batch;
}

// 0x800A93F4
// Draws each particle as a quad from where it is back to the oldest position in its trail
ParticleEmitter* RenderTrail(RpAtomic* a_atomic, ParticleEmitter* a_emitter) {
    ParticleEmitter* result = a_emitter;
    WorldPrimitivePass* renderer = reinterpret_cast<WorldPrimitivePass*>(GetWorldRenderer()->m_passes.m_data[8]);
    if (a_emitter->m_batchCount > 0) {
        int ptank = RpPrtStdPropTabGetPropOffset(a_emitter->m_class->m_properties, 6);
        int trailOffset = RpPrtStdPropTabGetPropOffset(a_emitter->m_particleClass->m_properties, PROPERTY_TRAIL);
        int headOffset = RpPrtStdPropTabGetPropOffset(a_emitter->m_particleClass->m_properties, PROPERTY_TRAIL_HEAD);
        if (ptank >= 0) {
            ParticleEmitterPTank* tank = (ParticleEmitterPTank*)((char*)a_emitter + ptank);
            if (tank->m_particleCount != 0) {
                RwFrame* frame = static_cast<RwFrame*>(GetWorldRenderer()->m_camera->object.object.parent);
                RpMaterial* material = tank->m_atomic->geometry->matList.materials[0];
                RwFrameGetLTM(frame);
                RpPTankLockStruct positionLock, colorLock, sizeLock;
                // RenderWare's lock flags: the positions, colors and sizes
                RpPTankAtomicLock(tank->m_atomic, &positionLock, 1, 0x80000000);
                RpPTankAtomicLock(tank->m_atomic, &colorLock, 2, 0x80000000);
                RpPTankAtomicLock(tank->m_atomic, &sizeLock, 4, 0x80000000);
                RwV3d* position = (RwV3d*)positionLock.data;
                RwRGBA* color = colorLock.data != 0 ? (RwRGBA*)colorLock.data
                                                  : &PTANK_DATA(tank->m_atomic)->publicData.cColor;
                float* size = sizeLock.data != 0 ? (float*)sizeLock.data
                                                : &PTANK_DATA(tank->m_atomic)->publicData.cSize.x;
                RpPrtStdPropTabGetPropOffset(a_emitter->m_class->m_properties, PROPERTY_TRAIL_LENGTH);
                ParticleBatch* first = a_emitter->m_batches->m_next;
                ParticleBatch* batch = first;
                int flags = 0x18;
                if (material->texture != 0) {
                    flags |= 1;
                    renderer->QueueRenderState(1, (int)material->texture->raster);
                } else {
                    renderer->QueueRenderState(1, 0);
                }
                renderer->QueueRenderState(0x14, 1);
                int srcBlend = PTANK_DATA(tank->m_atomic)->publicData.srcBlend;
                int destBlend = PTANK_DATA(tank->m_atomic)->publicData.dstBlend;
                bool blend = false;
                if (srcBlend != 2 || destBlend != 1) {
                    blend = true;
                }
                renderer->QueueRenderState(0xC, blend);
                renderer->QueueRenderState(0xA, srcBlend);
                renderer->QueueRenderState(0xB, destBlend);
                renderer->QueueRenderState(8, !blend);
                unsigned short index = 0;
                unsigned short* indices;
                TextVertex3D* firstVertex =
                    renderer->AddIndexedPrimitive(3, tank->m_particleCount * 4, tank->m_particleCount * 6, flags,
                                                  &indices);
                TextVertex3D* vertex = firstVertex;
                unsigned short* firstIndex = indices;
                do {
                    char* particle = (char*)batch + batch->m_particleOffset;
                    TrailPoint* tail = (TrailPoint*)(particle + trailOffset) +
                                                  *(unsigned char*)(particle + headOffset);
                    RwV3d toTail;
                    RwV3dSub(&toTail, &tail->m_position, position);
                    float lengthSquared = RwV3dDotProduct(&toTail, &toTail);
                    if (lengthSquared > 0.01f) {
                        // Across the trail, facing the camera
                        RwV3d side;
                        RwV3dCrossProduct(&side, &frame->modelling.at, &toTail);
                        fn_80309598(lengthSquared);
                        float inverseLength = fn_803095EC(lengthSquared);
                        RwV3dScale(&side, &side, inverseLength);
                        // The corners: as wide as the particle at its end, and as it was then at the tail's
                        RwV3d front, back;
                        RwV3dScale(&front, &side, size[0]);
                        RwV3dScale(&back, &side, tail->m_width);
                        RwV3d frontLeft, frontRight, backLeft, backRight;
                        RwV3dAdd(&frontLeft, position, &front);
                        RwV3dSub(&frontRight, position, &front);
                        RwV3dAdd(&backLeft, &tail->m_position, &back);
                        RwV3dSub(&backRight, &tail->m_position, &back);
                        SET_VERTEX_POSITION(&vertex[0], frontLeft.x, frontLeft.y, frontLeft.z);
                        SET_VERTEX_COLOR(&vertex[0], color->red, color->green, color->blue, color->alpha);
                        vertex[0].m_u = 0.0f;
                        vertex[0].m_v = 0.0f;
                        SET_VERTEX_POSITION(&vertex[1], frontRight.x, frontRight.y, frontRight.z);
                        SET_VERTEX_COLOR(&vertex[1], color->red, color->green, color->blue, color->alpha);
                        vertex[1].m_u = 1.0f;
                        vertex[1].m_v = 0.0f;
                        SET_VERTEX_POSITION(&vertex[2], backLeft.x, backLeft.y, backLeft.z);
                        SET_VERTEX_COLOR(&vertex[2], tail->m_color.red, tail->m_color.green,
                                         tail->m_color.blue, tail->m_color.alpha);
                        vertex[2].m_u = 0.0f;
                        vertex[2].m_v = 1.0f;
                        SET_VERTEX_POSITION(&vertex[3], backRight.x, backRight.y, backRight.z);
                        SET_VERTEX_COLOR(&vertex[3], tail->m_color.red, tail->m_color.green,
                                         tail->m_color.blue, tail->m_color.alpha);
                        vertex[3].m_u = 1.0f;
                        vertex[3].m_v = 1.0f;
                        vertex += 4;
                        indices[0] = index;
                        indices[1] = index + 1;
                        indices[2] = index + 2;
                        indices[3] = index + 1;
                        indices[4] = index + 3;
                        indices[5] = index + 2;
                        index += 4;
                        indices += 6;
                    }
                    position = (RwV3d*)((char*)position + positionLock.stride);
                    if (colorLock.data != 0) {
                        color = (RwRGBA*)((char*)color + colorLock.stride);
                    }
                    if (sizeLock.data != 0) {
                        size = (float*)((char*)size + sizeLock.stride);
                    }
                    batch = batch->m_next;
                } while (batch != first);
                renderer->TrimPrimitive(vertex - firstVertex, indices - firstIndex);
                RpPTankAtomicUnlock(tank->m_atomic);
            }
        } else {
            result = 0;
        }
    }
    return result;
}

// 0x800A9960
// Gives the emitter copies of its classes without the trail's callbacks and properties
ParticleEmitter* RemoveTrail(ParticleEmitter* a_emitter) {
    ClearEmitterParticles(a_emitter);
    ParticleEmitterClass* eclass = RpPrtStdEClassCreate();
    ParticleClass* pclass = RpPrtStdPClassCreate();
    int eCount;
    int pCount;
    EmitterClassCallbacks* eOld;
    ParticleClassCallbacks* pOld;
    RpPrtStdEClassGetCallBack(a_emitter->m_class, &eCount, &eOld);
    RpPrtStdPClassGetCallBack(a_emitter->m_particleClass, &pCount, &pOld);
    EmitterClassCallbacks* eNew = (EmitterClassCallbacks*)RwEngineInstance->m_alloc(
        (eCount - 1) * sizeof(EmitterClassCallbacks), 0x10000);
    ParticleClassCallbacks* pNew = (ParticleClassCallbacks*)RwEngineInstance->m_alloc(
        (pCount - 1) * sizeof(ParticleClassCallbacks), 0x10000);
    int i;
    // The trail's stages are the last of the emitter's and the first of the particles'
    for (i = 0; i < eCount - 1; i++) {
        memcpy(&eNew[i], &eOld[i], sizeof(EmitterClassCallbacks));
    }
    eNew[0].m_callbacks[3] = (void*)RpPrtStdEmitterStdRenderCB;
    for (i = 0; i < pCount - 1; i++) {
        memcpy(&pNew[i], &pOld[i + 1], sizeof(ParticleClassCallbacks));
    }
    RpPrtStdEClassSetCallBack(eclass, eCount - 1, eNew);
    RpPrtStdPClassSetCallBack(pclass, pCount - 1, pNew);
    RwEngineInstance->m_free(eNew);
    RwEngineInstance->m_free(pNew);

    Array<int> keptIds;
    Array<int> keptSizes;
    void* properties;
    int count;
    int* ids;
    int* offsets;
    int* sizes;

    // The emitter's properties, without the trail's length
    const int eRemove[1] = { PROPERTY_TRAIL_LENGTH };
    RpPrtStdEClassGetPropTab(a_emitter->m_class, &properties);
    RpPrtStdPropTabGetPropOffset(properties, PROPERTY_TRAIL_LENGTH);
    RpPrtStdPropTabGetProperties(properties, &count, &ids, &offsets, &sizes);
    for (i = 0; i < count; i++) {
        unsigned int j = ARRAY_SIZEU(eRemove);
        while (j-- != 0) {
            if (ids[i] == eRemove[j]) {
                break;
            }
        }
        if (j == -1) {
            keptIds.Add(ids[i]);
            keptSizes.Add(sizes[i]);
        }
    }
    properties = RpPrtStdPropTabCreate(keptIds.m_size, keptIds.m_data, keptSizes.m_data);
    RpPrtStdEClassSetPropTab(eclass, properties);

    // The particles' properties, without the trail and its head
    const int pRemove[2] = { PROPERTY_TRAIL, PROPERTY_TRAIL_HEAD };
    keptIds.Resize(0);
    keptSizes.Resize(0);
    RpPrtStdPClassGetPropTab(a_emitter->m_particleClass, &properties);
    RpPrtStdPropTabGetProperties(properties, &count, &ids, &offsets, &sizes);
    for (i = 0; i < count; i++) {
        int j = ARRAY_SIZE(pRemove);
        while (j-- != 0) {
            if (ids[i] == pRemove[j]) {
                break;
            }
        }
        if (j == -1) {
            keptIds.Add(ids[i]);
            keptSizes.Add(sizes[i]);
        }
    }
    properties = RpPrtStdPropTabCreate(keptIds.m_size, keptIds.m_data, keptSizes.m_data);
    RpPrtStdPClassSetPropTab(pclass, properties);

    RpPrtStdEClassDestroy(a_emitter->m_class);
    RpPrtStdPClassDestroy(a_emitter->m_particleClass);
    a_emitter->m_class = eclass;
    a_emitter->m_particleClass = pclass;
    a_emitter->m_class->m_refCount++;
    a_emitter->m_particleClass->m_refCount++;
    return a_emitter;
}
