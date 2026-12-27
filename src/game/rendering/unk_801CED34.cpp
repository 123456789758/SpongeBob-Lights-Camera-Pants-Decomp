// The file name is made up (the original's isn't known).
// The objects with blob shadows: they draw their shadow into a texture through a camera of their
// own, and lay it on the ground. The names are made up.
#include "game/minigames/goolagoon/inflatablepants/unk_801C0A78.h"
#include "game/camera/unk_801CDD44.h"
#include "game/rendering/unk_800AD704.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/camera/unk_8004EB88.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/world/unk_8006E550.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/math/unk_80093398.h"
#include "engine/math/unk_80093884.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/cutscenes/unk_80054C8C.h"
#include "engine/math/unk_80309484.h"
#include "engine/rendering/unk_80310BE0.h"
#include "engine/rendering/unk_803128D8.h"
#include "engine/camera/unk_8030B280.h"
#include "engine/objects/unk_803508D0.h"

// RenderWare's engine: its z buffer's near value, its render states and its 2D primitives
struct Struct_801CECAC_Engine {
    /* 0x00 */ int unk0[7];
    /* 0x1C */ float unk1C;
    /* 0x20 */ int (*unk20)(int state, void* value);
    /* 0x24 */ int unk24[3];
    /* 0x30 */ int (*unk30)(int type, void* verts, int count);
};
// A vertex of a 2D quad
struct Struct_801CF678_Vertex {
    /* 0x00 */ float unk0;  // the screen position
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ RwRGBA unkC;
    /* 0x10 */ float unk10;  // the texture position
    /* 0x14 */ float unk14;
};

extern "C" {
extern Struct_801CECAC_Engine* RwEngineInstance;
void RwRasterDestroy(RwRaster* r);
void RwTextureSetRaster(RwTexture* t, RwRaster* r);
void RwTextureDestroy(RwTexture* t);
RwTexture* RwTextureCreate(RwRaster* r);
RwRaster* RwRasterCreate(int width, int height, int depth, int flags);
void RwRasterPushContext(RwRaster* r);
void RwRasterClear(int pixel);
void RwRasterPopContext();
bool RpClumpDestroy(RpClump* clump);
RpClump* fn_80351C54(RpClump* clump);  // makes a copy of a clump, it seems
RpAtomic* AtomicDefaultRenderCallBack(RpAtomic* atomic);
RwCamera* RwCameraSetProjection(RwCamera* camera, int projection);
RwCamera* RwCameraSetViewWindow(RwCamera* camera, const RwV2d* window);
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float d);
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float d);
RwCamera* RwCameraClear(RwCamera* camera, RwRGBA* color, int mode);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
void RwGameCubeCameraTextureFlush(RwRaster* r, int x);
// Renders a clump
void fn_80351788(RpClump* clump);
}

// unk_800AB6D8.cpp
extern int lbl_804E6940;  // the atomics' plugin offset

inline Struct_80007C74::Struct_80007C74() {}

// 0x801CED34
Struct_801CED34::Struct_801CED34(const Struct_80026CAC& h)
    : Struct_8002780C(h, 0x8000), unk88(0), unk8C(0), unk90(0), unk96(false),
      unk98(0.0f, 0.0f, 0.0f), unkA4(0), unkA8(false), unkA9(false), unkAA(false), unkAB(false),
      unkAC(false), unkB0(-1) {
}

// 0x801CEDD4
Struct_801CED34::~Struct_801CED34() {
}

// A colour value from 0 to 1 as one from 0 to 255
static inline float fn_scale(float v) {
    v = 255.0f * v;
    return v;
}

// 0x801CEE54
// Sets it up from its data
bool Struct_801CED34::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_8002780C::fn_vt24(world, data);
    Struct_801CEE54_Data* d = static_cast<Struct_801CEE54_Data*>(data);
    Struct_801CFC2C::unk4 = fn_scale(d->unk74);
    Struct_801CFC2C::unk5 = fn_scale(d->unk78);
    Struct_801CFC2C::unk6 = fn_scale(d->unk7C);
    unk94 = fn_80064600(d->unk6C);
    Struct_801CFC2C::unk8 = d->unk80;
    Struct_801CFC2C::unkC = d->unk84;
    unkA4 = d->unk88;
    unkA8 = d->unk8C != 0;
    unkA9 = d->unk8D != 0;
    unkAA = d->unk8E != 0;
    unkAB = d->unk8F != 0;
    unkAC = d->unk90 != 0;
    unk98 = d->unk94;
    unk88 = 0;
    unk8C = 0;
    if (d->unk70 != 0 && d->unk70[0] != '\0') {
        unk94 = 0xFF;
        unk95 = fn_80064600(d->unk70);
    } else {
        unk95 = 0xFF;
    }
    fn_801CF3F0(true);
    return true;
}

// 0x801CEFD4
void* Struct_801CED34::fn_vt0C_Shadow() {
    if (unk8C != 0) {
        return unk8C;
    }
    return fn_800646AC(unk94);
}

// 0x801CF014
// Whether its shadow is to be drawn: the object it's attached to is shown and was drawn lately
bool Struct_801CED34::fn_vt10_Shadow() {
    if (unk38 != 0 && !unk38->unk2C_80) {
        return false;
    }
    Struct_80021F3C* parent = fn_801CF788();
    if (parent == 0) {
        return false;
    }
    if (unkA8) {
        if (parent->fn_80022E30()->fn_parent() != 0) {
            return false;
        }
    }
    Struct_80042090* model = parent->unk38;
    if (model == 0) {
        return false;
    }
    if (unk96) {
        if (unkAC) {
            return true;
        }
        return unk50->unk8 - model->unk30 < 0xF;
    }
    return false;
}

// 0x801CF114
// Where its shadow is cast from
void Struct_801CED34::fn_vt14_Shadow(Struct_80007C74* pos) {
    Struct_80021F3C* parent = fn_801CF788();
    Struct_80030D80* body = parent->unk2C;
    Struct_80009DAC* col;
    if (!unkA9 && body != 0 && (col = body->unk14) != 0) {
        pos->x = col->unk30.x;
        pos->y = col->unk30.y;
        pos->z = col->unk30.z;
        pos->y -= col->unk3C.y - 0.04f;
    } else {
        const RwV3d& at = RwFrameGetLTM(parent->unk6C)->pos;
        pos->x = at.x;
        pos->y = at.y;
        pos->z = at.z;
    }
    if (unkA4 != 0 && strlen(unkA4) != 0 && parent->unk30 != 0) {
        if (unkB0 < 0 && parent->fn_80022E30() != 0) {
            unkB0 = parent->fn_80022E30()->fn_8002D820(unkA4);
        }
        if (unkB0 >= 0) {
            Struct_80007C74 bone = parent->unk30->fn_8002B0CC(unkB0, false);
            // The bone's place, at the height pos already has
            bone.y = pos->y;
            *pos = bone;
        }
    }
    if (unkAA) {
        const RwMatrixTag* own = &unk6C->unk10;
        const RwMatrixTag* m = &parent->unk6C->unk10;
        Struct_80007C74 b(0.0f, 0.0f, 0.0f);
        fn_placeHere(&b, m);
        Struct_80007C74 a = own->pos;
        fn_placeHere(&a, m);
        Struct_80007C74 d = a;
        d -= b;
        d.y = 0.0f;
        *pos += d;
    }
    *pos += unk98;
}

// 0x801CF330
Struct_8006E550* Struct_801CED34::fn_vt18_Shadow() {
    if (unk5C != 0) {
        return unk60[0];
    }
    return 0;
}

// 0x801CF34C
void Struct_801CED34::fn_vt20_Shadow(float* x, float* y) {
    Struct_80007C74 scale;
    fn_80094F10(&unk6C->unk10, &scale);
    *x *= scale.z;
    *y *= scale.x;
}

// 0x801CF3B0
RwMatrixTag* Struct_801CED34::fn_vt1C_Shadow() {
    if (!unkAB) {
        return RwFrameGetLTM(fn_801CF788()->unk6C);
    }
    return RwFrameGetLTM(unk6C);
}

// 0x801CF3F0
void Struct_801CED34::fn_801CF3F0(bool on) {
    if (on) {
        if (unk38 == 0) {
            return;
        }
        if (Struct_801CFC2C::unk4 <= 1) {
            return;
        }
        unk38->unk28 = (void (*)())fn_801D154C;
        unk96 = true;
    } else {
        unk96 = false;
    }
}

// 0x801CF434
// Gives a cloned atomic the render callback its plugin has
static RpAtomic* fn_801CF434(RpAtomic* atomic, void* data) {
    atomic->renderCallBack = *(RpAtomic* (**)(RpAtomic*))((char*)atomic + lbl_804E6940 + 0x28);
    if (atomic->renderCallBack == 0) {
        atomic->renderCallBack = AtomicDefaultRenderCallBack;
    }
    return atomic;
}

// 0x801CF460
bool Struct_801CED34::fn_vt34() {
    if (unk90 != 0) {
        RwRasterDestroy(unk90);
        unk90 = 0;
    }
    if (unk8C != 0) {
        RwRaster* raster = unk8C->raster;
        RwTextureSetRaster(unk8C, 0);
        RwRasterDestroy(raster);
        RwTextureDestroy(unk8C);
        unk8C = 0;
    }
    if (unk88 != 0) {
        RpClumpDestroy(unk88);
        unk88 = 0;
    }
    if (unk50 != 0) {
        reinterpret_cast<Struct_801CFCE0*>(reinterpret_cast<char*>(unk50) + 0x1C4)
            ->fn_801D1688(this);
    }
    return Struct_80021F3C::fn_vt34();
}

// 0x801CF51C
// Its resources have loaded: makes the model its shadow is cast by, and its textures
void Struct_801CED34::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    if (unk95 != 0xFF && unk88 == 0) {
        unk88 = (RpClump*)fn_800646AC(unk95);
        if (unk88 != 0) {
            unk88 = fn_80351C54(unk88);
            Struct_80042090* model = fn_801CF754();
            void* clump = model != 0 ? model->fn_vt58() : 0;
            RpHAnimHierarchy* h;
            if (clump != 0 && (h = fn_8002BE98((RpClump*)clump)) != 0) {
                fn_8002BF04(unk88, h);
            }
            RpClumpForAllAtomics(unk88, fn_801CF434, 0);
            RwRaster* work = RwRasterCreate(32, 32, 32, 0x505);
            RwRasterPushContext(work);
            RwRasterClear(0);
            RwRasterPopContext();
            unk90 = work;
            RwRaster* shadow = RwRasterCreate(32, 32, 32, 0x505);
            RwRasterPushContext(shadow);
            RwRasterClear(0);
            RwRasterPopContext();
            if (shadow != 0) {
                unk8C = RwTextureCreate(shadow);
                if (unk8C != 0) {
                    RwTexture* t = unk8C;
                    t->filterAddressing = (t->filterAddressing & ~0xFF) | 2;
                }
            }
        }
    } else {
        unk88 = 0;
        unk8C = 0;
        unk90 = 0;
    }
}

// 0x801CF678
// Draws a quad over (x0, y0)-(x1, y1), its texture offset by uv
// (a black one)
static bool fn_801CF678(float x0, float y0, float x1, float y1, float z, float recipZ, float uv) {
    Struct_801CF678_Vertex v[4];
    float uv1 = 1.0f + uv;
    v[0].unk0 = x0;
    v[0].unk4 = y0;
    v[0].unk8 = z;
    v[0].unkC.red = 0;
    v[0].unkC.green = 0;
    v[0].unkC.blue = 0;
    v[0].unkC.alpha = 255;
    v[0].unk10 = uv;
    v[0].unk14 = uv;
    v[1].unk0 = x0;
    v[1].unk4 = y1;
    v[1].unk8 = z;
    v[1].unkC.red = 0;
    v[1].unkC.green = 0;
    v[1].unkC.blue = 0;
    v[1].unkC.alpha = 255;
    v[1].unk10 = uv;
    v[1].unk14 = uv1;
    v[2].unk0 = x1;
    v[2].unk4 = y0;
    v[2].unk8 = z;
    v[2].unkC.red = 0;
    v[2].unkC.green = 0;
    v[2].unkC.blue = 0;
    v[2].unkC.alpha = 255;
    v[2].unk10 = uv1;
    v[2].unk14 = uv;
    v[3].unk0 = x1;
    v[3].unk4 = y1;
    v[3].unk8 = z;
    v[3].unkC.red = 0;
    v[3].unkC.green = 0;
    v[3].unkC.blue = 0;
    v[3].unkC.alpha = 255;
    v[3].unk10 = uv1;
    v[3].unk14 = uv1;
    RwEngineInstance->unk30(4, v, 4);
    return true;
}

// 0x801CF754
Struct_80042090* Struct_801CED34::fn_801CF754() {
    Struct_80021F3C* parent = fn_801CF788();
    return parent != 0 ? parent->unk38 : 0;
}

// 0x801CF788
// The object it's attached to
Struct_80021F3C* Struct_801CED34::fn_801CF788() {
    Struct_8002CF54* parent = fn_80022E30()->fn_parent();
    return parent != 0 ? parent->fn_80023F9C() : 0;
}

// Blurs the shadow: draws it into the other raster a pixel off and back, twice (it isn't in the game
// by itself, only as part of fn_vt24_Shadow; its name is ours)
static void fn_blur(RwCamera* camera, RwRaster* shadow, RwRaster* work) {
    float width = shadow->width;
    float uv = 1.0f / width;
    float recipZ = 1.0f / camera->farPlane;
    for (unsigned int i = 0; i < 2; i++) {
        camera->frameBuffer = work;
        if (RwCameraBeginUpdate(camera) != 0) {
            RwEngineInstance->unk20(10, (void*)2);
            RwEngineInstance->unk20(11, (void*)1);
            RwEngineInstance->unk20(6, 0);
            RwEngineInstance->unk20(8, 0);
            RwEngineInstance->unk20(9, (void*)2);
            RwEngineInstance->unk20(1, shadow);
            fn_801CF678(0.0f, 0.0f, width, width, RwEngineInstance->unk1C, recipZ, uv);
            RwCameraEndUpdate(camera);
            RwGameCubeCameraTextureFlush(camera->frameBuffer, 0);
        }
        camera->frameBuffer = shadow;
        if (RwCameraBeginUpdate(camera) != 0) {
            RwEngineInstance->unk20(1, work);
            fn_801CF678(0.0f, 0.0f, width, width, RwEngineInstance->unk1C, recipZ, 0.0f);
            RwEngineInstance->unk20(10, (void*)5);
            RwEngineInstance->unk20(11, (void*)6);
            RwCameraEndUpdate(camera);
            RwGameCubeCameraTextureFlush(camera->frameBuffer, 0);
        }
    }
}

// Whether the object's shadow is drawn: always, the height isn't looked at (the original has a check
// of the object that always passes; that it's about the height is a guess)
static inline bool fn_checkHeight(Struct_80021F3C* o) {
    float height = fabsf(o->unk6C->unk10.pos.y);
    return true;
}

// 0x801CF7CC
// Renders the model into its texture, seen from above, and blurs it
void Struct_801CED34::fn_vt24_Shadow(RwCamera* camera) {
    if (unk8C == 0 || fn_801CF754() == 0 || !fn_checkHeight(fn_801CF788())) {
        return;
    }
    if (unk88 != 0) {
        RwSphere sphere;
        fn_800ADF84(unk88, &sphere);
        RwV2d window;
        window.x = 0.70710677f * sphere.radius;
        window.y = window.x;
        RwCameraSetProjection(camera, 2);
        RwCameraSetViewWindow(camera, &window);
        RwV3d pos = {0.0f, 0.0f, 0.0f};
        pos.y = 1.5f * sphere.radius;
        RwV3d target = {0.0f, 0.0f, 0.0f};
        RwV3d up = {0.0f, 0.0f, -1.0f};
        fn_800ADB1C(static_cast<RwFrame*>(camera->object.object.parent), &pos, &target, &up);
        RwRaster* shadow = unk8C->raster;
        camera->frameBuffer = shadow;
        RwCameraSetNearClipPlane(camera, 0.1f);
        RwCameraSetFarClipPlane(camera, 5.0f * sphere.radius);
        RwRGBA clear = {255, 255, 255, 0};
        RwCameraClear(camera, &clear, 1);
        RwCameraBeginUpdate(camera);
        RwEngineInstance->unk20(10, (void*)5);
        RwEngineInstance->unk20(11, (void*)6);
        fn_80351788(unk88);
        RwCameraEndUpdate(camera);
        RwGameCubeCameraTextureFlush(shadow, 0);

        fn_blur(camera, shadow, unk90);
        camera->frameBuffer = 0;
        camera->frameBuffer = shadow;
        RwCameraClear(camera, &clear, 2);
    }
}
