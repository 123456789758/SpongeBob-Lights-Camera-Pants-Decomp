// The file name is made up (the original's isn't known).
// The callbacks of the trail particles: one starts a particle's trail at its position, one adds the
// particle's new position to it each step, and one draws each particle as a quad stretched back
// along its trail. Also takes the trail off an emitter again. The names are made up.
#include "game/effects/unk_800A900C.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/text/unk_800A14C0.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_801786C8.h"
#include "engine/rendering/unk_803128D8.h"
#include "engine/rendering/unk_80355C78.h"
#include "engine/rendering/unk_803538F8.h"
#include "engine/objects/unk_803508D0.h"
#include "engine/rendering/unk_80342FBC.h"
#include <math.h>
#include <string.h>

extern "C" {
extern int _rpPTankAtomicDataOffset;

RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RpAtomic* RpPTankAtomicUnlock(RpAtomic* atomic);

// Locks one of a particle tank's arrays (field)
bool RpPTankAtomicLock(RpAtomic* atomic, RpPTankLockStruct* lock, unsigned int fields, unsigned int flags);

// The square root, and one over it (approximated)
float fn_80309598(float x);
float fn_803095EC(float x);

// The default drawing of an emitter (RenderWare's)
void RpPrtStdEmitterStdRenderCB();
}

// The data a particle tank keeps with its atomic
#define fn_ptankData(atomic) (*(RpPTankAtomicExtPrv**)((char*)(atomic) + _rpPTankAtomicDataOffset))

// Vector maths on RenderWare's vectors (only what's used)
#define RwV3dAssign(o, a) { \
    (o)->x = (a)->x;        \
    (o)->y = (a)->y;        \
    (o)->z = (a)->z;        \
}
#define RwV3dAdd(o, a, b) {   \
    (o)->x = (a)->x + (b)->x; \
    (o)->y = (a)->y + (b)->y; \
    (o)->z = (a)->z + (b)->z; \
}
#define RwV3dSub(o, a, b) {   \
    (o)->x = (a)->x - (b)->x; \
    (o)->y = (a)->y - (b)->y; \
    (o)->z = (a)->z - (b)->z; \
}
#define RwV3dScale(o, a, s) { \
    (o)->x = (a)->x * (s);    \
    (o)->y = (a)->y * (s);    \
    (o)->z = (a)->z * (s);    \
}
#define RwV3dCrossProduct(o, a, b) {            \
    (o)->x = (a)->y * (b)->z - (a)->z * (b)->y; \
    (o)->y = (a)->z * (b)->x - (a)->x * (b)->z; \
    (o)->z = (a)->x * (b)->y - (a)->y * (b)->x; \
}
#define RwV3dDotProduct(a, b) ((a)->x * (b)->x + (a)->y * (b)->y + (a)->z * (b)->z)

// Set a vertex's position, and its colour
#define fn_setPosition(v, px, py, pz) {                \
    RwV3d pos_;                                        \
    pos_.x = (px);                                     \
    pos_.y = (py);                                     \
    pos_.z = (pz);                                     \
    RwV3dAssign(&(v)->unk0, &pos_);                    \
}
#define fn_setColour(v, r, g, b, a) {                  \
    RwRGBA colour_;                                    \
    colour_.red = (r);                                 \
    colour_.green = (g);                               \
    colour_.blue = (b);                                \
    colour_.alpha = (a);                               \
    (v)->unk18 = colour_;                              \
}

// 0x800A900C
// Starts a particle's trail: every position in it is where the particle is
Struct_80342E30* fn_800A900C(RpAtomic* atomic, Struct_80342E30* emitter) {
    Struct_800A91FC* batch = emitter->unk20;
    if (batch == 0) {
        return emitter;
    }
    char* particle = (char*)batch + batch->unk14;
    int ptank = RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, 6);
    int lengthOffset = RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, lbl_prop_trailLength);
    int trailOffset = RpPrtStdPropTabGetPropOffset(emitter->unk18->unk10, lbl_prop_trail);
    int headOffset = RpPrtStdPropTabGetPropOffset(emitter->unk18->unk10, lbl_prop_trailHead);
    if (ptank >= 0) {
        Struct_80342E30_PTank* t = (Struct_80342E30_PTank*)((char*)emitter + ptank);
        RpPTankLockStruct pos, colour, size;
        RpPTankAtomicLock(t->unk18, &pos, 1, 0x80000000);
        RpPTankAtomicLock(t->unk18, &colour, 2, 0x80000000);
        RpPTankAtomicLock(t->unk18, &size, 4, 0x80000000);
        unsigned char* positions = pos.data;
        unsigned char* colours = colour.data != 0 ? colour.data : (unsigned char*)&fn_ptankData(t->unk18)->publicData.cColor;
        int stride = emitter->unk18->unkC;
        if (batch != 0 && batch->unk10 != -1) {
            // Only the particles made since the last time
            int first = batch->unk10;
            unsigned int count = batch->unk8 - first;
            particle += stride * first;
            unsigned char* p = positions + pos.stride * first;
            unsigned char* c = colours + colour.stride * first;
            for (unsigned int n = 0; n < count; n++) {
                unsigned int i = *(unsigned int*)((char*)emitter + lengthOffset);
                Struct_800A8608_Trail* trail = (Struct_800A8608_Trail*)(particle + trailOffset);
                while (i-- != 0) {
                    trail[i].unk0 = *(RwV3d*)p;
                    trail[i].unkC = *(RwRGBA*)c;
                    trail[i].unk10 = 0.0f;
                }
                *(unsigned char*)(particle + headOffset) = 0;
                p += pos.stride;
                if (colour.data != 0) {
                    c += colour.stride;
                }
                particle += stride;
            }
        }
        RpPTankAtomicUnlock(t->unk18);
    }
    return emitter;
}

// 0x800A91FC
// Adds each of a batch's particles' positions to its trail
Struct_800A91FC* fn_800A91FC(Struct_80342E30* emitter, Struct_800A91FC* batch) {
    char* particle = (char*)batch + batch->unk14;
    int stride = batch->unk4->unkC;
    unsigned int count = batch->unk8;
    int trailOffset = RpPrtStdPropTabGetPropOffset(emitter->unk18->unk10, lbl_prop_trail);
    int headOffset = RpPrtStdPropTabGetPropOffset(emitter->unk18->unk10, lbl_prop_trailHead);
    Struct_80342E30_PTank* t =
        (Struct_80342E30_PTank*)((char*)emitter +
                                 RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, 6));
    RpPTankLockStruct pos, colour, size;
    RpPTankAtomicLock(t->unk18, &pos, 1, 0x80000000);
    RpPTankAtomicLock(t->unk18, &colour, 2, 0x80000000);
    RpPTankAtomicLock(t->unk18, &size, 4, 0x80000000);
    unsigned char* p = pos.data;
    unsigned char* c = colour.data != 0 ? colour.data : (unsigned char*)&fn_ptankData(t->unk18)->publicData.cColor;
    float* s = size.data != 0 ? (float*)size.data : &fn_ptankData(t->unk18)->publicData.cSize.x;
    unsigned int* length = (unsigned int*)((char*)emitter + RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, lbl_prop_trailLength));
    for (int n = count; n != 0; n--) {
        Struct_800A8608_Trail* trail = (Struct_800A8608_Trail*)(particle + trailOffset);
        unsigned char head = *(unsigned char*)(particle + headOffset);
        trail[head].unk0 = *(RwV3d*)p;
        trail[head].unkC = *(RwRGBA*)c;
        trail[head].unk10 = *(float*)(particle + 4) < 0.01f ? 0.0f : (s[0] < s[1] ? s[0] : s[1]);
        *(unsigned char*)(particle + headOffset) = (head + 1) % *length;
        p += pos.stride;
        if (colour.data != 0) {
            c += colour.stride;
        }
        if (size.data != 0) {
            s = (float*)((char*)s + size.stride);
        }
        particle += stride;
    }
    RpPTankAtomicUnlock(t->unk18);
    return batch;
}

// 0x800A93F4
// Draws each particle as a quad from where it is back to the oldest position in its trail
Struct_80342E30* fn_800A93F4(RpAtomic* atomic, Struct_80342E30* emitter) {
    Struct_80342E30* result = emitter;
    Struct_801788E0* r = reinterpret_cast<Struct_801788E0*>(fn_80176014()->unk0.unk0[8]);
    if (emitter->unk10 > 0) {
        int ptank = RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, 6);
        int trailOffset = RpPrtStdPropTabGetPropOffset(emitter->unk18->unk10, lbl_prop_trail);
        int headOffset = RpPrtStdPropTabGetPropOffset(emitter->unk18->unk10, lbl_prop_trailHead);
        if (ptank >= 0) {
            Struct_80342E30_PTank* t = (Struct_80342E30_PTank*)((char*)emitter + ptank);
            if (t->unk8 != 0) {
                RwFrame* frame = static_cast<RwFrame*>(fn_80176014()->unk50->object.object.parent);
                RpMaterial* material = t->unk18->geometry->matList.materials[0];
                RwFrameGetLTM(frame);
                RpPTankLockStruct pos, colour, size;
                RpPTankAtomicLock(t->unk18, &pos, 1, 0x80000000);
                RpPTankAtomicLock(t->unk18, &colour, 2, 0x80000000);
                RpPTankAtomicLock(t->unk18, &size, 4, 0x80000000);
                RwV3d* p = (RwV3d*)pos.data;
                RwRGBA* c = colour.data != 0 ? (RwRGBA*)colour.data : &fn_ptankData(t->unk18)->publicData.cColor;
                float* s = size.data != 0 ? (float*)size.data : &fn_ptankData(t->unk18)->publicData.cSize.x;
                RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, lbl_prop_trailLength);
                Struct_800A91FC* first = emitter->unk20->unk0;
                Struct_800A91FC* batch = first;
                int flags = 0x18;
                if (material->texture != 0) {
                    flags |= 1;
                    r->fn_80178CFC(1, (int)material->texture->raster);
                } else {
                    r->fn_80178CFC(1, 0);
                }
                r->fn_80178CFC(0x14, 1);
                int src = fn_ptankData(t->unk18)->publicData.srcBlend;
                int dst = fn_ptankData(t->unk18)->publicData.dstBlend;
                bool blend = false;
                if (src != 2 || dst != 1) {
                    blend = true;
                }
                r->fn_80178CFC(0xC, blend);
                r->fn_80178CFC(0xA, src);
                r->fn_80178CFC(0xB, dst);
                r->fn_80178CFC(8, !blend);
                unsigned short index = 0;
                unsigned short* indices;
                Struct_800A14C0_Vertex3D* firstVertex =
                    r->fn_80178E44(3, t->unk8 * 4, t->unk8 * 6, flags, &indices);
                Struct_800A14C0_Vertex3D* v = firstVertex;
                unsigned short* firstIndex = indices;
                do {
                    char* particle = (char*)batch + batch->unk14;
                    Struct_800A8608_Trail* tail = (Struct_800A8608_Trail*)(particle + trailOffset) +
                                                  *(unsigned char*)(particle + headOffset);
                    RwV3d d;
                    RwV3dSub(&d, &tail->unk0, p);
                    float lenSq = RwV3dDotProduct(&d, &d);
                    if (lenSq > 0.01f) {
                        // Across the trail, facing the camera
                        RwV3d side;
                        RwV3dCrossProduct(&side, &frame->unk10.at, &d);
                        fn_80309598(lenSq);
                        float recip = fn_803095EC(lenSq);
                        RwV3dScale(&side, &side, recip);
                        // The corners: as wide as the particle where it is, and as the trail was at its oldest
                        // position
                        RwV3d front, back;
                        RwV3dScale(&front, &side, s[0]);
                        RwV3dScale(&back, &side, tail->unk10);
                        RwV3d frontLeft, frontRight, backLeft, backRight;
                        RwV3dAdd(&frontLeft, p, &front);
                        RwV3dSub(&frontRight, p, &front);
                        RwV3dAdd(&backLeft, &tail->unk0, &back);
                        RwV3dSub(&backRight, &tail->unk0, &back);
                        fn_setPosition(&v[0], frontLeft.x, frontLeft.y, frontLeft.z);
                        fn_setColour(&v[0], c->red, c->green, c->blue, c->alpha);
                        v[0].unk1C = 0.0f;
                        v[0].unk20 = 0.0f;
                        fn_setPosition(&v[1], frontRight.x, frontRight.y, frontRight.z);
                        fn_setColour(&v[1], c->red, c->green, c->blue, c->alpha);
                        v[1].unk1C = 1.0f;
                        v[1].unk20 = 0.0f;
                        fn_setPosition(&v[2], backLeft.x, backLeft.y, backLeft.z);
                        fn_setColour(&v[2], tail->unkC.red, tail->unkC.green, tail->unkC.blue, tail->unkC.alpha);
                        v[2].unk1C = 0.0f;
                        v[2].unk20 = 1.0f;
                        fn_setPosition(&v[3], backRight.x, backRight.y, backRight.z);
                        fn_setColour(&v[3], tail->unkC.red, tail->unkC.green, tail->unkC.blue, tail->unkC.alpha);
                        v[3].unk1C = 1.0f;
                        v[3].unk20 = 1.0f;
                        v += 4;
                        indices[0] = index;
                        indices[1] = index + 1;
                        indices[2] = index + 2;
                        indices[3] = index + 1;
                        indices[4] = index + 3;
                        indices[5] = index + 2;
                        index += 4;
                        indices += 6;
                    }
                    p = (RwV3d*)((char*)p + pos.stride);
                    if (colour.data != 0) {
                        c = (RwRGBA*)((char*)c + colour.stride);
                    }
                    if (size.data != 0) {
                        s = (float*)((char*)s + size.stride);
                    }
                    batch = batch->unk0;
                } while (batch != first);
                r->fn_80178F40(v - firstVertex, indices - firstIndex);
                RpPTankAtomicUnlock(t->unk18);
            }
        } else {
            result = 0;
        }
    }
    return result;
}

// 0x800A9960
// Takes the trail off an emitter: its classes without the trail's callbacks and properties
Struct_80342E30* fn_800A9960(Struct_80342E30* emitter) {
    fn_800AF070(emitter);
    Struct_8033B89C* eclass = RpPrtStdEClassCreate();
    Struct_8033D994* pclass = RpPrtStdPClassCreate();
    int eCount;
    int pCount;
    Struct_8033BB8C* eOld;
    Struct_8033DC20* pOld;
    RpPrtStdEClassGetCallBack(emitter->unkC, &eCount, &eOld);
    RpPrtStdPClassGetCallBack(emitter->unk18, &pCount, &pOld);
    Struct_8033BB8C* eNew =
        (Struct_8033BB8C*)RwEngineInstance->unk134((eCount - 1) * sizeof(Struct_8033BB8C), 0x10000);
    Struct_8033DC20* pNew =
        (Struct_8033DC20*)RwEngineInstance->unk134((pCount - 1) * sizeof(Struct_8033DC20), 0x10000);
    int i;
    for (i = 0; i < eCount - 1; i++) {
        memcpy(&eNew[i], &eOld[i], sizeof(Struct_8033BB8C));
    }
    eNew[0].unk0[3] = (void*)RpPrtStdEmitterStdRenderCB;
    for (i = 0; i < pCount - 1; i++) {
        memcpy(&pNew[i], &pOld[i + 1], sizeof(Struct_8033DC20));
    }
    RpPrtStdEClassSetCallBack(eclass, eCount - 1, eNew);
    RpPrtStdPClassSetCallBack(pclass, pCount - 1, pNew);
    RwEngineInstance->unk138(eNew);
    RwEngineInstance->unk138(pNew);

    Struct_80009A94<int> keptIds;
    Struct_80009A94<int> keptSizes;
    void* props;
    int count;
    int* ids;
    int* offsets;
    int* sizes;

    // The emitter's properties, without the trail's length
    const int eRemove[1] = { lbl_prop_trailLength };
    RpPrtStdEClassGetPropTab(emitter->unkC, &props);
    RpPrtStdPropTabGetPropOffset(props, lbl_prop_trailLength);
    RpPrtStdPropTabGetProperties(props, &count, &ids, &offsets, &sizes);
    for (i = 0; i < count; i++) {
        unsigned int j = sizeof(eRemove) / sizeof(eRemove[0]);
        while (j-- != 0) {
            if (ids[i] == eRemove[j]) {
                break;
            }
        }
        if (j == -1) {
            keptIds.fn_80009A94(ids[i]);
            keptSizes.fn_80009A94(sizes[i]);
        }
    }
    props = RpPrtStdPropTabCreate(keptIds.unk4, keptIds.unk0, keptSizes.unk0);
    RpPrtStdEClassSetPropTab(eclass, props);

    // The particles' properties, without the trail and its newest position
    const int pRemove[2] = { lbl_prop_trail, lbl_prop_trailHead };
    keptIds.fn_resize(0);
    keptSizes.fn_resize(0);
    RpPrtStdPClassGetPropTab(emitter->unk18, &props);
    RpPrtStdPropTabGetProperties(props, &count, &ids, &offsets, &sizes);
    for (i = 0; i < count; i++) {
        int j = 2;
        while (j-- != 0) {
            if (ids[i] == pRemove[j]) {
                break;
            }
        }
        if (j == -1) {
            keptIds.fn_80009A94(ids[i]);
            keptSizes.fn_80009A94(sizes[i]);
        }
    }
    props = RpPrtStdPropTabCreate(keptIds.unk4, keptIds.unk0, keptSizes.unk0);
    RpPrtStdPClassSetPropTab(pclass, props);

    RpPrtStdEClassDestroy(emitter->unkC);
    RpPrtStdPClassDestroy(emitter->unk18);
    emitter->unkC = eclass;
    emitter->unk18 = pclass;
    emitter->unkC->unk8++;
    emitter->unk18->unk8++;
    return emitter;
}
