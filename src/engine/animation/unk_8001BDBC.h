#ifndef ENGINE_UNK_8001BDBC_H
#define ENGINE_UNK_8001BDBC_H

#include "engine/physics/unk_80009DAC.h"
#include "engine/util/unk_8009A140.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/animation/unk_8037C768.h"

// A shared, reference-counted wrapper round a RenderWare animation (made in unk_8001BDBC.cpp,
// released in unk_8001BE4C.cpp), and the engine's views of RenderWare's animation hierarchy.
// Placeholder names throughout.

struct RwFrame;

// A hierarchy's interpolated frame: two keyframes, then a rotation and a translation
struct RpHAnimInterpFrame {
    /* 0x00 */ void* unk0;
    /* 0x04 */ void* unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
};

struct RpHAnimHierarchy {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ Struct_80007BC8* unk8;
    /* 0x0C */ void* unkC;
    /* 0x10 */ void* unk10;
    /* 0x14 */ RwFrame* unk14;
    /* 0x18 */ RpHAnimHierarchy* unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ RtAnimInterpolator* unk20;
};

struct RpSkin;

extern "C" {
void fn_8037CA48(RtAnimAnimation* anim);
int fn_8037CE58(RtAnimAnimation* anim);
RtAnimInterpolator* RtAnimInterpolatorCreate(int numNodes, int keyFrameSize);
void RtAnimInterpolatorDestroy(RtAnimInterpolator* interp);
int fn_8037CF68(RtAnimInterpolator* interp, RtAnimAnimation* anim);
void RtAnimInterpolatorSubAnimTime(RtAnimInterpolator* interp, float time);
void RtAnimInterpolatorAddAnimTime(RtAnimInterpolator* interp, float time);
void RtAnimInterpolatorSetCurrentTime(RtAnimInterpolator* interp, float time);
void RpDMorphAnimationDestroy(void* p);
void RtAnimInterpolatorSetKeyFrameCallBacks(RtAnimInterpolator* interp, int type);
void RtAnimInterpolatorCopy(RtAnimInterpolator* out, RtAnimInterpolator* in);
void RtAnimInterpolatorBlend(RtAnimInterpolator* out, RtAnimInterpolator* a, RtAnimInterpolator* b, float alpha);
void fn_8032C154(RpHAnimHierarchy* h);
Struct_80007BC8* fn_8032C22C(RpHAnimHierarchy* h);
void RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy* h);
const Struct_80007BC8* RpSkinGetSkinToBoneMatrices(RpSkin* skin);
Struct_80007BC8* RwMatrixInvert(Struct_80007BC8* out, const Struct_80007BC8* in);
}

// An entry of Struct_8001BECC
struct Struct_8001BECC_Entry {
    /* 0x00 */ float unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
};

// A growable array whose entries are destroyed when it's cleared (its grow and copy are in
// unk_800636CC.cpp)
struct Struct_8001BECC {
    // The capacity a first grow starts from
    static unsigned int lbl_804E55F0;

    Struct_8001BECC() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    ~Struct_8001BECC() { fn_8001BECC(); }

    // Destroys every entry and frees them
    void fn_8001BECC();
    // Grows the capacity to at least n
    void fn_80063B78(unsigned int n, bool);
    Struct_8001BECC& operator=(const Struct_8001BECC& a);

    Struct_8001BECC_Entry& operator[](unsigned int i) const { return unk0[i]; }

    /* 0x00 */ Struct_8001BECC_Entry* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

struct Struct_8001BDBC {
    ~Struct_8001BDBC() {
        if (unk3C != 0) {
            fn_8037CA48(unk3C);
        }
        if (unk28 != 0) {
            RpDMorphAnimationDestroy(unk28);
            unk28 = 0;
        }
    }
    Struct_8001BDBC() {
        unk40 = 1;
        unk3C = 0;
        unk28 = 0;
        unk0 = 0;
        unk4 = 0;
        unk8 = 0.0f;
        unkC = 0.0f;
        unk10 = 0.0f;
        unk14 = 0.0f;
        unk18.x = unk18.y = unk18.z = 0.0f;
        unk24 = 0.0f;
    }

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ Struct_80007C74 unk18;
    /* 0x24 */ float unk24;
    /* 0x28 */ void* unk28;
    /* 0x2C */ Struct_8001BECC unk2C;
    /* 0x3C */ RtAnimAnimation* unk3C;
    /* 0x40 */ int unk40;
};

// A new one for anim (with one reference)
Struct_8001BDBC* fn_8001BDBC(RtAnimAnimation* anim);
// Drops a reference, destroying it with the last
void fn_8001BE4C(Struct_8001BDBC* p);

#endif
