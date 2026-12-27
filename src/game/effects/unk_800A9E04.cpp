// The file name is made up (the original's isn't known).
// Puts a trail on an atomic's particle emitter (or takes it off for a length of 0): the trail's
// callbacks go in front of its emitter and particle classes' own, and the properties that hold the
// trail's length, positions and newest position are added to their property tables. The names are
// made up.
#include "game/effects/unk_800A900C.h"
#include <string.h>

// RenderWare's emitter of an atomic
extern "C" Struct_80342E30* RpPrtStdAtomicGetEmitter(RpAtomic* atomic);

// 0x800A9E04
// Sets the trail of an atomic's emitter to *data positions long (none if it's 0)
RpAtomic* fn_800A9E04(RpAtomic* atomic, void* data) {
    Struct_80342E30* emitter = RpPrtStdAtomicGetEmitter(atomic);
    if (emitter != 0) {
        unsigned int length = *(unsigned int*)data;
        if (length == 0) {
            void* props;
            RpPrtStdEClassGetPropTab(emitter->unkC, &props);
            if (RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, lbl_prop_trailLength) != -1) {
                fn_800A9960(emitter);
            }
        } else {
            void* props;
            RpPrtStdEClassGetPropTab(emitter->unkC, &props);
            if (RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, lbl_prop_trailLength) != -1) {
                fn_800A9960(emitter);
            } else {
                fn_800AF070(emitter);
            }
            Struct_8033B89C* eclass = RpPrtStdEClassCreate();
            Struct_8033D994* pclass = RpPrtStdPClassCreate();
            int eCount;
            int pCount;
            Struct_8033BB8C* eOld;
            Struct_8033DC20* pOld;
            RpPrtStdEClassGetCallBack(emitter->unkC, &eCount, &eOld);
            RpPrtStdPClassGetCallBack(emitter->unk18, &pCount, &pOld);
            Struct_8033BB8C* eNew =
                (Struct_8033BB8C*)RwEngineInstance->unk134((eCount + 1) * sizeof(Struct_8033BB8C), 0x10000);
            Struct_8033DC20* pNew =
                (Struct_8033DC20*)RwEngineInstance->unk134((pCount + 1) * sizeof(Struct_8033DC20), 0x10000);
            memcpy(eNew, eOld, eCount * sizeof(Struct_8033BB8C));
            memset(&eNew[eCount], 0, sizeof(Struct_8033BB8C));
            memcpy(pNew, pOld, pCount * sizeof(Struct_8033DC20));
            memset(&pNew[pCount], 0, sizeof(Struct_8033DC20));
            eNew[eCount].unk0[0] = (void*)fn_800A900C;
            eNew[0].unk0[3] = (void*)fn_800A93F4;
            // The trail's callbacks go first among the particles'
            int left = pCount + 1;
            while (--left) {
                pNew[left].unk0[0] = pNew[left - 1].unk0[0];
            }
            memset(&pNew[0], 0, sizeof(Struct_8033DC20));
            pNew[0].unk0[0] = (void*)fn_800A91FC;
            RpPrtStdEClassSetCallBack(eclass, eCount + 1, eNew);
            RpPrtStdPClassSetCallBack(pclass, pCount + 1, pNew);
            RwEngineInstance->unk138(eNew);
            RwEngineInstance->unk138(pNew);

            int eIds[1] = { lbl_prop_trailLength };
            int eSizes[1] = { 4 };
            RpPrtStdEClassGetPropTab(emitter->unkC, &props);
            props = RpPrtStdPropTabAppend(props, 1, eIds, eSizes);
            RpPrtStdEClassSetPropTab(eclass, props);
            int pIds[2] = { lbl_prop_trail, lbl_prop_trailHead };
            int pSizes[2] = { length * sizeof(Struct_800A8608_Trail), 1 };
            RpPrtStdPClassGetPropTab(emitter->unk18, &props);
            props = RpPrtStdPropTabAppend(props, 2, pIds, pSizes);
            RpPrtStdPClassSetPropTab(pclass, props);
            RpPrtStdEClassDestroy(emitter->unkC);
            RpPrtStdPClassDestroy(emitter->unk18);
            emitter->unkC = eclass;
            emitter->unk18 = pclass;
            emitter->unkC->unk8++;
            emitter->unk18->unk8++;
            int lengthAt = RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, lbl_prop_trailLength);
            int trailAt = RpPrtStdPropTabGetPropOffset(emitter->unk18->unk10, lbl_prop_trail);
            *(unsigned int*)((char*)emitter + lengthAt) = length;
            emitter->unk4 &= ~0x80;
        }
    }
    return atomic;
}
