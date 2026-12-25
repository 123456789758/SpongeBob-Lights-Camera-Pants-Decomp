#ifndef ENGINE_UNK_8001BDBC_H
#define ENGINE_UNK_8001BDBC_H

#include "engine/physics/unk_80009DAC.h"
#include "engine/util/unk_8009A140.h"
#include "engine/physics/unk_80007BC8.h"

// A shared, reference-counted wrapper round a RenderWare animation (made in unk_8001BDBC.cpp,
// released in unk_8001BE4C.cpp), and the RenderWare animation types the engine uses. Placeholder
// names throughout.

// RenderWare's animation types: only the parts the engine uses, under placeholder field names
struct RtAnimInterpInfo {
    int unk0;
    int unk4;
};

struct RtAnimAnimation {
    RtAnimInterpInfo* unk0;
    int unk4;
    int unk8;
    // How long it lasts
    float unkC;
    // The key frames, and the custom data (for compressed key frames, the translations' offset and
    // scale)
    void* unk10;
    float* unk14;
};

// A hierarchy's interpolated frame: two keyframes, then a rotation and a translation
struct RpHAnimInterpFrame {
    void* unk0;
    void* unk4;
    float unk8;
    float unkC;
    float unk10;
    float unk14;
    float unk18;
    float unk1C;
    float unk20;
};

struct RtAnimInterpolator {
    // Interpolated frame i (they follow the interpolator)
    RpHAnimInterpFrame* fn_frame(int i) {
        return (RpHAnimInterpFrame*)((char*)(this + 1) + i * unk24);
    }

    RtAnimAnimation* unk0;
    float unk4;
    void* unk8;
    void* unkC;
    void* unk10;
    float unk14;
    void* unk18;
    void* unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
    int unk34;
    RtAnimInterpolator* unk38;
    void* unk3C;
    void* unk40;
    void* unk44;
    void* unk48;
};

struct RpHAnimHierarchy {
    unsigned int unk0;
    int unk4;
    Struct_80007BC8* unk8;
    void* unkC;
    void* unk10;
    void* unk14;
    RpHAnimHierarchy* unk18;
    int unk1C;
    RtAnimInterpolator* unk20;
};

struct RpSkin;

extern "C" {
void fn_8037CA48(RtAnimAnimation* anim);
int fn_8037CE58(RtAnimAnimation* anim);
RtAnimInterpolator* RtAnimInterpolatorCreate(int numNodes, int keyFrameSize);
void RtAnimInterpolatorDestroy(RtAnimInterpolator* interp);
int fn_8037CF68(RtAnimInterpolator* interp, RtAnimAnimation* anim);
void fn_8037D1A4(RtAnimInterpolator* interp, float time);
void fn_8037D44C(RtAnimInterpolator* interp, float time);
void fn_8037D860(RtAnimInterpolator* interp, float time);
void fn_80327814(void* p);
void fn_8037D0A0(RtAnimInterpolator* interp, int type);
void fn_8037D168(RtAnimInterpolator* out, RtAnimInterpolator* in);
void fn_8037D8A4(RtAnimInterpolator* out, RtAnimInterpolator* a, RtAnimInterpolator* b, float alpha);
void fn_8032C154(RpHAnimHierarchy* h);
Struct_80007BC8* fn_8032C22C(RpHAnimHierarchy* h);
void fn_8032CA64(RpHAnimHierarchy* h);
const Struct_80007BC8* RpSkinGetSkinToBoneMatrices(RpSkin* skin);
Struct_80007BC8* RwMatrixInvert(Struct_80007BC8* out, const Struct_80007BC8* in);
}

// An entry of Struct_8001BECC
struct Struct_8001BECC_Entry {
    float unk0;
    Struct_8009A2A8 unk4;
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

    Struct_8001BECC_Entry* unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkC;
};

struct Struct_8001BDBC {
    ~Struct_8001BDBC() {
        if (unk3C != 0) {
            fn_8037CA48(unk3C);
        }
        if (unk28 != 0) {
            fn_80327814(unk28);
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

    int unk0;
    int unk4;
    float unk8;
    float unkC;
    float unk10;
    float unk14;
    Struct_80007C74 unk18;
    float unk24;
    void* unk28;
    Struct_8001BECC unk2C;
    RtAnimAnimation* unk3C;
    int unk40;
};

// A new one for anim (with one reference)
Struct_8001BDBC* fn_8001BDBC(RtAnimAnimation* anim);
// Drops a reference, destroying it with the last
void fn_8001BE4C(Struct_8001BDBC* p);

#endif
