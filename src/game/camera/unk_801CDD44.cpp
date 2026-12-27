// The file name is made up (the original's isn't known).
// The end of the inflating character's file (unk_801C0A78.cpp: two script functions, their
// registration, two of its virtual functions and its script callbacks), and the start of the next:
// the camera mode that frames the objects the camera tracks. The names are made up.

#include "game/minigames/goolagoon/inflatablepants/unk_801C0A78.h"
#include "game/camera/unk_801CDD44.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/camera/unk_8004EB88.h"
#include "engine/math/unk_80007C74.h"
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

inline Struct_80007C74::Struct_80007C74() {}

float lbl_804E5D60 = 1.0f;
float lbl_804E5D64 = 1.0f;
float lbl_804E5D68 = 1.0f;

bool fn_800969D4(const Struct_8000DCDC* a, const Struct_8000DCDC* b, Struct_80007C74* point,
                 Struct_80007C74* dir, float eps);

// The way the camera looks
static inline Struct_80007C74 fn_at(const Struct_80023FF8* camera) {
    return camera->unk6C->unk10.at;
}

// 0x801CDD44
// Makes the camera mode from its data
Struct_8004CF80* fn_801CDD44(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_801CDF34* mode = new (fn_800959F4(sizeof(Struct_801CDF34), 0)) Struct_801CDF34;
    mode->fn_vt10(camera);
    Struct_80007C74 at = fn_at(camera);
    Struct_8000DCDC plane;
    plane.unkC = fn_dot(at, mode->unk44);
    plane.unk0 = at;
    mode->fn_801CDF34(&plane);
    if (data != 0) {
        Struct_801CDD44_Data* d = reinterpret_cast<Struct_801CDD44_Data*>(data);
        mode->unk74 = d->unk4;
        mode->unk78 = d->unk8;
        mode->unk7C = d->unkC;
        mode->unk80 = d->unk10;
        mode->unk84.x = d->unk14;
        mode->unk84.y = d->unk18;
        mode->unk84.z = d->unk1C;
        mode->unk90 = d->unk20;
        mode->unk94 = d->unk24;
        mode->unk98 = d->unk28;
        if (d->unk2C) {
            mode->fn_setHeights(d->unk30, d->unk34);
        }
    }
    return mode;
}

static inline void fn_setRow(RwV3d& row, const Struct_80007C74& v) {
    row.x = v.x;
    row.y = v.y;
    row.z = v.z;
}

// The cross product of a and b
static inline Struct_80007C74 fn_crossOf(const Struct_80007C74& a, const Struct_80007C74& b) {
    Struct_80007C74 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    return r;
}

// 0x801CDF34
void Struct_801CDF34::fn_801CDF34(const Struct_8000DCDC* plane) {
    unk9C = *plane;
    Struct_80007C74 right = fn_crossOf(unk9C.unk0, Struct_80007C74(0.0f, 1.0f, 0.0f));
    fn_normalize(right);
    Struct_80007C74 up = fn_crossOf(right, unk9C.unk0);
    fn_normalize(up);
    fn_setRow(unkD0.right, right);
    fn_setRow(unkD0.up, up);
    fn_setRow(unkD0.at, unk9C.unk0);
}

// Moves the four planes out until p is behind them
static inline void fn_expand(Struct_8000DCDC* planes, const Struct_80007C74& p) {
    for (int i = 0; i < 4; i++) {
        float d = fn_dot(planes[i].unk0, p);
        if (d < planes[i].unkC) {
            planes[i].unkC = d;
        }
    }
}

static inline float fn_min(float a, float b) {
    return a < b ? a : b;
}

// The nearer of the distances a and b
static inline float fn_nearer(float a, float b) {
    return b < a ? b : a;
}

// x, kept from min to max
static inline float fn_limit(float max, float x, float min) {
    return x < min ? min : (x > max ? max : x);
}

// Where the object is
static inline Struct_80007C74 fn_worldPosition(const Struct_80021F3C* o) {
    return RwFrameGetLTM(o->unk6C)->pos;
}

// v turned by m
static inline void fn_turn(Struct_80007C74& out, const Struct_80007C74& v, const RwMatrixTag& m) {
    out.x = v.x * m.right.x + v.y * m.up.x + v.z * m.at.x;
    out.y = v.x * m.right.y + v.y * m.up.y + v.z * m.at.y;
    out.z = v.x * m.right.z + v.y * m.up.z + v.z * m.at.z;
}

// a moved s along dir
static inline void fn_along(Struct_80007C74& out, const Struct_80007C74& a,
                            const Struct_80007C74& dir, float s) {
    out.x = dir.x * s + a.x;
    out.y = dir.y * s + a.y;
    out.z = dir.z * s + a.z;
}

// Moves v by s along dir
static inline void fn_push(Struct_80007C74& v, const Struct_80007C74& dir, float s) {
    v.x += dir.x * s;
    v.y += dir.y * s;
    v.z += dir.z * s;
}

// The point t of the way from a to b
static inline void fn_blend(Struct_80007C74& out, const Struct_80007C74& a,
                            const Struct_80007C74& b, float t) {
    out.x = t * (b.x - a.x) + a.x;
    out.y = t * (b.y - a.y) + a.y;
    out.z = t * (b.z - a.z) + a.z;
}

// 0x801CE200
// Puts the camera where every tracked object is in view
void Struct_801CDF34::fn_vt2C(float dt) {
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(Struct_80023F8C::unk4);
    if (!camera->fn_800258BC() || camera->unkAC.unk4 == 0) {
        return;
    }
    Struct_80007C74 last = camera->unk6C->unk10.pos;
    Struct_80007C74 p = fn_worldPosition(fn_80052200(camera, 0));
    p.y = fn_clamp(p.y, unk110, unk114);
    float minD;
    float maxD;
    minD = maxD = fn_dot(unk9C.unk0, p);
    int count = camera->unkAC.unk4;
    Struct_80007C74 eye;
    if (count > 1) {
        Struct_80007C74 fwd;
        Struct_80007C74 up;
        Struct_80007C74 right;
        right = unkD0.right;
        up = unkD0.up;
        fwd = unkD0.at;
        Struct_80093398 view;
        view.fn_80091A7C(camera->unk70 * unk74, camera->unk74 * unk78, 1.0f, 10.0f, &p, &fwd,
                         &right, &up);
        Struct_8000DCDC* planes = view.unk4;
        for (int i = 0; i < count; i++) {
            Struct_80021F3C* o = fn_80052200(camera, i);
            p = fn_worldPosition(o);
            p.y = fn_clamp(p.y, unk110, unk114);
            if (i > 0) {
                float d = fn_dot(fwd, p);
                if (d < minD) {
                    minD = d;
                }
                if (d > maxD) {
                    maxD = d;
                }
                fn_expand(&planes[2], p);
            }
            if (o->unk2C != 0) {
                p.y = fn_clamp(p.y + o->unk2C->unk14->unk3C.y, unk110, unk114);
                fn_expand(&planes[2], p);
            }
        }
        Struct_80007C74 height;
        Struct_80007C74 across;
        Struct_80007C74 dir;
        fn_800969D4(&planes[4], &planes[5], &height, &dir, 1e-6f);
        fn_800969D4(&planes[2], &planes[3], &across, &dir, 1e-6f);
        float x = fn_dot(right, across);
        float y = fn_dot(up, height);
        float z = fn_limit(minD - unk7C, fn_nearer(fn_dot(fwd, across), fn_dot(fwd, height)),
                           minD - unk80);
        x += unk84.x;
        y += unk84.y;
        fn_turn(eye, Struct_80007C74(x, y, z + unk84.z), unkD0);
    } else {
        Struct_80007C74 offset;
        fn_turn(offset, unk84, unkD0);
        fn_along(eye, p, unk9C.unk0, -unk7C);
        eye += offset;
    }

    // Ease the camera toward it
    if (unk28) {
        unk28 = false;
        unk44 = eye;
    } else {
        float oldD = fn_dot(unk9C.unk0, unk44);
        float eyeD = fn_dot(unk9C.unk0, eye);
        if (oldD < eyeD && unk94 > 0.01f) {
            float t = fn_min(dt / unk94, lbl_804E5D60);
            eyeD = t * (eyeD - oldD) + oldD;
        } else if (oldD > eyeD && unk98 > 0.01f) {
            float t = fn_min(dt / unk98, lbl_804E5D64);
            eyeD = t * (eyeD - oldD) + oldD;
        }
        if (unk90 < 0.01f) {
            unk44 = eye;
        } else {
            fn_blend(unk44, unk44, eye, fn_min(dt / unk90, lbl_804E5D68));
        }
        fn_push(unk44, unk9C.unk0, eyeD - fn_dot(unk9C.unk0, unk44));
    }
    float mid = 0.5f * (maxD - minD) + minD;
    fn_along(unk50, unk44, unk9C.unk0, mid - fn_dot(unk9C.unk0, unk44));

    // Blend in from the last mode
    Struct_80007C74 pos;
    Struct_80007C74 look;
    if (unk2C < 1.0f) {
        unk2C = unk30 * dt + unk2C;
        if (unk2C > 1.0f) {
            unk2C = 1.0f;
        }
        float t = -0.5f * cosf(3.1415927f * unk2C) + 0.5f;
        fn_blend(pos, unk5C, unk44, t);
        fn_blend(look, unk68, unk50, t);
        camera->fn_80024A28(t * (unk34 - unk38) + unk38);
    } else {
        pos = unk44;
        look = unk50;
    }
    Struct_80007BC8 m;
    m.unkC = 0;
    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
    fn_800941A4(&m, &pos, &look, &up);
    m.unkC &= ~0x20000;
    RwFrameTransform(camera->unk6C, (RwMatrixTag*)&m, 0);

    // The room the camera ends up in
    if (camera->unk5C != 0) {
        Struct_8006E550* room = camera->unk60[0];
        Struct_8006E550* now = camera->unk50->unk58->fn_8001EEA8(room, last, pos);
        if (now != 0 && now != room) {
            camera->fn_80023250(&now, 1);
        }
    }
}

// 0x801CECAC
Struct_801CDF34::~Struct_801CDF34() {
}
