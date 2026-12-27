// The file name is made up (the original's isn't known).
// The sprite widget's last functions, and the HUD: a screen manager drawn over the game with a
// parallel camera and three lights of its own, with the splits' layout, an overlay and a flashing
// message in demos. The names are made up.
#include "game/ui/unk_801F65A4.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/menus/unk_801F8B5C.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/unk_80260A60.h"
#include "game/system/unk_800C5BDC.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/rendering/unk_80175B84.h"
#include "game/unk_ids.h"
#include "game/rendering/unk_801786C8.h"
#include "engine/sound/unk_8004C728.h"
#include "engine/system/unk_8002096C.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/text/unk_800A14C0.h"
#include "engine/rendering/unk_80310BE0.h"
#include "engine/world/unk_8035550C.h"
#include <math.h>
#include <string.h>

struct RpWorld;
extern "C" {
RpLight* RpLightCreate(int type);
bool RpLightDestroy(RpLight* light);
RpLight* RpLightSetColor(RpLight* light, const RwRGBAReal* color);
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* m, const RwV3d* axis, float angle, int combine);
RwMatrixTag* RwMatrixOrthoNormalize(RwMatrixTag* out, const RwMatrixTag* in);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
RwCamera* RwCameraCreate();
bool RwCameraDestroy(RwCamera* camera);
RwCamera* RwCameraSetProjection(RwCamera* camera, int projection);
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float distance);
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float distance);
RwCamera* RwCameraSetViewWindow(RwCamera* camera, const RwV2d* window);
RwCamera* RwCameraClear(RwCamera* camera, const RwRGBA* colour, int mode);
RpWorld* RpWorldAddCamera(RpWorld* world, RwCamera* camera);
RpWorld* RpWorldRemoveCamera(RpWorld* world, RwCamera* camera);
// unk_800A144C.cpp (it has no header; both are stubs there, taking nothing)
void fn_800A14A4();
void fn_800A149C(RwCamera* camera);
}

// What's drawn each frame (only its mode here)
struct Struct_801F_DrawState {
    /* 0x00 */ int unk0[8];
    /* 0x20 */ int unk20;
};

// Where the line from a to b crosses the line from c to d (t is how far along the second)
bool fn_80007680(const Struct_800059D4* a, const Struct_800059D4* b, const Struct_800059D4* c,
                 const Struct_800059D4* d, float* t);

// unk_8002096C.cpp
extern RwCamera* lbl_804E6754;
// unk_8010BC20.cpp
extern Struct_801F_DrawState* lbl_804E6A18;
// unk_801E5EB4.cpp
extern bool lbl_804E6A58;
// unk_800633E8.cpp
extern float lbl_804E55E8;

// The HUD being set up, and the one there is
Struct_801F65A4* lbl_804E6A78;
Struct_801F65A4* lbl_804E6A7C;

// The limits of a point pulled into the view
#pragma push
#pragma explicit_zero_data on
float lbl_804E5E40 = 0.0f;
float lbl_804E5E44 = 1.0f;
float lbl_804E5E48 = 0.0f;
float lbl_804E5E4C = 1.0f;
#pragma pop

// The renderer's pass for the world's immediate-mode drawing
static inline Struct_801788E0* fn_getPass3D() {
    return ((Struct_801788E0**)fn_80176014()->unk0.unk0)[6];
}

// Turns m about an axis, by angle degrees
static inline void fn_rotate(RwMatrixTag* m, float x, float y, float z, float angle, int combine) {
    RwV3d axis;
    axis.x = x;
    axis.y = y;
    axis.z = z;
    RwMatrixRotate(m, &axis, angle, combine);
}

// Makes the renderer use a set of lights, and takes the set away
static inline void fn_pushLights(Struct_80175B84* renderer, const Struct_800AAD20& lights) {
    if (renderer->unkD14 == 0) {
        renderer->unkD04.fn_80009A94(lights);
    }
}
static inline void fn_popLights(Struct_80175B84* renderer) {
    if (renderer->unkD14 == 0 && renderer->unkD04.unk4 > 1) {
        renderer->unkD04.unk4--;
    }
}

// The renderer's lights
static inline Struct_800AAF34* fn_lights()
{
    Struct_800AAF34* lights = &fn_80176014()->unk108;
    return lights;
}

// Sets the lights' ambient light and gives the one in use before
static inline unsigned char fn_swapAmbient(Struct_800AAF34* lights, unsigned char index)
{
    unsigned char old = lights->unkBF5;
    lights->fn_800AB698(index);
    return old;
}

// 0x801F65A4
Struct_801F65A4::Struct_801F65A4() {
    unkD8 = false;
    unkDC = 0;
    unkD4 = 0.0f;
    unkD0 = 0.0f;
    unkCC = 0.0f;
    unkC8 = 0.0f;
    unkC4 = 0.0f;
    unkC0 = 0.0f;
    unkB0.unk0 = unkD0;
    unkB0.unk4 = unkD4;
    lbl_804E6A58 = true;
    unkE4 = 0;
    unkEC = 0;
    unkF0 = 0;
    unkF4.unk0 = -1;
    unkF8 = 0;
    unkFC = 0;
    unk100 = 0;
    unk104 = 0xFF;
    unk105 = 0xFF;
    unk106 = 0xFF;
}

// 0x801F6660
Struct_801F65A4::~Struct_801F65A4() {
    if (this == lbl_804E6A7C) {
        lbl_804E6A7C = 0;
    }
}

// 0x801F66E8
Struct_801F65A4* fn_801F66E8() {
    if (lbl_804E6A7C != 0) {
        return lbl_804E6A7C;
    }
    Struct_80061FC8* game = fn_800213F0(lbl_804E674C);
    if (game != 0) {
        return (Struct_801F65A4*)game->fn_8006202C("HUD");
    }
    return 0;
}

// 0x801F673C
// Steps its screens on
bool Struct_801F65A4::fn_vt10(float dt) {
    if (!Struct_801E47AC::fn_vt10(dt)) {
        return false;
    }
    if (unkEC != 0) {
        unkEC->fn_vt1C(dt);
    }
    if (unkF0 != 0) {
        unkF0->fn_vt1C(dt);
    }
    return unkE0->fn_vt1C(dt);
}

// Adds (x, y, z) to where m puts things
static inline void fn_translate(Struct_80104D88_Matrix& m, float x, float y, float z)
{
    m.unk0.pos.x += x;
    m.unk0.pos.y += y;
    m.unk0.pos.z += z;
}

// 0x801F67DC
// Draws its screens with its camera
bool Struct_801F65A4::fn_vt14(float dt) {
    if (unkDC != 0 && lbl_804E6A18->unk20 < 0) {
        static Struct_80104D88_Matrix m;
        Struct_801F_Size size(unkD0, unkD4);
        m.fn_identity();
        m.unk0.right.x = size.unk0;
        m.unk0.up.y = size.unk4;
        m.unk0.at.z = size.unk4;
        fn_translate(m, unkC8, unkCC, 500.0f);
        fn_800A14A4();
        fn_800A149C(unkDC);
        RwRGBA colour = {0, 0, 0, 0};
        RwCameraClear(unkDC, &colour, 2);
        fn_801F69D8(unkF0, &m.unk0);
        fn_801F69D8(unk54, &m.unk0);
        fn_801F69D8(unkEC, &m.unk0);
        fn_801F69D8(unkE0, &m.unk0);
        if (fn_800C8A34(false)) {
            if (unkE4 == 0) {
                fn_801F774C();
            }
            unkE8 += dt;
            if (unkE8 >= 1.0f) {
                unkE8 -= 1.0f;
            }
            if (unkE8 < 0.5f) {
                fn_801F69D8(unkE4, &m.unk0);
            }
        }
        fn_800A14A4();
        fn_800A149C(lbl_804E6754);
    }
    return true;
}

// 0x801F69D8
// Draws a screen (if it has anything to show) with the HUD's camera and lights
void Struct_801F65A4::fn_801F69D8(Struct_801E1A2C* screen, RwMatrixTag* m) {
    if (screen != 0 && screen->unk68 && screen->fn_801E20B0() > 0) {
        fn_800A1608(unkDC);
        Struct_800AAF34* lights = fn_lights();
        unsigned char ambient = fn_swapAmbient(lights, unk106);
        fn_pushLights(fn_80176014(), unkF4);
        fn_80176014()->unkD14++;
        fn_80176014()->fn_80176448(unkDC, -1);
        Struct_801788E0* pass = fn_getPass3D();
        pass->fn_80178CFC(6, 1);
        pass->fn_80178CFC(8, 0);
        pass->fn_80178CFC(0x1D, 5);
        pass->fn_80178CFC(0x1E, 2);
        pass->fn_80178CFC(9, 2);
        pass->fn_80178CFC(10, 5);
        pass->fn_80178CFC(11, 6);
        pass->fn_80178CFC(12, 1);
        pass->fn_80178CFC(0x14, 1);
        screen->fn_vt20(m);
        fn_80176014()->fn_801764F0();
        fn_80176014()->unkD14--;
        fn_popLights(fn_80176014());
        lights->fn_800AB698(ambient);
        fn_800A1610(true);
    }
}

// 0x801F6BBC
// Sets up its camera, its screens and its lights
bool Struct_801F65A4::fn_vt0C() {
    if (!Struct_801E47AC::fn_vt0C()) {
        return false;
    }
    if (!fn_801F7164()) {
        return false;
    }
    fn_801F73C0(0.844f, 0.808f);
    unkD8 = true;
    lbl_804E6A78 = this;
    if (unkC0 == 0.0f) {
        fn_801F73C0(0.844f, 0.808f);
    }
    unkF0 = new Struct_801E1A2C("SplitsLayout");
    if (unkF0 != 0 && unkF0->fn_vt18()) {
        unkF0->unk1C = this;
        unkF0->unk68 = true;
    }
    unkE0 = new Struct_80260A60("Overlay");
    unkE0->unk1C = this;
    unkE0->fn_vt18();
    unkE0->fn_vt14(true);
    Struct_800AAF34* lights = fn_lights();
    if (lights != 0) {
        unk100 = RpLightCreate(2);
        unkFC = RpLightCreate(1);
        RwFrame* frame = RwFrameCreate();
        _rwObjectHasFrameSetFrame(unkFC, frame);
        RwMatrixTag m;
        fn_rotate(&m, 0.0f, 1.0f, 0.0f, 30.0f, 0);
        fn_rotate(&m, 1.0f, 0.0f, 0.0f, -40.0f, 2);
        RwFrameTransform(frame, &m, 0);
        unkF8 = RpLightCreate(1);
        frame = RwFrameCreate();
        _rwObjectHasFrameSetFrame(unkF8, frame);
        fn_rotate(&m, 0.0f, 1.0f, 0.0f, -10.0f, 0);
        fn_rotate(&m, 1.0f, 0.0f, 0.0f, 50.0f, 2);
        RwFrameTransform(frame, &m, 0);
        unk106 = lights->fn_800AAF34(unk100, 0);
        unk105 = lights->fn_800AAF34(unkFC, 0);
        unk104 = lights->fn_800AAF34(unkF8, 0);
        RwRGBAReal ambient;
        ambient.red = 0.3f;
        ambient.green = 0.4f;
        ambient.blue = 0.4f;
        ambient.alpha = 1.0f;
        RpLightSetColor(unk100, &ambient);
        RwRGBAReal key;
        key.red = 0.8f;
        key.green = 0.7f;
        key.blue = 0.05f;
        key.alpha = 1.0f;
        RpLightSetColor(unkFC, &key);
        RwRGBAReal fill;
        fill.red = 0.8f;
        fill.green = 0.3f;
        fill.blue = 0.8f;
        fill.alpha = 1.0f;
        RpLightSetColor(unkF8, &fill);
        unkF4.unk0 = -1;
        unkF4.unk0b[0] = unk105;
        unkF4.unk0b[1] = unk104;
    }
    return Struct_801E47AC::fn_vt0C();
}

// 0x801F6F68
// Frees its screens, camera and lights
bool Struct_801F65A4::fn_vt18() {
    if (unkE0 != 0) {
        unkE0->fn_vt24();
        if (unkE0 != 0) {
            delete unkE0;
            unkE0 = 0;
        }
    }
    if (unkF0 != 0) {
        unkF0->fn_vt24();
        if (unkF0 != 0) {
            delete unkF0;
            unkF0 = 0;
        }
    }
    if (unkE4 != 0) {
        unkE4->fn_vt24();
        if (unkE4 != 0) {
            delete unkE4;
            unkE4 = 0;
        }
    }
    fn_801F7330();
    Struct_800AAF34* lights = fn_lights();
    if (lights != 0) {
        if (unk104 != 0xFF) {
            lights->fn_800AB044(unk104);
            unk104 = 0xFF;
        }
        if (unk105 != 0xFF) {
            lights->fn_800AB044(unk105);
            unk105 = 0xFF;
        }
        if (unk106 != 0xFF) {
            lights->fn_800AB044(unk106);
            unk106 = 0xFF;
        }
    }
    if (unk100 != 0) {
        RpLightDestroy(unk100);
        unk100 = 0;
    }
    if (unkF8 != 0) {
        RwFrame* frame = static_cast<RwFrame*>(unkF8->object.object.parent);
        _rwObjectHasFrameSetFrame(unkF8, 0);
        RpLightDestroy(unkF8);
        unkF8 = 0;
        RwFrameDestroy(frame);
    }
    if (unkFC != 0) {
        RwFrame* frame = static_cast<RwFrame*>(unkFC->object.object.parent);
        _rwObjectHasFrameSetFrame(unkFC, 0);
        RpLightDestroy(unkFC);
        unkFC = 0;
        RwFrameDestroy(frame);
    }
    unkD8 = false;
    lbl_804E6A78 = 0;
    return Struct_801E47AC::fn_vt18();
}

// 0x801F7164
// Makes its camera, looking flat at the screen
bool Struct_801F65A4::fn_801F7164() {
    if ((unkDC = RwCameraCreate()) == 0) {
        return false;
    }
    _rwObjectHasFrameSetFrame(unkDC, RwFrameCreate());
    unkDC->frameBuffer = lbl_804E676C->unk4;
    unkDC->zBuffer = lbl_804E676C->unk8;
    if (unkDC->object.object.parent != 0 && unkDC->frameBuffer != 0) {
        RwCameraSetProjection(unkDC, 2);
        RwCameraSetNearClipPlane(unkDC, 1.0f);
        RwCameraSetFarClipPlane(unkDC, 1000.0f);
        RwMatrixTag* m = &static_cast<RwFrame*>(unkDC->object.object.parent)->unk10;
        m->at.z = 1.0f;
        m->up.y = 1.0f;
        m->right.x = 1.0f;
        m->up.x = 0.0f;
        m->right.z = 0.0f;
        m->right.y = 0.0f;
        m->at.y = 0.0f;
        m->at.x = 0.0f;
        m->up.z = 0.0f;
        m->pos.z = 0.0f;
        m->pos.y = 0.0f;
        m->pos.x = 0.0f;
        m->flags |= 0x20003;
        RwV2d window;
        window.x = unkDC->frameBuffer->width;
        window.y = unkDC->frameBuffer->height;
        window.x *= 0.5f;
        window.y *= 0.5f;
        RwCameraSetViewWindow(unkDC, &window);
        m->pos.x = window.x;
        m->pos.y = window.y;
        m->pos.z = 0.0f;
        m->up.y = -1.0f;
        m->right.x = -1.0f;
        RwMatrixOrthoNormalize(m, m);
        RwFrameUpdateObjects(static_cast<RwFrame*>(unkDC->object.object.parent));
        RpWorldAddCamera(fn_80176014()->unk4C, unkDC);
    } else {
        RwCameraDestroy(unkDC);
        return false;
    }
    return true;
}

// 0x801F7330
// Frees its camera
void Struct_801F65A4::fn_801F7330() {
    if (unkDC != 0) {
        RpWorld* world = fn_80176014()->unk4C;
        RpWorldRemoveCamera(world, unkDC);
        RwFrame* frame = static_cast<RwFrame*>(unkDC->object.object.parent);
        if (frame != 0) {
            _rwObjectHasFrameSetFrame(unkDC, 0);
            RwFrameDestroy(frame);
        }
        unkDC->frameBuffer = 0;
        unkDC->zBuffer = 0;
        RwCameraDestroy(unkDC);
        unkDC = 0;
    }
}

// 0x801F73C0
// Sets the part of the screen in use (as fractions of it, centred)
void Struct_801F65A4::fn_801F73C0(float width, float height) {
    float margin = 0.5f * (1.0f - width);
    unkC0 = lbl_804E676C->unk4->width;
    unkC4 = lbl_804E676C->unk4->height;
    unkC8 = ceil(margin * unkC0);
    unkD0 = ceil(width * unkC0);
    unkCC = floor(0.5f * (1.0f - height) * unkC4);
    unkD4 = floor(height * unkC4);
    unkB0.unk0 = unkD0;
    unkB0.unk4 = unkD4;
}

// 0x801F74E0
void Struct_801F65A4::fn_801F74E0(float* x, float* y, float* width, float* height) {
    *x = unkC8;
    *y = unkCC;
    *width = unkD0;
    *height = unkD4;
}

// 0x801F7504
void Struct_801F65A4::fn_801F7504(float* width, float* height) {
    *width = unkC0;
    *height = unkC4;
}

// 0x801F7518
void fn_801F7518(float margin, float* x, float* y) {
    Struct_800059D4 middle(0.5f, 0.5f, 0.0f);
    Struct_800059D4 corner(0.5f - margin, 0.5f - margin, 0.5f);
    Struct_800059D4 middle2(0.5f, 0.5f, 0.0f);
    Struct_800059D4 point(*x, *y, 0.0f);
    float t = 0.0f;
    if (fn_80007680(&middle, &corner, &point, &middle2, &t)) {
        *x = fn_clamp(point.x + t * (middle2.x - point.x), lbl_804E5E40, lbl_804E5E44);
        *y = fn_clamp(point.y + t * (middle2.y - point.y), lbl_804E5E48, lbl_804E5E4C);
    }
}

// 0x801F762C
bool Struct_801F65A4::fn_vt98(const Struct_8009A2A8& name, bool direct) {
    if (direct) {
        return Struct_801E47AC::fn_vt70(name);
    }
    return fn_vt70(name);
}

// 0x801F7668
bool Struct_801F65A4::fn_vt70(const Struct_8009A2A8& name) {
    Struct_80061FC8* game = fn_800213F0(lbl_804E674C);
    if (game != 0) {
        Struct_801F8B5C* loading = (Struct_801F8B5C*)game->fn_8006202C("SBLoadingModule");
        if (loading != 0 && !loading->fn_801FB41C()) {
            loading->unkD4.fn_add(Struct_8009A2A8(name.unk0));
            return true;
        }
    }
    return Struct_801E47AC::fn_vt70(name);
}

// 0x801F774C
// Makes the demo's message
void Struct_801F65A4::fn_801F774C() {
    if (unkE4 == 0) {
        unkE4 = new Struct_801E1A2C("DemoLayout");
        if (unkE4 != 0) {
            unkE4->unk1C = this;
            Struct_801E8300* w = unkE4->fn_801E155C("demo_message", 0, -1);
            if (w != 0) {
                w->unk6E = false;
                Struct_801F377C* message = (Struct_801F377C*)w;
                message->fn_vt54("999-600");
                message->fn_801E8F3C(0.5f, 0.8f, 0.0f, 3);
                message->unk68 = 3;
                message->fn_801F4774("sbspongeboy.fon");
                message->fn_vt28(true);
            }
            unkE4->unk68 = true;
        }
        unkE8 = 0.0f;
    }
}

// Dummy, not in the game: the linker stripped whatever used this string. What it did is unknown.
static const char* dummy() {
    return "999-602";
}

// 0x801F78F0
bool Struct_801F65A4::fn_vt50() {
    return true;
}

// 0x801F78F8
// The HUD's aspect ratio
float Struct_801F65A4::fn_vt8C() {
    if (lbl_804E676C->unk14) {
        return 1.0f;
    }
    return lbl_804E55E8;
}

// 0x801F7918
bool Struct_801F65A4::fn_vt90() {
    return true;
}
