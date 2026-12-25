// The file name is made up (the original's isn't known).
// The callbacks of the trail particles: one starts a particle's trail at its position, one adds the
// particle's new position to it each step, and one draws each particle as a quad stretched back
// along its trail. Also takes the trail off an emitter again. The names are made up.
// NON-MATCHING: 3 functions
#include "game/effects/unk_800A900C.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/text/unk_800A14C0.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_801786C8.h"
#include <math.h>
#include <string.h>

// RenderWare (only the parts used)
struct RwTexture {
    /* 0x00 */ struct RwRaster* unk0;
};
struct RpMaterial {
    /* 0x00 */ RwTexture* unk0;
};
struct RpGeometry {
    /* 0x00 */ int unk0[8];
    /* 0x20 */ RpMaterial** unk20;
};
struct RpAtomic {
    /* 0x00 */ int unk0[6];
    /* 0x18 */ RpGeometry* unk18;
};

// What a particle tank keeps with its atomic: the size and colour all its particles share when they
// have none of their own, and how it's blended
struct RpPTankAtomicData {
    /* 0x00 */ int unk0[41];
    /* 0xA4 */ int unkA4;
    /* 0xA8 */ int unkA8;
    /* 0xAC */ int unkAC[3];
    /* 0xB8 */ float unkB8[3];
    /* 0xC4 */ RwRGBA unkC4;
};

extern "C" {
extern int _rpPTankAtomicDataOffset;

RwMatrix* RwFrameGetLTM(RwFrame* frame);
RpAtomic* RpPTankAtomicUnlock(RpAtomic* atomic);

// Locks one of a particle tank's arrays (field)
bool RpPTankAtomicLock(RpAtomic* atomic, RpPTankLockStruct* lock, unsigned int fields, unsigned int flags);

// The square root, and one over it (approximated)
float fn_80309598(float x);
float fn_803095EC(float x);

// The default drawing of an emitter (RenderWare's)
void fn_80341B90();
}

// The data a particle tank keeps with its atomic
#define RPPTANKATOMICDATA(atomic) (*(RpPTankAtomicData**)((char*)(atomic) + _rpPTankAtomicDataOffset))

// Vector maths on RenderWare's vectors
inline Struct_80007C74 operator+(const RwV3d& a, const Struct_80007C74& b) {
    return Struct_80007C74(a.x + b.x, a.y + b.y, a.z + b.z);
}
inline Struct_80007C74 operator-(const RwV3d& a, const Struct_80007C74& b) {
    return Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z);
}
inline Struct_80007C74 operator-(const RwV3d& a, const RwV3d& b) {
    return Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z);
}
inline Struct_80007C74 fn_cross(const RwV3d& a, const Struct_80007C74& b) {
    return Struct_80007C74(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

// Sets a vertex's position, and its colour
inline void fn_setPosition(Struct_800A14C0_Vertex3D* v, const Struct_80007C74& pos) {
    v->unk0.x = pos.x;
    v->unk0.y = pos.y;
    v->unk0.z = pos.z;
}
inline void fn_setColour(Struct_800A14C0_Vertex3D* v, unsigned char red, unsigned char green, unsigned char blue,
                         unsigned char alpha) {
    v->unk18.red = red;
    v->unk18.green = green;
    v->unk18.blue = blue;
    v->unk18.alpha = alpha;
}

// 0x800A900C
// Starts a particle's trail: every position in it is where the particle is
RpPrtStdEmitter* fn_800A900C(RpAtomic* atomic, RpPrtStdEmitter* emitter) {
    // NON-MATCHING: first draft
    RpPrtStdParticleBatch* batch = emitter->unk20;
    if (batch == 0) {
        return emitter;
    }
    char* particle = (char*)batch + batch->unk14;
    int ptank = fn_8033E8E8(emitter->unkC->unk10, 6);
    int lengthOffset = fn_8033E8E8(emitter->unkC->unk10, lbl_prop_trailLength);
    int trailOffset = fn_8033E8E8(emitter->unk18->unk10, lbl_prop_trail);
    int headOffset = fn_8033E8E8(emitter->unk18->unk10, lbl_prop_trailHead);
    if (ptank >= 0) {
        RpPrtStdEmitterPTank* t = (RpPrtStdEmitterPTank*)((char*)emitter + ptank);
        RpPTankLockStruct pos, colour, size;
        RpPTankAtomicLock(t->unk18, &pos, 1, 0x80000000);
        RpPTankAtomicLock(t->unk18, &colour, 2, 0x80000000);
        unsigned char* p = pos.data;
        RpPTankAtomicLock(t->unk18, &size, 4, 0x80000000);
        unsigned char* c = colour.data != 0 ? colour.data : (unsigned char*)&RPPTANKATOMICDATA(t->unk18)->unkC4;
        int stride = emitter->unk18->unkC;
        if (batch != 0 && batch->unk10 != -1) {
            // Only the particles made since the last time
            int first = batch->unk10;
            unsigned int count = batch->unk8 - first;
            particle += stride * first;
            c += colour.stride * first;
            p += pos.stride * first;
            for (unsigned int n = 0; n < count; n++) {
                unsigned int i = *(unsigned int*)((char*)emitter + lengthOffset);
                Struct_800A8608_Trail* trail = (Struct_800A8608_Trail*)(particle + trailOffset);
                while (i-- != 0) {
                    trail[i].unk0 = *(RwV3d*)p;
                    trail[i].unkC = *(Struct_800A8608_Colour*)c;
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
RpPrtStdParticleBatch* fn_800A91FC(RpPrtStdEmitter* emitter, RpPrtStdParticleBatch* batch) {
    // NON-MATCHING: first draft
    char* particle = (char*)batch + batch->unk14;
    int stride = batch->unk4->unkC;
    unsigned int count = batch->unk8;
    int trailOffset = fn_8033E8E8(emitter->unk18->unk10, lbl_prop_trail);
    int headOffset = fn_8033E8E8(emitter->unk18->unk10, lbl_prop_trailHead);
    RpPrtStdEmitterPTank* t =
        (RpPrtStdEmitterPTank*)((char*)emitter + fn_8033E8E8(emitter->unkC->unk10, 6));
    RpPTankLockStruct pos, colour, size;
    RpPTankAtomicLock(t->unk18, &pos, 1, 0x80000000);
    RpPTankAtomicLock(t->unk18, &colour, 2, 0x80000000);
    RpPTankAtomicLock(t->unk18, &size, 4, 0x80000000);
    unsigned char* p = pos.data;
    unsigned char* c = colour.data != 0 ? colour.data : (unsigned char*)&RPPTANKATOMICDATA(t->unk18)->unkC4;
    float* s = size.data != 0 ? (float*)size.data : RPPTANKATOMICDATA(t->unk18)->unkB8;
    unsigned int* length = (unsigned int*)((char*)emitter + fn_8033E8E8(emitter->unkC->unk10, lbl_prop_trailLength));
    for (int n = count; n != 0; n--) {
        unsigned char head = *(unsigned char*)(particle + headOffset);
        Struct_800A8608_Trail* e = (Struct_800A8608_Trail*)(particle + trailOffset) + head;
        e->unk0 = *(RwV3d*)p;
        e->unkC = *(Struct_800A8608_Colour*)c;
        e->unk10 = *(float*)(particle + 4) < 0.01f ? 0.0f : (s[0] < s[1] ? s[0] : s[1]);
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
RpPrtStdEmitter* fn_800A93F4(RpAtomic* atomic, RpPrtStdEmitter* emitter) {
    // NON-MATCHING: first draft
    RpPrtStdEmitter* result = emitter;
    Struct_801788E0* r = reinterpret_cast<Struct_801788E0*>(fn_80176014()->unk0.unk0[8]);
    if (emitter->unk10 > 0) {
        int ptank = fn_8033E8E8(emitter->unkC->unk10, 6);
        int trailOffset = fn_8033E8E8(emitter->unk18->unk10, lbl_prop_trail);
        int headOffset = fn_8033E8E8(emitter->unk18->unk10, lbl_prop_trailHead);
        if (ptank >= 0) {
            RpPrtStdEmitterPTank* t = (RpPrtStdEmitterPTank*)((char*)emitter + ptank);
            if (t->unk8 != 0) {
                RwFrame* frame = fn_80176014()->unk50->unk4;
                RpMaterial* material = t->unk18->unk18->unk20[0];
                RwFrameGetLTM(frame);
                RpPTankLockStruct pos, colour, size;
                RpPTankAtomicLock(t->unk18, &pos, 1, 0x80000000);
                RpPTankAtomicLock(t->unk18, &colour, 2, 0x80000000);
                RpPTankAtomicLock(t->unk18, &size, 4, 0x80000000);
                unsigned char* p = pos.data;
                unsigned char* c =
                    colour.data != 0 ? colour.data : (unsigned char*)&RPPTANKATOMICDATA(t->unk18)->unkC4;
                float* s = size.data != 0 ? (float*)size.data : RPPTANKATOMICDATA(t->unk18)->unkB8;
                fn_8033E8E8(emitter->unkC->unk10, lbl_prop_trailLength);
                RpPrtStdParticleBatch* first = emitter->unk20->unk0;
                RpPrtStdParticleBatch* batch = first;
                int flags = 0x18;
                if (material->unk0 != 0) {
                    flags |= 1;
                    r->fn_80178CFC(1, (int)material->unk0->unk0);
                } else {
                    r->fn_80178CFC(1, 0);
                }
                r->fn_80178CFC(0x14, 1);
                int src = RPPTANKATOMICDATA(t->unk18)->unkA4;
                int dst = RPPTANKATOMICDATA(t->unk18)->unkA8;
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
                    Struct_80007C74 d = tail->unk0 - *(RwV3d*)p;
                    float lenSq = fn_dot(d, d);
                    if (lenSq > 0.01f) {
                        // Across the trail, facing the camera
                        Struct_80007C74 side = fn_cross(frame->unk10.unk20, d);
                        fn_80309598(lenSq);
                        side *= fn_803095EC(lenSq);
                        Struct_80007C74 front = side * s[0];
                        Struct_80007C74 at(*(RwV3d*)p);
                        Struct_80007C74 back = side * tail->unk10;
                        Struct_80007C74 old(tail->unk0);
                        Struct_80007C74 a = at + front;
                        Struct_80007C74 b = at - front;
                        Struct_80007C74 e = old + back;
                        Struct_80007C74 f = old - back;
                        fn_setPosition(&v[0], a);
                        fn_setColour(&v[0], ((Struct_800A8608_Colour*)c)->red, ((Struct_800A8608_Colour*)c)->green, ((Struct_800A8608_Colour*)c)->blue, ((Struct_800A8608_Colour*)c)->alpha);
                        v[0].unk1C = 0.0f;
                        v[0].unk20 = 0.0f;
                        fn_setPosition(&v[1], b);
                        fn_setColour(&v[1], ((Struct_800A8608_Colour*)c)->red, ((Struct_800A8608_Colour*)c)->green, ((Struct_800A8608_Colour*)c)->blue, ((Struct_800A8608_Colour*)c)->alpha);
                        v[1].unk1C = 1.0f;
                        v[1].unk20 = 0.0f;
                        fn_setPosition(&v[2], e);
                        fn_setColour(&v[2], tail->unkC.red, tail->unkC.green, tail->unkC.blue, tail->unkC.alpha);
                        v[2].unk1C = 0.0f;
                        v[2].unk20 = 1.0f;
                        fn_setPosition(&v[3], f);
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
                    p += pos.stride;
                    if (colour.data != 0) {
                        c += colour.stride;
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
RpPrtStdEmitter* fn_800A9960(RpPrtStdEmitter* emitter) {
    fn_800AF070(emitter);
    RpPrtStdEmitterClass* eclass = fn_8033B89C();
    RpPrtStdParticleClass* pclass = fn_8033D994();
    int eCount;
    int pCount;
    RpPrtStdEmitterCallBacks* eOld;
    RpPrtStdParticleCallBacks* pOld;
    fn_8033BB8C(emitter->unkC, &eCount, &eOld);
    fn_8033DC20(emitter->unk18, &pCount, &pOld);
    RpPrtStdEmitterCallBacks* eNew =
        (RpPrtStdEmitterCallBacks*)RwEngineInstance->unk134((eCount - 1) * sizeof(RpPrtStdEmitterCallBacks), 0x10000);
    RpPrtStdParticleCallBacks* pNew =
        (RpPrtStdParticleCallBacks*)RwEngineInstance->unk134((pCount - 1) * sizeof(RpPrtStdParticleCallBacks), 0x10000);
    int i;
    for (i = 0; i < eCount - 1; i++) {
        memcpy(&eNew[i], &eOld[i], sizeof(RpPrtStdEmitterCallBacks));
    }
    eNew[0].unk0[3] = (void*)fn_80341B90;
    for (i = 0; i < pCount - 1; i++) {
        memcpy(&pNew[i], &pOld[i + 1], sizeof(RpPrtStdParticleCallBacks));
    }
    fn_8033BA54(eclass, eCount - 1, eNew);
    fn_8033DB3C(pclass, pCount - 1, pNew);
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
    fn_8033BCB8(emitter->unkC, &props);
    fn_8033E8E8(props, lbl_prop_trailLength);
    fn_8033E854(props, &count, &ids, &offsets, &sizes);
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
    props = fn_8033E0AC(keptIds.unk4, keptIds.unk0, keptSizes.unk0);
    fn_8033BBA0(eclass, props);

    // The particles' properties, without the trail and its newest position
    const int pRemove[2] = { lbl_prop_trail, lbl_prop_trailHead };
    keptIds.fn_resize(0);
    keptSizes.fn_resize(0);
    fn_8033DD4C(emitter->unk18, &props);
    fn_8033E854(props, &count, &ids, &offsets, &sizes);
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
    props = fn_8033E0AC(keptIds.unk4, keptIds.unk0, keptSizes.unk0);
    fn_8033DC34(pclass, props);

    fn_8033B940(emitter->unkC);
    fn_8033DA28(emitter->unk18);
    emitter->unkC = eclass;
    emitter->unk18 = pclass;
    emitter->unkC->unk8++;
    emitter->unk18->unk8++;
    return emitter;
}
