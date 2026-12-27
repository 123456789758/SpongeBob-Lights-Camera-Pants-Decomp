// The file name is made up (the original's isn't known).
// The viewports: each one draws the world for the camera on top of its stack of cameras, on its
// own part of the screen (they can be split up in several ways), and can fade to a colour; the
// script functions that add them, split the screen, push and pop their cameras and fade them.
// Also the script functions of the characters' scores. The names are made up.
#include "game/rendering/unk_8010BC20.h"
#include "game/minigames/krustykrab/flippinout/unk_801090C0.h"
#include "game/rendering/unk_80175B84.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/sound/unk_80047788.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/camera/unk_8004CF80.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80093884.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>

inline Struct_80007C74::Struct_80007C74() {}

extern "C" {
RwRaster* RwRasterCreate(int width, int height, int depth, int flags);
bool RwRasterDestroy(RwRaster* raster);
RwRaster* RwRasterSubRaster(RwRaster* sub, RwRaster* raster, RwRect* rect);
void fn_800A149C(RwCamera* camera);
void fn_800A14A4();
}

extern gmType GM_VECTOR3;
// The camera that is drawing, and the viewport that is being drawn
extern RwCamera* lbl_804E6754;
Struct_8010BFDC* lbl_804E6A18;
// Whether the cameras' modes move
bool lbl_804E6A1C;
Struct_8010D524* lbl_804E6A20;

#pragma explicit_zero_data on
// What the splits are kept between
float lbl_804E58B8 = 0.0f;
float lbl_804E58BC = 1.0f;
#pragma explicit_zero_data off

// 0x8010BC20
Struct_8010BFDC::Struct_8010BFDC(Struct_800633E8* screen, int index) {
    unk100 = false;
    fn_setWindow(0.0f, 0.0f);
    unk20 = index;
    unk8.fn_setPos(0.0f, 0.0f);
    unk8.fn_setSize(1.0f, 1.0f);
    unk18 = screen->fn_ratio();
    unk1C = screen->fn_pixelRatio();
    unk4 = 0;
    unk24_7 = unk24_6 = fn_isSky(index);
    unk24_5 = true;
    unk24_4 = false;
    unk24_3 = false;
    unk28 = screen;
    unk2C = screen->fn_raster();
    unk30 = screen->fn_depthRaster();
}

// 0x8010BDA0
Struct_8010BFDC::~Struct_8010BFDC() {
    if (unk4 != 0) {
        delete unk4;
        unk4 = 0;
    }
    fn_8010C2F0();
    if (unk24_4) {
        RwRasterDestroy(unk2C);
        RwRasterDestroy(unk30);
    }
}

// 0x8010BE7C
// Moves it on a frame: its camera's mode, where the camera is for the sound, and the fade
void Struct_8010BFDC::fn_8010BE7C(float dt) {
    if (unk24_6) {
        Struct_80023FF8* camera = fn_8010C1A0();
        if (camera != 0 && lbl_804E6A1C) {
            if (camera->unk34 != 0) {
                camera->unk34->fn_vt2C(dt);
            }
            if (lbl_804E67C8 != 0) {
                Struct_800489D8* sound = lbl_804E67C8->unk64;
                if (sound != 0) {
                    Struct_80007BC8 m = *(const Struct_80007BC8*)RwFrameGetLTM(camera->unk6C);
                    sound->fn_8004A364(&m);
                }
            }
        }
    }
    fn_8010D2AC(dt);
}

// 0x8010BFDC
// Whether the camera it draws the world for sees it: the rasters are made the camera's, and the
// world is drawn (unless a fade has covered it all)
bool Struct_8010BFDC::fn_8010BFDC(RwCamera* camera) {
    if (!unk24_6) {
        return false;
    }
    camera->frameBuffer = unk2C;
    camera->zBuffer = unk30;
    if (!unk24_3) {
        if (unk4 != 0 && unk4->unk34 == 1.0f && unk4->unk20.alpha > 0.99f) {
            fn_80176014()->fn_80176448(camera, -1);
            fn_80176014()->fn_80176D10(&unk4->unk20.red);
            fn_80176014()->fn_801764F0();
            return false;
        }
    }
    lbl_804E6A18 = this;
    fn_800A149C(camera);
    return true;
}

// 0x8010C0BC
// Draws the fade (and the edge of the screen when the fade is over it) over what it drew
void Struct_8010BFDC::fn_8010C0BC() {
    lbl_804E6A18 = 0;
    fn_800A14A4();
    RwRGBAReal colour;
    bool faded = fn_8010D39C(this, &colour);
    if (faded || unk24_3) {
        RwCamera* camera = lbl_804E6754;
        fn_80176014()->fn_80176448(camera, -1);
        if (faded) {
            fn_80176014()->fn_80176D10(&colour.red);
        }
        if (unk24_3) {
            fn_80176014()->fn_80176F04(unk18);
        }
        fn_80176014()->fn_801764F0();
    }
}

// Puts it at x, y, w wide and h tall, and makes the rasters it draws into
void Struct_8010BFDC::fn_setRect(float x, float y, float w, float h) {
    unk8.unk0 = x;
    unk8.unk4 = y;
    unk8.unk8 = h;
    unk8.unkC = w;
    float aspect = w / h;
    unk18 = aspect * unk28->unkC;
    unk1C = aspect * unk28->unk10;
    unk24_5 = x == 0.0f && y == 0.0f && w == 1.0f && 1.0f == h;
    if (!unk24_5 && !unk24_4) {
        unk24_4 = true;
        unk2C = RwRasterCreate(0, 0, unk28->unk4->depth, 2);
        unk30 = RwRasterCreate(0, 0, unk28->unk8->depth, 1);
    }
    if (unk24_4) {
        RwRaster* screen = unk28->unk4;
        unsigned int width = screen->width;
        unsigned int height = screen->height;
        RwRect rect = {0, 0, 0, 0};
        rect.x = (int)(x * width);
        rect.y = (int)(y * height);
        rect.w = (int)(w * width);
        rect.h = (int)(h * height);
        RwRasterSubRaster(unk2C, screen, &rect);
        RwRasterSubRaster(unk30, unk28->unk8, &rect);
    }
}

// 0x8010C17C
// Where the viewport is: x, y, width and height
void fn_8010C17C(const Struct_8010BFDC* d, float* x, float* y, float* w, float* h) {
    *x = d->unk8.unk0;
    *y = d->unk8.unk4;
    *w = d->unk8.unkC;
    *h = d->unk8.unk8;
}

// 0x8010C1A0
// The camera it draws the world for (0 if none)
Struct_80023FF8* Struct_8010BFDC::fn_8010C1A0() {
    while (unk34.unk4 != 0) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(fn_getObject(unk34.unk0[unk34.unk4 - 1]));
        if (camera != 0) {
            return camera;
        }
        unk34.unk4--;
    }
    return 0;
}

// Takes the last handle to o out of the list (false if there is none)
static inline bool fn_takeOut(Struct_80009A94<Struct_80026CAC>& list, const Struct_80026CAC& h) {
    unsigned int i = list.fn_find(h);
    if (i != -1) {
        list.fn_eraseOrdered(i);
        return true;
    }
    return false;
}

// 0x8010C218
// Takes the camera off its stack (as many times as it's on it)
void Struct_8010BFDC::fn_8010C218(Struct_80023FF8* camera) {
    while (fn_takeOut(unk34, camera->unk58)) {
    }
}

// 0x8010C2F0
// Lets go of all the cameras
void Struct_8010BFDC::fn_8010C2F0() {
    for (unsigned int i = 0; i < unk34.unk4; i++) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(fn_getObject(unk34.unk0[i]));
        if (camera != 0) {
            camera->unkA0 = 0;
        }
    }
    unk34.fn_resize(0);
}

// 0x8010C3A8
// Puts the camera on top of the stack (or in place of all of them), moving over t from where the
// last one was
bool Struct_8010BFDC::fn_8010C3A8(Struct_80023FF8* camera, bool replace, float t) {
    if (unk20 < 0) {
        return false;
    }
    if (camera == 0) {
        return false;
    }
    Struct_80023FF8* last = fn_8010C1A0();
    if (camera->unkA0 != 0 && (camera->unkA0 != this || !replace)) {
        return false;
    }
    RwV3d pos;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    RwV3d target;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 0.0f;
    float fov;
    float roll = 0.0f;
    fov = camera->unk70;
    if (last != 0 && last != camera && last->unk34 != 0) {
        Struct_8004CF80* const mode = last->fn_mode();
        if (t >= 0.1f) {
            pos = RwFrameGetLTM(last->unk6C)->pos;
            target = mode->fn_8004D5FC();
            fov = last->unk70;
            roll = mode->fn_8004D77C();
            camera->fn_80024A28(fov);
        }
        mode->fn_vt48();
    } else {
        t = 0.0f;
    }
    if (replace) {
        fn_8010C2F0();
    }
    unk34.fn_add() = camera;
    camera->unkA0 = this;
    if (camera != last && camera->unk34 != 0) {
        if (t >= 0.1f) {
            if (last->unk5C != 0) {
                camera->fn_80023250(last->unk60, last->unk5C);
            }
        }
        camera->fn_mode()->fn_vt44(t, fov, roll, &pos, &target);
    }
    return true;
}

// 0x8010C6DC
// Takes the camera on as the one it draws for, in place of the last one, moving over t
bool Struct_8010BFDC::fn_8010C6DC(Struct_80021F3C* o, float t) {
    if (unk20 < 0) {
        return false;
    }
    if (o == 0) {
        return false;
    }
    Struct_80023FF8* last = fn_8010C1A0();
    if (last == o) {
        return true;
    }
    Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
    if (camera->unkA0 != 0) {
        return false;
    }
    RwV3d pos;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    RwV3d target;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 0.0f;
    float fov;
    float blend = 0.0f;
    float roll = 0.0f;
    fov = camera->unk70;
    if (last != 0) {
        if (last->unk34 != 0) {
            Struct_8004CF80* const mode = last->fn_mode();
            if (t >= 0.1f) {
                pos = RwFrameGetLTM(last->unk6C)->pos;
                target = mode->fn_8004D5FC();
                fov = last->unk70;
                roll = mode->fn_8004D77C();
                camera->fn_80024A28(fov);
                blend = t;
            }
            mode->fn_vt48();
        }
        last->unkA0 = 0;
        unk34.unk4--;
    }
    unk34.fn_add() = camera;
    camera->unkA0 = this;
    if (camera->unk34 != 0) {
        if (t >= 0.1f) {
            if (last->unk5C != 0) {
                camera->fn_80023250(last->unk60, last->unk5C);
            }
        }
        camera->fn_mode()->fn_vt44(blend, fov, roll, &pos, &target);
    }
    return true;
}

// 0x8010C9A0
// Takes the last camera off, going back to the one before it over t
void Struct_8010BFDC::fn_8010C9A0(float t) {
    Struct_80023FF8* top = fn_8010C1A0();
    if (top == 0) {
        return;
    }
    unk34.unk4--;
    Struct_80023FF8* next = fn_8010C1A0();
    if (top != next) {
        top->unkA0 = 0;
        RwV3d pos;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        RwV3d target;
        target.x = 0.0f;
        target.y = 0.0f;
        target.z = 0.0f;
        float fov;
        float roll = 0.0f;
        fov = top->unk70;
        if (top->unk34 != 0) {
            pos = RwFrameGetLTM(top->unk6C)->pos;
            Struct_8004CF80* mode = top->fn_mode();
            target = mode->fn_8004D5FC();
            roll = mode->fn_8004D77C();
            mode->fn_vt48();
        } else {
            t = 0.0f;
        }
        if (next != 0 && next->unk34 != 0) {
            if (t >= 0.1f) {
                if (top->unk5C != 0) {
                    next->fn_80023250(top->unk60, top->unk5C);
                }
                next->fn_80024A28(fov);
            }
            next->fn_mode()->fn_vt44(t, fov, roll, &pos, &target);
        }
    }
}

// 0x8010CC1C
// Fades the viewport to the colour over t (a deeper fade takes over from a shallower one)
void fn_8010CC1C(Struct_8010BFDC* view, float t, const RwRGBAReal* colour, int depth) {
    if (view->unk4 == 0) {
        view->unk4 = new Struct_8010BFDC_Fade;
        view->unk4->unk10 = *colour;
        view->unk4->unk10.alpha = 0.0f;
        view->unk4->unk20 = *colour;
    } else {
        if (view->unk4->unk38 < depth) {
            return;
        }
        // It goes on from where it is now
        view->unk4->fn_colour(&view->unk4->unk10);
        if (view->unk4->unk10.alpha < 0.01f) {
            view->unk4->unk10 = *colour;
            view->unk4->unk10.alpha = 0.0f;
        }
        view->unk4->unk20 = *colour;
    }
    view->unk4->unk38 = depth;
    if (t <= 0.01f) {
        view->unk4->unk30 = 0.011f;
        view->unk4->unk34 = 1.0f;
        return;
    }
    view->unk4->unk30 = 1.0f / t;
    view->unk4->unk34 = 0.0f;
}

// 0x8010CE40
// Whether the fade has finished
bool fn_8010CE40(Struct_8010BFDC* view) {
    return view->unk4 == 0 || view->unk4->unk30 < 0.01f;
}

// 0x8010CE68
// Where p is on the screen (and how far the view window is moved); false if it can't be said
bool fn_8010CE68(const Struct_8010BFDC* d, const Struct_80007C74* p, float* out, float* scale) {
    if (!d->unk100) {
        return false;
    }
    Struct_80007C74* pos = reinterpret_cast<Struct_80007C74*>(out);
    *pos = *p;
    fn_place(pos, &d->unk60);
    if (scale != 0) {
        scale[0] = d->unk50;
        scale[1] = d->unk54;
    }
    return true;
}

// Makes v a unit vector (one with no length is left as zero)
static void fn_normalize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// The way from b to a
static inline Struct_80007C74 fn_difference(const Struct_80007C74& a, const Struct_80007C74& b) {
    Struct_80007C74 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}

// 0x8010CF2C
// The plane through three of the corners of the viewport's view
Struct_8000DCDC fn_8010CF2C(const Struct_8010BFDC* d) {
    Struct_8000DCDC plane;
    Struct_80007C74 b = fn_difference(d->unkA0[0], d->unkA0[5]);
    Struct_80007C74 a = fn_difference(d->unkA0[1], d->unkA0[5]);
    plane.unk0 = fn_cross(a, b);
    fn_normalize(plane.unk0);
    plane.unkC = plane.unk0.x * d->unkA0[5].x + plane.unk0.y * d->unkA0[5].y +
                 plane.unk0.z * d->unkA0[5].z;
    return plane;
}

// A matrix as its words
struct Struct_8010D110_Words {
    /* 0x00 */ unsigned int unk0[16];
};

// Copies a matrix whole
static inline void fn_copyFrameMatrix(RwMatrixTag& out, const RwMatrixTag& m) {
    reinterpret_cast<Struct_8010D110_Words&>(out) = reinterpret_cast<const Struct_8010D110_Words&>(m);
}

// 0x8010D110
// Takes the camera's view for the viewport to draw
void fn_8010D110(Struct_8010BFDC* view, RwCamera* camera) {
    view->unk50 = camera->viewWindow.x;
    view->unk54 = camera->viewWindow.y;
    fn_copyFrameMatrix(reinterpret_cast<RwMatrixTag&>(view->unk60), *RwFrameGetLTM(static_cast<RwFrame*>(camera->object.object.parent)));
    fn_80094788(&view->unk60);
    for (int i = 0; i < 8; i++) {
        view->unkA0[i].x = camera->frustumCorners[i].x;
        view->unkA0[i].y = camera->frustumCorners[i].y;
        view->unkA0[i].z = camera->frustumCorners[i].z;
    }
    view->unk100 = true;
}

// 0x8010D2AC
// Moves the fade on a frame
void Struct_8010BFDC::fn_8010D2AC(float dt) {
    if (!fn_fadeDone()) {
        unk4->unk34 += unk4->unk30 * dt;
        if (unk4->unk34 >= 1.0f) {
            unk4->unk34 = 1.0f;
            unk4->unk30 = 0.0f;
            unk4->fn_8006CA64("FADE");
            if (unk4->unk20.alpha < 0.01f) {
                if (unk4 != 0) {
                    delete unk4;
                    unk4 = 0;
                }
            }
        }
    }
}

// 0x8010D39C
// The fade's colour now (false if there is no fade)
bool fn_8010D39C(Struct_8010BFDC* view, RwRGBAReal* colour) {
    Struct_8010BFDC_Fade* fade = view->unk4;
    if (fade == 0) {
        return false;
    }
    fade->fn_colour(colour);
    return true;
}

// 0x8010D40C
Struct_8010D524::Struct_8010D524(Struct_800633E8* screen) {
    lbl_804E6A20 = this;
    unk2C = screen;
    unk0 = 0;
    unk4 = new Struct_8010BFDC(unk2C, -1);
    unk18 = 0;
    unk1C.fn_setPos(0.0f, 0.0f);
    unk1C.fn_setSize(1.0f, 1.0f);
}

// 0x8010D4A0
Struct_8010D524::~Struct_8010D524() {
    fn_8010D7FC();
    if (unk4 != 0) {
        delete unk4;
        unk4 = 0;
    }
    lbl_804E6A20 = 0;
}

// 0x8010D524
// Moves them on a frame
void Struct_8010D524::fn_8010D524(float dt) {
    if (lbl_804E67C8 != 0) {
        Struct_800489D8* sound = lbl_804E67C8->unk64;
        if (sound != 0) {
            sound->fn_8004A318();
        }
    }
    for (int i = 0; i < (int)unk0; i++) {
        unk8[i]->fn_8010BE7C(dt);
    }
    unk4->fn_8010BE7C(dt);
}

// 0x8010D5BC
// Adds a viewport (0 if there are already 4); the first one added becomes the current one
Struct_8010BFDC* Struct_8010D524::fn_8010D5BC() {
    if (unk0 < 4) {
        Struct_8010BFDC* view = new Struct_8010BFDC(unk2C, unk0);
        unk8[unk0++] = view;
        if (unk0 == 1) {
            unk18 = view;
            view->fn_setActive(true);
            view->fn_setVisible(true);
        }
        return view;
    }
    return 0;
}

// 0x8010D7FC
// Lets go of the viewports
void Struct_8010D524::fn_8010D7FC() {
    for (int i = 0; i < (int)unk0; i++) {
        if (unk8[i] != 0) {
            delete unk8[i];
            unk8[i] = 0;
        }
    }
    unk0 = 0;
    unk18 = 0;
}

// 0x8010D894
// Makes the one at i the whole screen (false if it isn't on)
bool Struct_8010D524::fn_8010D894(int i) {
    if (i < 0 || i >= (int)unk0 || !unk8[i]->unk24_7) {
        return false;
    }
    if (unk18 != 0) {
        unk18->fn_setRect(unk1C.unk0, unk1C.unk4, unk1C.unk8, unk1C.unkC);
    }
    unk18 = unk8[i];
    fn_8010C17C(unk18, &unk1C.unk0, &unk1C.unk4, &unk1C.unk8, &unk1C.unkC);
    unk18->fn_setRect(0.0f, 0.0f, 1.0f, 1.0f);
    for (int j = 0; j < (int)unk0; j++) {
        unk8[j]->fn_setVisible(j == i);
    }
    return true;
}

// 0x8010DE64
// Puts the viewports back where they were, and shows all the ones that are on
void Struct_8010D524::fn_8010DE64() {
    if (unk18 != 0) {
        unk18->fn_setRect(unk1C.unk0, unk1C.unk4, unk1C.unk8, unk1C.unkC);
        for (int j = 0; j < (int)unk0; j++) {
            unk8[j]->fn_setVisible(unk8[j]->fn_active());
        }
        unk18 = 0;
    }
}

// How much of the screen is left after a part t of it
static inline float fn_rest(float t) {
    return 1.0f - t;
}

// 0x8010E20C
// Splits the screen between a first group of viewports and a second one: the first takes split of
// it (across the top if across is set, down the left side if not), and each group is cut up evenly
// between its viewports. false if there aren't that many, or a group has none and doesn't take
// all or none of the screen.
bool Struct_8010D524::fn_8010E20C(bool across, unsigned int first, unsigned int second, float split) {
    unsigned int total = first + second;
    float t = fn_clamp(split, lbl_804E58B8, lbl_804E58BC);
    if (unk0 < total || (first == 0 && t > 0.0f) || (second == 0 && t < 1.0f)) {
        return false;
    }
    unk18 = 0;
    unsigned int i;
    float step;
    if (across) {
        if (first > 1) {
            step = 1.0f / first;
            for (i = 0; i < first; i++) {
                unk8[i]->fn_setRect(i * step, 0.0f, step, t);
            }
        } else if (first != 0) {
            unk8[0]->fn_setRect(0.0f, 0.0f, 1.0f, t);
        }
        if (second > 1) {
            step = 1.0f / second;
            for (i = 0; i < second; i++) {
                unk8[first + i]->fn_setRect(i * step, t, step, fn_rest(t));
            }
        } else if (second != 0) {
            unk8[first]->fn_setRect(0.0f, t, 1.0f, fn_rest(t));
        }
    } else {
        if (first > 1) {
            step = 1.0f / first;
            for (i = 0; i < first; i++) {
                unk8[i]->fn_setRect(0.0f, i * step, t, step);
            }
        } else if (first != 0) {
            unk8[0]->fn_setRect(0.0f, 0.0f, t, 1.0f);
        }
        if (second > 1) {
            step = 1.0f / second;
            for (i = 0; i < second; i++) {
                unk8[first + i]->fn_setRect(t, i * step, fn_rest(t), step);
            }
        } else if (second != 0) {
            unk8[first]->fn_setRect(t, 0.0f, fn_rest(t), 1.0f);
        }
    }
    for (i = 0; i < unk0; i++) {
        bool on = i < total;
        unk8[i]->fn_setActive(on);
        unk8[i]->fn_setVisible(on);
    }
    return true;
}

// 0x8010F608
// Splits the part of the screen that's safe to draw on between n viewports (one above the other
// if across is set); the viewports go all the way across it if offset is set, to the screen's
// edge
bool Struct_8010D524::fn_8010F608(bool across, unsigned int n, bool offset) {
    if (unk0 < n || n == 0) {
        return false;
    }
    // the safe part of the screen is 0.844 by 0.808 of it, in the middle
    const float left = (1.0f - 0.844f) / 2.0f;
    const float top = (1.0f - 0.808f) / 2.0f;
    unk18 = 0;
    unsigned int i;
    if (n == 1) {
        unk8[0]->fn_setRect(left, top, 0.844f, 0.808f);
    } else {
        float step = 1.0f / n;
        if (across) {
            step *= 0.808f;
            for (i = 0; i < n; i++) {
                if (offset) {
                    unk8[i]->fn_setRect(0.0f, i * step + top, 1.0f, step);
                } else {
                    unk8[i]->fn_setRect(left, i * step + top, 0.844f, step);
                }
            }
        } else {
            step *= 0.844f;
            for (i = 0; i < n; i++) {
                if (offset) {
                    unk8[i]->fn_setRect(i * step + left, 0.0f, step, 1.0f);
                } else {
                    unk8[i]->fn_setRect(i * step + left, top, step, 0.808f);
                }
            }
        }
    }
    for (i = 0; i < unk0; i++) {
        bool on = i < n;
        unk8[i]->fn_setActive(on);
        unk8[i]->fn_setVisible(on);
    }
    return true;
}

// Gets the viewport the first parameter picks (the current one, or the sky, if it isn't a number),
// and the parameter after it (false if there is none)
static bool fn_pick(gmThread* a_thread, int* next, bool sky, Struct_8010BFDC*& view) {
    *next = 0;
    if (a_thread->ParamType(0) == GM_INT) {
        view = lbl_804E6A20->fn_get(a_thread->ParamRef((*next)++));
    } else {
        view = sky ? lbl_804E6A20->unk4 : lbl_804E6A20->unk18;
    }
    return view != 0;
}

// The string at parameter i (which is known to be one)
static inline const char* fn_string(gmThread* a_thread, int i) {
    return *((gmStringObject*)GM_OBJECT(a_thread->ParamRef(i)));
}

// The script function's parameter i
static inline gmVariable& fn_param(gmThread* a_thread, int i) {
    return (a_thread->GetBottom() + a_thread->GetIntBase())[i];
}

// The pointer held by parameter i (which is known to be a user object)
static inline void* fn_user(gmThread* a_thread, int i) {
    return ((gmUserObject*)GM_OBJECT(fn_param(a_thread, i).m_value.m_ref))->m_user;
}

// Gets the number at parameter i, which is of the type given (false if it isn't a number)
static inline bool fn_number(gmThread* a_thread, gmType type, int i, float* out) {
    if (type == GM_INT) {
        *out = (float)fn_param(a_thread, i).m_value.m_int;
        return true;
    }
    if (type == GM_FLOAT) {
        *out = fn_param(a_thread, i).m_value.m_float;
        return true;
    }
    return false;
}

// The viewports
static inline Struct_8010D524* fn_views() {
    return lbl_804E6A20;
}

// 0x801102DC
// AddViewport(camera): adds a viewport that draws for the camera (an object or its name), and what
// number it is
int fn_801102DC(gmThread* a_thread) {
    Struct_8010D524* const views = fn_views();
    if (views != 0) {
        Struct_80021F3C* o;
        if (a_thread->ParamType(0) == lbl_804E6800) {
            o = (Struct_80021F3C*)a_thread->ParamUser_NoCheckTypeOrParam(0);
        } else if (a_thread->ParamType(0) == GM_STRING) {
            o = lbl_804E67C8->fn_8005E4E0(fn_string(a_thread, 0));
        } else {
            return GM_EXCEPTION;
        }
        if (o != 0 && (o->unk54 & 8)) {
            Struct_8010BFDC* view = views->fn_8010D5BC();
            if (view != 0) {
                view->fn_8010C3A8(static_cast<Struct_80023FF8*>(o), false, 0.0f);
                a_thread->PushInt(view->unk20);
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x801103E8
// SetSplitLayout(across, split, first, second)
int fn_801103E8(gmThread* a_thread) {
    Struct_8010D524* views = fn_views();
    if (views != 0) {
        int across = a_thread->ParamInt(0, 1);
        float split = a_thread->ParamFloat(1, 0.5f);
        int first = a_thread->ParamInt(2, 1);
        int second = a_thread->ParamInt(3, 1);
        views->fn_8010E20C(across != 0, first, second, split);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8011054C
// SetScreenSafeSplits(across, n, offset)
int fn_8011054C(gmThread* a_thread) {
    Struct_8010D524* views = fn_views();
    if (views != 0) {
        int across = a_thread->ParamInt(0, 1);
        int n = a_thread->ParamInt(1, 1);
        int offset = a_thread->ParamInt(2, 0);
        views->fn_8010F608(across ? true : false, n, offset ? true : false);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80110654
// MaximiseViewport(i)
int fn_80110654(gmThread* a_thread) {
    Struct_8010D524* views = fn_views();
    if (views != 0) {
        int i = a_thread->ParamInt(0, 0);
        views->fn_8010D894(i);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801106CC
// RestoreViewports()
int fn_801106CC(gmThread* a_thread) {
    Struct_8010D524* views = fn_views();
    if (views != 0) {
        views->fn_8010DE64();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80110704
// CameraGet([viewport]): the camera the viewport draws for
int fn_80110704(gmThread* a_thread) {
    int next;
    Struct_8010BFDC* view;
    if (!fn_pick(a_thread, &next, false, view)) {
        return GM_EXCEPTION;
    }
    Struct_80023FF8* camera = view->fn_8010C1A0();
    if (camera != 0) {
        Struct_8004729C* script = camera->unk24;
        a_thread->PushUser(script->fn_8004724C());
    }
    return GM_OK;
}

// 0x8011087C
// CameraPush([viewport], camera, replace, t, reset): makes the camera the one the viewport draws
// for, going over from the last one in t (and putting the last one back where it started)
int fn_8011087C(gmThread* a_thread) {
    int next;
    Struct_8010BFDC* view;
    if (!fn_pick(a_thread, &next, false, view)) {
        return GM_EXCEPTION;
    }
    if (a_thread->GetNumParams() < next + 1) {
        return GM_EXCEPTION;
    }
    if (a_thread->ParamType(next) != lbl_804E6800) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ParamUser_NoCheckTypeOrParam(next);
    int replace = a_thread->ParamInt(next + 1, 0);
    float t = a_thread->ParamFloat(next + 2, 0.0f);
    int reset = a_thread->ParamInt(next + 3, 0);
    if (o != 0 && (o->unk54 & 8)) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
        Struct_80023FF8* last = view->fn_8010C1A0();
        if (view->fn_8010C3A8(camera, replace != 0, t)) {
            if (replace != 0 && reset != 0 && last != 0) {
                last->fn_80024E94();
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x80110B0C
// CameraPushSafe([viewport], name, replace, t, reset): the same, for the camera called name (put
// back where it started first)
int fn_80110B0C(gmThread* a_thread) {
    int next;
    Struct_8010BFDC* view;
    if (!fn_pick(a_thread, &next, false, view)) {
        return GM_EXCEPTION;
    }
    if (a_thread->ParamType(next) != GM_STRING) {
        return GM_EXCEPTION;
    }
    const char* name = fn_string(a_thread, next);
    int replace = a_thread->ParamInt(next + 1, 0);
    float t = a_thread->ParamFloat(next + 2, 0.0f);
    int reset = a_thread->ParamInt(next + 3, 0);
    Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(name);
    if (o != 0 && (o->unk54 & 8)) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
        Struct_80023FF8* last = view->fn_8010C1A0();
        camera->fn_80024E94();
        if (view->fn_8010C3A8(camera, replace != 0, t)) {
            if (replace != 0 && reset != 0 && last != 0) {
                last->fn_80024E94();
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x80110DA4
// CameraPop([viewport], t): goes back to the camera before the last one over t
int fn_80110DA4(gmThread* a_thread) {
    int next;
    Struct_8010BFDC* view;
    if (!fn_pick(a_thread, &next, false, view)) {
        return GM_EXCEPTION;
    }
    view->fn_8010C9A0(a_thread->ParamFloat(next, 0.0f));
    return GM_OK;
}

// 0x80110EB4
// ResetCameraStack([viewport]): lets go of all the cameras
int fn_80110EB4(gmThread* a_thread) {
    int next;
    Struct_8010BFDC* view;
    if (!fn_pick(a_thread, &next, false, view)) {
        return GM_EXCEPTION;
    }
    view->fn_8010C2F0();
    return GM_OK;
}

// 0x80110FF0
// FadeIn([viewport], t): fades what the viewport has faded to away over t, and the fade (which
// scripts can wait on)
int fn_80110FF0(gmThread* a_thread) {
    int next;
    Struct_8010BFDC* view;
    if (!fn_pick(a_thread, &next, true, view)) {
        return GM_EXCEPTION;
    }
    float t = a_thread->ParamFloat(next, 0.0f);
    fn_80111494(view, 0, t);
    Struct_8006C9A0* fade = view->unk4;
    a_thread->PushUser(fade != 0 ? fade->fn_8006CA14() : 0);
    return GM_OK;
}

// Sets a colour
static inline void fn_setColour(RwRGBAReal* c, float r, float g, float b, float a) {
    c->red = r;
    c->green = g;
    c->blue = b;
    c->alpha = a;
}

// 0x80111174
// FadeOut([viewport], t, colour, alpha): fades the viewport to the colour (a vector of 0 to 255s,
// and the alpha out of 255) over t, and the fade (which scripts can wait on)
int fn_80111174(gmThread* a_thread) {
    int next;
    Struct_8010BFDC* view;
    if (!fn_pick(a_thread, &next, true, view)) {
        return GM_EXCEPTION;
    }
    float t = a_thread->ParamFloat(next, 0.0f);
    RwRGBAReal colour;
    colour.red = 0.0f;
    colour.green = 0.0f;
    colour.blue = 0.0f;
    colour.alpha = 1.0f;
    if (a_thread->GetNumParams() > next + 1) {
        if ((a_thread->GetBottom() + a_thread->GetIntBase())[next + 1].m_type != GM_VECTOR3) {
            return GM_EXCEPTION;
        }
        Struct_80007C74* rgb = (Struct_80007C74*)fn_user(a_thread, next + 1);
        fn_setColour(&colour, 1.0f / 255.0f * rgb->x, 1.0f / 255.0f * rgb->y, 1.0f / 255.0f * rgb->z, 1.0f);
    }
    if (a_thread->GetNumParams() > next + 2) {
        float alpha = 255.0f;
        gmType type = (a_thread->GetBottom() + a_thread->GetIntBase())[next + 2].m_type;
        if (fn_number(a_thread, type, next + 2, &alpha)) {
            colour.alpha = alpha * (1.0f / 255.0f);
        }
    }
    fn_8010CC1C(view, t, &colour, 0);
    Struct_8006C9A0* fade = view->unk4;
    a_thread->PushUser(fade != 0 ? fade->fn_8006CA14() : 0);
    return GM_OK;
}

// The script functions of the viewports (as ViewportManager's) and of the cameras and fades
gmFunctionEntry lbl_8039BBD0[] = {
    {"AddViewport", fn_801102DC},
    {"SetSplitLayout", fn_801103E8},
    {"SetScreenSafeSplits", fn_8011054C},
    {"MaximiseViewport", fn_80110654},
    {"RestoreViewports", fn_801106CC},
};

gmFunctionEntry lbl_8039BBF8[] = {
    {"CameraGet", fn_80110704},
    {"CameraPush", fn_8011087C},
    {"CameraPushSafe", fn_80110B0C},
    {"CameraPop", fn_80110DA4},
    {"ResetCameraStack", fn_80110EB4},
    {"FadeIn", fn_80110FF0},
    {"FadeOut", fn_80111174},
};

// 0x80111438
// Adds the script functions of the viewports and the cameras
void fn_80111438(gmMachine* a_machine) {
    a_machine->RegisterLibrary(lbl_8039BBF8, sizeof(lbl_8039BBF8) / sizeof(lbl_8039BBF8[0]), NULL);
    a_machine->RegisterLibrary(lbl_8039BBD0, sizeof(lbl_8039BBD0) / sizeof(lbl_8039BBD0[0]), "ViewportManager");
}

// 0x80111494
// Starts the fade in over the viewport: it goes from the colour it has now to none
void fn_80111494(Struct_8010BFDC* view, int depth, float t) {
    RwRGBAReal colour;
    colour.red = 0.0f;
    colour.green = 0.0f;
    colour.blue = 0.0f;
    colour.alpha = 0.0f;
    if (fn_8010D39C(view, &colour)) {
        colour.alpha = 0.0f;
    }
    fn_8010CC1C(view, t, &colour, depth);
}
