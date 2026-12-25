// The file name is made up (the original's isn't known).
// The mini map part: a camera looking down on a part of the world, a picture of it on the HUD, and
// widgets showing where objects are on it, turned or cut off at its edge and drawn back to front.
// Then the scripts' functions for it. The names are made up.
// NON-MATCHING: 7 functions
#include "game/ui/unk_802AE2AC.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/util/unk_8019B028.h"
#include "game/ui/unk_801E1008.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/ui/unk_801F65A4.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/math/unk_80093884.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

// The HUD's view: where it is, its size and its aspect ratio
struct Struct_802AE5AC {
    // NON-MATCHING: first draft
    Struct_802AE5AC() {
        unk0.unk4 = 0.0f;
        unk0.unk0 = 0.0f;
        unk8 = 0.0f;
        unkC = 0.0f;
        unk10 = 0.0f;
    }

    /* 0x00 */ Struct_801F_Size unk0;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
};

inline Struct_80007C74::Struct_80007C74() {}

template <class T>
T* fn_802B05AC(T* p);
static Struct_801E1A2C* fn_802AF96C();
static int fn_802AE870(const void* a, const void* b);

#pragma explicit_zero_data on
float lbl_804E62E0 = 0.0f;  // the default sorting weight
#pragma explicit_zero_data off

// The widget that draws the map to a texture
static const char lbl_80391218[] = "MiniMapBackingTexture";

// The heading from (x0, y0) to (x, y)
static inline float fn_heading(float x, float y, float x0, float y0)
{
    // NON-MATCHING: first draft
    return fn_8018D284(x - x0, y - y0);
}

// 0x802AE2AC
Struct_802AE2AC::Struct_802AE2AC()
    : Struct_8002CE84(0, 4, 0), unkF0(0.0f), unkF4(0.0f), unkF8(1.0f), unkFC(true), unk120(0x80),
      unk154(0)
{
}

// 0x802AE3B8
Struct_802AE2AC::~Struct_802AE2AC()
{
}

// 0x802AE46C
Struct_802AE2AC* fn_802AE46C(Struct_80021F3C* o, Struct_802AE46C_Data* data)
{
    Struct_802AE2AC* m = (Struct_802AE2AC*)fn_800959F4(sizeof(Struct_802AE2AC), 0);
    fn_802B05AC(m);
    m->fn_vt10(o);
    m->unk28 = data->unk78;
    fn_802B04A4(lbl_804E6770);
    return m;
}

// 0x802AE568
void Struct_802AE2AC::fn_vt0C()
{
    this->~Struct_802AE2AC();
    fn_80095A24(this);
}

// 0x802AE5AC
void Struct_802AE2AC::fn_vt2C(float dt)
{
    // NON-MATCHING: first draft
    if (!unkFC) {
        return;
    }
    fn_802AED8C();
    fn_802AF318();
    Struct_801F65A4* hud = fn_801F66E8();
    Struct_802AE5AC view;
    hud->fn_vt7C(&view.unk0);
    view.unk8 = hud->fn_vt8C();
    view.unkC = hud->fn_vt88();
    view.unk10 = view.unk8 / view.unkC;
    fn_802AE700();
    for (Table::Iterator it(&unk120); it.unk4 != 0; it.fn_next()) {
        fn_802AE89C(&view.unk0.unk0, &it.unk4->unk10);
    }
}

// 0x802AE700
void Struct_802AE2AC::fn_802AE700()
{
    // NON-MATCHING: first draft
    if (unk12C.unk4 == 0) {
        return;
    }
    bool useAxis = unk100.unkC && unk110.unkC;
    for (unsigned int i = 0; i < unk12C.unk4; i++) {
        Struct_802AE2AC_Item* item = unk12C.unk0[i];
        Struct_80021F3C* o = fn_getObject(item->unk20);
        if (useAxis) {
            const RwV3d& pos = o->unk6C->unk10.unk30;
            item->unk28 = (pos.x - unk100.unk0.x) * unk110.unk0.x +
                          (pos.y - unk100.unk0.y) * unk110.unk0.y +
                          (pos.z - unk100.unk0.z) * unk110.unk0.z;
        } else {
            item->unk28 = static_cast<Struct_8004729C*>(o->unk24)->fn_8004766C("m_miniMapWeight",
                                                                                lbl_804E62E0);
        }
    }
    qsort(unk12C.unk0, unk12C.unk4, sizeof(Struct_802AE2AC_Item*), fn_802AE870);
    for (unsigned int i = 0; i < unk13C.unk4; i++) {
        Struct_801F4F98* w = unk13C.unk0[i];
        Struct_802AE2AC_Item* item = unk12C.unk0[i];
        if (item->unk24 != w) {
            item->unk24 = w;
        }
    }
}

// 0x802AE870
// Sorts items by their place in the drawing order, the highest first
static int fn_802AE870(const void* a, const void* b)
{
    Struct_802AE2AC_Item* itemA = *(Struct_802AE2AC_Item* const*)a;
    Struct_802AE2AC_Item* itemB = *(Struct_802AE2AC_Item* const*)b;
    if (itemA->unk28 > itemB->unk28) {
        return -1;
    }
    return itemA->unk28 < itemB->unk28;
}

// Cuts a picture (its middle, size and texture coordinates) off at the edges of the map
// (stretching it to them if fill is set)
// NON-MATCHING: first draft
static inline void fn_clip(Struct_802AE2AC* map, const Struct_802AE2AC_Params& p,
                           Struct_801F_Size* center, Struct_801F_Size* size,
                           Struct_802AE2AC_UV* uv, bool fill)
{
    float halfW = 0.5f * p.unk38;
    map->fn_802AEC34(p.unk30 - halfW, p.unk30 + halfW, &center->unk0, &size->unk0, &uv->unk0,
                     &uv->unk8, fill);
    float halfH = 0.5f * p.unk3C;
    map->fn_802AEC34(p.unk34 - halfH, p.unk34 + halfH, &center->unk4, &size->unk4, &uv->unk4,
                     &uv->unkC, fill);
}

// 0x802AE89C
void Struct_802AE2AC::fn_802AE89C(const float* screen, const Struct_802AE2AC_Item* item)
{
    // NON-MATCHING: first draft
    Struct_801F4F98* w = item->unk24;
    Struct_80021F3C* o = fn_getObject(item->unk20);
    if (o == 0) {
        w->fn_vt28(false);
        return;
    }
    Struct_8002CF54* tree = o->fn_80022E30();
    Struct_80007C74 pos;
    if (tree->fn_parent() != 0) {
        const RwV3d& p = RwFrameGetLTM(o->unk6C)->unk30;
        pos.x = p.x;
        pos.y = p.y;
        pos.z = p.z;
    } else {
        const RwV3d& p = o->unk6C->unk10.unk30;
        pos.x = p.x;
        pos.y = p.y;
        pos.z = p.z;
    }
    Struct_801F_Size at = fn_802AECE4(pos);
    float h0 = screen[4] * (item->unk0.unk4 / screen[1]);
    bool turns = item->unk2C;
    float w0 = item->unk0.unk0 / screen[0];
    float u0 = item->unk10.unk0;
    float v0 = item->unk10.unk4;
    float u1 = item->unk10.unk8;
    float v1 = item->unk10.unkC;
    Struct_801F_Size center;
    center.unk0 = at.unk0;
    center.unk4 = at.unk4;
    Struct_801F_Size size;
    size.unk0 = w0;
    size.unk4 = h0;
    Struct_802AE2AC_UV uv(u0, v0, u1, v1);
    bool visible = true;
    if (!turns) {
        if (item->unk2D) {
            fn_clip(this, unk28, &center, &size, &uv, false);
            visible = size.unk0 > 0.0f && size.unk4 > 0.0f;
        }
    } else {
        Struct_80007C74 dir = o->unk6C->unk10.unk20;
        fn_8019BD48((const RwMatrix*)&unkB0, &dir);
        if (!(dir.x == 0.0f && dir.y == 0.0f)) {
            float angle = fn_heading(dir.x, dir.y, 0.0f, 0.0f);
            w->fn_801E9090(1.5707964f - angle, 0.0f, 3);
        }
        if (center.unk0 + 0.5f * size.unk0 < unk28.unk30 - 0.5f * unk28.unk38 ||
            center.unk0 - 0.5f * size.unk0 > unk28.unk30 + 0.5f * unk28.unk38 ||
            center.unk4 + 0.5f * size.unk4 < unk28.unk34 - 0.5f * unk28.unk3C ||
            center.unk4 - 0.5f * size.unk4 > unk28.unk34 + 0.5f * unk28.unk3C) {
            visible = false;
        }
    }
    if (visible) {
        w->fn_vt28(true);
        w->fn_801F5DC8(uv.unk0, uv.unk4, uv.unk8, uv.unkC, 0.0f, 3);
        w->fn_801E8F3C(center.unk0, center.unk4, 0.0f, 3);
        w->fn_vt24(&size);
    } else {
        w->fn_vt28(false);
    }
}

// 0x802AEC34
void Struct_802AE2AC::fn_802AEC34(float lo, float hi, float* center, float* size, float* t0,
                                  float* t1, bool force)
{
    float half = 0.5f * *size;
    float a = *center - half;
    float b = *center + half;
    if (force || a < lo) {
        float d = lo - a;
        float t = d / *size;
        *t0 += t * (*t1 - *t0);
        *size -= d;
        *center = 0.5f * *size + lo;
    }
    if (force || b > hi) {
        float d = b - hi;
        float t = d / *size;
        *t1 -= t * (*t1 - *t0);
        *size -= d;
        *center = hi - 0.5f * *size;
    }
}

// 0x802AECE4
Struct_801F_Size Struct_802AE2AC::fn_802AECE4(const Struct_80007C74& pos)
{
    Struct_801F_Size at;
    at.unk0 = unk28.unk38 * ((unkB0.unk30.x + (pos.z * unkB0.unk20.x +
                                               (pos.x * unkB0.unk0.x + pos.y * unkB0.unk10.x))) /
                             unkF0) +
              unk28.unk30;
    at.unk4 = -(unk28.unk3C * ((unkB0.unk30.y + (pos.z * unkB0.unk20.y +
                                                 (pos.x * unkB0.unk0.y + pos.y * unkB0.unk10.y))) /
                               unkF4) -
                unk28.unk34);
    return at;
}

// 0x802AED64
bool Struct_802AE2AC::fn_vt14()
{
    fn_802AF5C8();
    return true;
}

// 0x802AED88
void Struct_802AE2AC::fn_vt18()
{
}

// 0x802AED8C
void Struct_802AE2AC::fn_802AED8C()
{
    // NON-MATCHING: first draft
    Struct_80007C74 center = (unk28.unk0 + unk28.unkC) * 0.5f;
    Struct_80007C74 normal = unk28.unk24;
    fn_normalize(normal);
    Struct_80007C74 up = unk28.unk18;
    fn_normalize(up);
    Struct_80021F3C* o = fn_getObject(unk150);
    if (o != 0) {
        Struct_8000DCDC plane(normal, unk28.unk0);
        Struct_80007C74 pos = RwFrameGetLTM(o->unk6C)->unk30;
        float t = -plane.fn_distance(pos);
        center.x = pos.x + normal.x * t;
        center.y = pos.y + normal.y * t;
        center.z = pos.z + normal.z * t;
    }
    Struct_80007C74 eye = center + normal;
    Struct_80007C74 side = fn_cross(normal, up);
    const Struct_80007C74& extent = unk28.unkC - unk28.unk0;
    unkF0 = fabsf(fn_dot(side, extent));
    unkF4 = fabsf(fn_dot(up, extent));
    fn_80094480((RwMatrix*)&unk70, &eye, &center, &up, 2, 4);
    float zoom = unkF8;
    unk70.unk0.x *= zoom;
    unk70.unk0.y *= zoom;
    unk70.unk0.z *= zoom;
    unk70.unk10.x *= zoom;
    unk70.unk10.y *= zoom;
    unk70.unk10.z *= zoom;
    unk70.unk20.x *= zoom;
    unk70.unk20.y *= zoom;
    unk70.unk20.z *= zoom;
    static_cast<Struct_80007BC8&>(unkB0) = unk70;
    fn_80094788(&unkB0);
}

// 0x802AF318
void Struct_802AE2AC::fn_802AF318()
{
    // NON-MATCHING: first draft
    Struct_80007C74 mid = (unk28.unk0 + unk28.unkC) * 0.5f;
    Struct_801F_Size center = fn_802AECE4(mid);
    Struct_801F_Size size(unk28.unk38 * unkF8, unk28.unk3C * unkF8);
    Struct_802AE2AC_UV uv(0.0f, 0.0f, 1.0f, 1.0f);
    fn_clip(this, unk28, &center, &size, &uv, true);
    if (size.unk0 > 0.0f && size.unk4 > 0.0f) {
        unk154->fn_vt28(true);
        unk154->fn_801F5DC8(uv.unk0, uv.unk4, uv.unk8, uv.unkC, 0.0f, 3);
        unk154->fn_801E8F3C(center.unk0, center.unk4, 0.0f, 3);
        unk154->fn_vt24(&size);
    } else {
        unk154->fn_vt28(false);
    }
}

// 0x802AF5C8
void Struct_802AE2AC::fn_802AF5C8()
{
    fn_802AED8C();
    fn_802AF85C();
}

// 0x802AF5FC
void Struct_802AE2AC::fn_802AF5FC(const Struct_80021F3C* o, const Struct_8009A2A8& texture, float width,
                                  float height, bool turns, const Struct_802AE2AC_UV& uv,
                                  bool clip)
{
    Struct_802AE2AC_Item item;
    item.unk20 = o->unk58;
    item.unk10 = uv;
    item.unk0.unk0 = width;
    item.unk0.unk4 = height;
    item.unk24 = fn_802AF7BC(texture);
    item.unk2C = turns;
    item.unk2D = clip;
    unk120.fn_802B0700(o->unk58.unk0, item);
    if (strcmp(texture.unk0, unk14C.unk0) == 0) {
        Struct_802AE2AC_Item* p = unk120.fn_802B06A4(o->unk58.unk0);
        unk12C.fn_80009A94(p);
        unk13C.fn_insert(0, p->unk24);
    }
}

// 0x802AF7BC
Struct_801F4F98* Struct_802AE2AC::fn_802AF7BC(const Struct_8009A2A8& texture)
{
    Struct_801E1A2C* screen = fn_802AF96C();
    Struct_801F4F98* w = static_cast<Struct_801F4F98*>(screen->fn_801E155C("", 1, -1));
    w->fn_801F5CB0(texture);
    w->unk68 = 4;
    w->unk9C = 2;
    w->unk6E = false;
    return w;
}

// 0x802AF85C
void Struct_802AE2AC::fn_802AF85C()
{
    Struct_801E1A2C* screen = fn_802AF96C();
    unk154 = static_cast<Struct_801F4F98*>(screen->fn_801E155C(lbl_80391218, 1, -1));
    unk154->fn_801F5CB0(unk28.unk40);
    Struct_801F_Size size;
    float height = unk28.unk3C;
    float width = unk28.unk38;
    size.unk0 = width;
    size.unk4 = height;
    unk154->fn_vt24(&size);
    unk154->fn_801E8F3C(unk28.unk30, unk28.unk34, 0.0f, 3);
    unk154->unk68 = 4;
    unk154->unk9C = 2;
    unk154->unk6E = false;
    unk154->fn_vt28(false);
}

// 0x802AF96C
// The HUD's screen
static Struct_801E1A2C* fn_802AF96C()
{
    Struct_801F65A4* hud = fn_801F66E8();
    return hud->fn_vt6C(hud->fn_801E82D4());
}

// The mini map of the script's object (0 if it isn't one)
static inline Struct_802AE2AC* fn_thisMap(gmThread* a_thread)
{
    Struct_80021F3C* self = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (self == 0 || self->fn_vt44() != 0x8Cu) {
        return 0;
    }
    return static_cast<Struct_802AE2AC*>(self->unk34);
}

// A parameter as a float, whether it's a float or an int
static inline float fn_paramNumber(gmThread* a_thread, int i)
{
    if (a_thread->ParamType(i) == GM_INT) {
        return (float)a_thread->Param(i).m_value.m_int;
    }
    return a_thread->Param(i).m_value.m_float;
}

// 0x802AF9D4
// MiniMapSetSortingTexture(texture [, origin, direction])
static int fn_802AF9D4(gmThread* a_thread)
{
    Struct_802AE2AC* m = fn_thisMap(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(texture, 0);
    m->unk14C = texture;
    if (a_thread->GetNumParams() > 2) {
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, origin, 1);
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, dir, 2);
        m->unk100.unk0.x = origin->x;
        m->unk100.unk0.y = origin->y;
        m->unk100.unk0.z = origin->z;
        m->unk100.unkC = true;
        m->unk110.unk0.x = dir->x;
        m->unk110.unk0.y = dir->y;
        m->unk110.unk0.z = dir->z;
        m->unk110.unkC = true;
    }
    return GM_OK;
}

// 0x802AFB40
// RegisterMiniMapItem(object, texture, width, height [, turns, u0, v0, u1, v1, clip])
static int fn_802AFB40(gmThread* a_thread)
{
    Struct_802AE2AC* m = fn_thisMap(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(4);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    GM_CHECK_STRING_PARAM(texture, 1);
    float width = fn_paramNumber(a_thread, 2);
    float height = fn_paramNumber(a_thread, 3);
    bool turns = false;
    if (a_thread->GetNumParams() > 4) {
        GM_CHECK_INT_PARAM(v, 4);
        turns = v != 0;
    }
    Struct_802AE2AC_UV uv(0.0f, 0.0f, 1.0f, 1.0f);
    if (a_thread->GetNumParams() > 5) {
        uv.unk0 = fn_paramNumber(a_thread, 5);
    }
    if (a_thread->GetNumParams() > 6) {
        uv.unk4 = fn_paramNumber(a_thread, 6);
    }
    if (a_thread->GetNumParams() > 7) {
        uv.unk8 = fn_paramNumber(a_thread, 7);
    }
    if (a_thread->GetNumParams() > 8) {
        uv.unkC = fn_paramNumber(a_thread, 8);
    }
    bool clip = true;
    if (a_thread->GetNumParams() > 9) {
        GM_CHECK_INT_PARAM(v, 9);
        clip = v != 0;
    }
    m->fn_802AF5FC(o, texture, width, height, turns, uv, clip);
    return GM_OK;
}

// 0x802AFEFC
// ModifyMiniMapItemUVCoords(object, u0, v0, u1, v1)
static int fn_802AFEFC(gmThread* a_thread)
{
    Struct_802AE2AC* m = fn_thisMap(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(5);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
    float u0 = fn_paramNumber(a_thread, 1);
    float v0 = fn_paramNumber(a_thread, 2);
    float u1 = fn_paramNumber(a_thread, 3);
    float v1 = fn_paramNumber(a_thread, 4);
    if (!m->fn_setUV(o, u0, v0, u1, v1)) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x802B012C
// MiniMapTrackObject([object])
static int fn_802B012C(gmThread* a_thread)
{
    Struct_802AE2AC* m = fn_thisMap(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, o, 0);
        m->unk150 = o->unk58;
    } else {
        m->unk150.unk0 = 0;
    }
    return GM_OK;
}

// 0x802B020C
// MiniMapSetZoomFactor(zoom)
static int fn_802B020C(gmThread* a_thread)
{
    Struct_802AE2AC* m = fn_thisMap(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(zoom, 0);
    m->unkF8 = zoom;
    return GM_OK;
}

// 0x802B0300
// MiniMapSetVisible(visible)
static int fn_802B0300(gmThread* a_thread)
{
    // NON-MATCHING: first draft
    Struct_802AE2AC* m = fn_thisMap(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(v, 0);
    bool visible = v != 0;
    if (m->unkFC != visible) {
        m->unkFC = visible;
        if (!m->unkFC) {
            m->unk154->fn_vt28(false);
            for (Struct_802AE2AC::Table::Iterator it(&m->unk120); it.unk4 != 0; it.fn_next()) {
                it.unk4->unk10.unk24->fn_vt28(false);
            }
        }
    }
    return GM_OK;
}

static gmFunctionEntry lbl_803A1D88[] = {
    {"MiniMapSetSortingTexture", fn_802AF9D4},
    {"RegisterMiniMapItem", fn_802AFB40},
    {"ModifyMiniMapItemUVCoords", fn_802AFEFC},
    {"MiniMapTrackObject", fn_802B012C},
    {"MiniMapSetZoomFactor", fn_802B020C},
    {"MiniMapSetVisible", fn_802B0300},
};

// 0x802B04A4
void fn_802B04A4(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A1D88, 6);
}

// 0x802B05AC
// Constructs a T at p
template <class T>
T* fn_802B05AC(T* p)
{
    return new (p) T;
}

// 0x802B05DC
template <class K, class V>
Struct_802B05DC<K, V>::Struct_802B05DC(unsigned int size)
{
    unk8 = size;
    unk0 = new Node*[size];
    int i = unk8;
    while (i-- != 0) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x802B064C
template <class K, class V>
Struct_802B05DC<K, V>::~Struct_802B05DC()
{
    fn_802B0860();
    delete[] unk0;
}

// 0x802B06A4
template <class K, class V>
V* Struct_802B05DC<K, V>::fn_802B06A4(const K& key)
{
    Node** p = &unk0[(unk8 - 1) & key];
    Node* cur;
    while ((cur = *p) != 0) {
        int d = cur->unk0 - key;
        if (d == 0) {
            return &cur->unk10;
        }
        if (d > 0) {
            return 0;
        }
        p = &cur->unk40;
    }
    return 0;
}

// 0x802B0700
template <class K, class V>
bool Struct_802B05DC<K, V>::fn_802B0700(const K& key, const V& value)
{
    // NON-MATCHING: first draft
    Node** p = &unk0[(unk8 - 1) & key];
    Node* cur;
    while ((cur = *p) != 0) {
        int d = key - cur->unk0;
        if (d == 0) {
            return false;
        }
        if (d < 0) {
            break;
        }
        p = &cur->unk40;
    }
    Node* n = new (fn_800959F4(sizeof(Node), 0)) Node;
    n->unk40 = *p;
    n->unk0 = key;
    n->unk10 = value;
    *p = n;
    unk4++;
    return true;
}

// 0x802B0860
template <class K, class V>
void Struct_802B05DC<K, V>::fn_802B0860()
{
    int i = unk8;
    while (i-- != 0) {
        Node* n = unk0[i];
        while (n != 0) {
            Node* next = n->unk40;
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}
