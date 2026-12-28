// The file name is made up (the original's isn't known).
// Puts a trail on an atomic's particle emitter, or takes it off: the trail's callbacks are added to
// its emitter and particle classes, and its properties to their property tables. The names are made
// up; unknown ones keep their addresses.
#include "game/effects/ParticleTrail.h"
#include <string.h>
#include "engine/macros.h"

extern "C" ParticleEmitter* RpPrtStdAtomicGetEmitter(RpAtomic* a_atomic);

// 0x800A9E04
RpAtomic* SetAtomicTrailLength(RpAtomic* a_atomic, void* a_data) {
    ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
    if (emitter != 0) {
        unsigned int length = *(unsigned int*)a_data;
        if (length == 0) {
            void* properties;
            RpPrtStdEClassGetPropTab(emitter->m_class, &properties);
            if (RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, PROPERTY_TRAIL_LENGTH) != -1) {
                RemoveTrail(emitter);
            }
        } else {
            void* properties;
            RpPrtStdEClassGetPropTab(emitter->m_class, &properties);
            if (RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, PROPERTY_TRAIL_LENGTH) != -1) {
                RemoveTrail(emitter);
            } else {
                ClearEmitterParticles(emitter);
            }
            ParticleEmitterClass* eclass = RpPrtStdEClassCreate();
            ParticleClass* pclass = RpPrtStdPClassCreate();
            int eCount;
            int pCount;
            EmitterClassCallbacks* eOld;
            ParticleClassCallbacks* pOld;
            RpPrtStdEClassGetCallBack(emitter->m_class, &eCount, &eOld);
            RpPrtStdPClassGetCallBack(emitter->m_particleClass, &pCount, &pOld);
            EmitterClassCallbacks* eNew =
                (EmitterClassCallbacks*)RwEngineInstance->m_alloc(
                (eCount + 1) * sizeof(EmitterClassCallbacks), 0x10000);
            ParticleClassCallbacks* pNew =
                (ParticleClassCallbacks*)RwEngineInstance->m_alloc(
                (pCount + 1) * sizeof(ParticleClassCallbacks), 0x10000);
            memcpy(eNew, eOld, eCount * sizeof(EmitterClassCallbacks));
            memset(&eNew[eCount], 0, sizeof(EmitterClassCallbacks));
            memcpy(pNew, pOld, pCount * sizeof(ParticleClassCallbacks));
            memset(&pNew[pCount], 0, sizeof(ParticleClassCallbacks));
            eNew[eCount].m_callbacks[0] = (void*)StartTrail;
            eNew[0].m_callbacks[3] = (void*)RenderTrail;
            // The particles' stages move up one: the trail's goes first
            int left = pCount + 1;
            while (--left) {
                pNew[left].m_callbacks[0] = pNew[left - 1].m_callbacks[0];
            }
            memset(&pNew[0], 0, sizeof(ParticleClassCallbacks));
            pNew[0].m_callbacks[0] = (void*)UpdateTrail;
            RpPrtStdEClassSetCallBack(eclass, eCount + 1, eNew);
            RpPrtStdPClassSetCallBack(pclass, pCount + 1, pNew);
            RwEngineInstance->m_free(eNew);
            RwEngineInstance->m_free(pNew);

            int eIds[1] = { PROPERTY_TRAIL_LENGTH };
            int eSizes[1] = { sizeof(unsigned int) };
            RpPrtStdEClassGetPropTab(emitter->m_class, &properties);
            properties = RpPrtStdPropTabAppend(properties, ARRAY_SIZE(eIds), eIds, eSizes);
            RpPrtStdEClassSetPropTab(eclass, properties);
            int pIds[2] = { PROPERTY_TRAIL, PROPERTY_TRAIL_HEAD };
            int pSizes[2] = { length * sizeof(TrailPoint), sizeof(unsigned char) };
            RpPrtStdPClassGetPropTab(emitter->m_particleClass, &properties);
            properties = RpPrtStdPropTabAppend(properties, ARRAY_SIZE(pIds), pIds, pSizes);
            RpPrtStdPClassSetPropTab(pclass, properties);
            RpPrtStdEClassDestroy(emitter->m_class);
            RpPrtStdPClassDestroy(emitter->m_particleClass);
            emitter->m_class = eclass;
            emitter->m_particleClass = pclass;
            emitter->m_class->m_refCount++;
            emitter->m_particleClass->m_refCount++;
            int lengthAt = RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, PROPERTY_TRAIL_LENGTH);
            int trailAt = RpPrtStdPropTabGetPropOffset(emitter->m_particleClass->m_properties, PROPERTY_TRAIL);
            *(unsigned int*)((char*)emitter + lengthAt) = length;
            // A RenderWare emitter flag, purpose unknown
            emitter->m_flags &= ~0x80;
        }
    }
    return a_atomic;
}
