// The file name is made up (the original's isn't known).
// Puts a trail on an atomic's particle emitter (or takes it off for a length of 0): the trail's
// callbacks go in front of its emitter and particle classes' own, and the properties that hold the
// trail's length, positions and newest position are added to their property tables. The names are
// made up.
// NON-MATCHING: 1 function
#include "game/effects/unk_800A900C.h"
#include <string.h>

// RenderWare's emitter of an atomic
extern "C" RpPrtStdEmitter* fn_80342E30(RpAtomic* atomic);

// 0x800A9E04
// Sets the trail of an atomic's emitter to *data positions long (none if it's 0)
RpAtomic* fn_800A9E04(RpAtomic* atomic, void* data) {
    // NON-MATCHING: first draft
    RpPrtStdEmitter* emitter = fn_80342E30(atomic);
    if (emitter != 0) {
        unsigned int length = *(unsigned int*)data;
        if (length == 0) {
            void* props;
            fn_8033BCB8(emitter->unkC, &props);
            if (fn_8033E8E8(emitter->unkC->unk10, lbl_prop_trailLength) != -1) {
                fn_800A9960(emitter);
            }
        } else {
            void* props;
            fn_8033BCB8(emitter->unkC, &props);
            if (fn_8033E8E8(emitter->unkC->unk10, lbl_prop_trailLength) != -1) {
                fn_800A9960(emitter);
            } else {
                fn_800AF070(emitter);
            }
            RpPrtStdEmitterClass* eclass = fn_8033B89C();
            RpPrtStdParticleClass* pclass = fn_8033D994();
            int eCount;
            int pCount;
            RpPrtStdEmitterCallBacks* eOld;
            RpPrtStdParticleCallBacks* pOld;
            fn_8033BB8C(emitter->unkC, &eCount, &eOld);
            fn_8033DC20(emitter->unk18, &pCount, &pOld);
            RpPrtStdEmitterCallBacks* eNew =
                (RpPrtStdEmitterCallBacks*)RwEngineInstance->unk134((eCount + 1) * sizeof(RpPrtStdEmitterCallBacks), 0x10000);
            RpPrtStdParticleCallBacks* pNew =
                (RpPrtStdParticleCallBacks*)RwEngineInstance->unk134((pCount + 1) * sizeof(RpPrtStdParticleCallBacks), 0x10000);
            memcpy(eNew, eOld, eCount * sizeof(RpPrtStdEmitterCallBacks));
            memset(&eNew[eCount], 0, sizeof(RpPrtStdEmitterCallBacks));
            memcpy(pNew, pOld, pCount * sizeof(RpPrtStdParticleCallBacks));
            memset(&pNew[pCount], 0, sizeof(RpPrtStdParticleCallBacks));
            eNew[eCount].unk0[0] = (void*)fn_800A900C;
            eNew[0].unk0[3] = (void*)fn_800A93F4;
            // The trail's callbacks go first among the particles'
            int left = pCount + 1;
            RpPrtStdParticleCallBacks* move = &pNew[left];
            while (--left) {
                move--;
                move->unk0[0] = move[-1].unk0[0];
            }
            memset(&pNew[0], 0, sizeof(RpPrtStdParticleCallBacks));
            pNew[0].unk0[0] = (void*)fn_800A91FC;
            fn_8033BA54(eclass, eCount + 1, eNew);
            fn_8033DB3C(pclass, pCount + 1, pNew);
            RwEngineInstance->unk138(eNew);
            RwEngineInstance->unk138(pNew);

            int eIds[1] = { lbl_prop_trailLength };
            int eSizes[1] = { 4 };
            fn_8033BCB8(emitter->unkC, &props);
            props = fn_8033E65C(props, 1, eIds, eSizes);
            fn_8033BBA0(eclass, props);
            int pIds[2] = { lbl_prop_trail, lbl_prop_trailHead };
            int pSizes[2] = { length * sizeof(Struct_800A8608_Trail), 1 };
            fn_8033DD4C(emitter->unk18, &props);
            props = fn_8033E65C(props, 2, pIds, pSizes);
            fn_8033DC34(pclass, props);
            fn_8033B940(emitter->unkC);
            fn_8033DA28(emitter->unk18);
            emitter->unkC = eclass;
            emitter->unk18 = pclass;
            emitter->unkC->unk8++;
            emitter->unk18->unk8++;
            int lengthAt = fn_8033E8E8(emitter->unkC->unk10, lbl_prop_trailLength);
            int trailAt = fn_8033E8E8(emitter->unk18->unk10, lbl_prop_trail);
            *(unsigned int*)((char*)emitter + lengthAt) = length;
            emitter->unk4 &= ~0x80;
        }
    }
    return atomic;
}
