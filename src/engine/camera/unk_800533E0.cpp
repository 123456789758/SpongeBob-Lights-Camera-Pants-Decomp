// The file name is made up (the original's isn't known).
// The camera's path mode: the camera rides along a path (found by name), sliding along it to stay
// between the least and most distance from the objects it tracks, or as the right stick pushes it,
// while it looks at them. The names are made up.
#include "engine/camera/unk_80053288.h"
#include "engine/math/unk_80007C74.h"
#include "engine/objects/unk_80027BDC.h"
#include "engine/input/unk_80029550.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/system/unk_8002096C.h"
#include "engine/math/unk_80093884.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

// The most it moves towards the objects in a frame, and the most it slides (either way) to keep
// its distance
float lbl_804E5590 = 1.0f;
float lbl_804E5594 = -3.0f;
float lbl_804E5598 = 3.0f;

// 0x800533E0
Struct_8004CF80* fn_800533E0(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_80053500* mode = new (fn_800959F4(sizeof(Struct_80053500), 0)) Struct_80053500;
    mode->fn_vt10(camera);
    const Struct_800533E0* d = reinterpret_cast<const Struct_800533E0*>(data);
    if (d != 0) {
        mode->unk74 = d->unk4;
        mode->unk78.unk0 = 0;
        mode->unk28 = true;
        mode->fn_setDistances(d->unk8, d->unkC, d->unk10);
        mode->unk90 = d->unk14;
        mode->unk94 = d->unk18;
    }
    return mode;
}

// The cross product of a and b (filled in a member at a time)
static inline Struct_80007C74 fn_across(const Struct_80007C74& a, const Struct_80007C74& b) {
    Struct_80007C74 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    return r;
}

// 0x80053500
void Struct_80053500::fn_vt2C(float dt) {
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* camera = fn_camera();
    Struct_80027BDC* path = static_cast<Struct_80027BDC*>(fn_getObject(unk78));
    if (path == 0) {
        Struct_80021F3C* found = camera->unk50->fn_8005E4E0(unk74.unk0);
        if (found == 0 || !(found->unk54 & 0x40)) {
            return;
        }
        path = static_cast<Struct_80027BDC*>(found);
        unk78 = path;
    }
    Struct_80007C74 target;
    if (camera->fn_80025AB4(&target, 1.0f) < 0) {
        return;
    }
    Struct_80007C74 last = camera->unk6C->unk10.pos;
    Struct_80007C74 pos;
    Struct_8006E550* room;
    bool moving = false;
    if (unk28) {
        unk28 = false;
        unk50 = target;
        unk8C = 0.0f;
        unk7C = path->fn_80027E94(-1.0f, &unk5C);
        path->fn_80028298(unk7C, &unk44);
    } else {
        moving = fabsf(unk50.x - target.x) > 0.01f || fabsf(unk50.z - target.z) > 0.01f;
        if (unk90 < 0.01f) {
            unk50 = target;
        } else {
            float t = fn_lesser(dt / unk90, lbl_804E5590);
            unk50.x = t * (target.x - unk50.x) + unk50.x;
            unk50.y = t * (target.y - unk50.y) + unk50.y;
            unk50.z = t * (target.z - unk50.z) + unk50.z;
        }
    }

    // Slide to keep the distance
    pos.x = unk50.x - unk44.x;
    pos.y = unk50.y - unk44.y;
    pos.z = unk50.z - unk44.z;
    pos.y = 0.0f;
    float dist = fn_normalize(pos);
    float near = 0.1f * (unk88 - unk80) + unk80;
    if (dist > 0.1f + near) {
        float t = path->fn_80027E94(-1.0f, &unk50);
        float f = dist < unk88 ? (dist - near) / (unk88 - near) : 1.0f;
        float c = -0.5f * cosf(3.1415927f * f) + 0.5f;
        float s = path->fn_80028938(unk7C, t);
        float k = fn_clamp(s, lbl_804E5594, lbl_804E5598);
        unk8C = fn_lerp(unk8C, unk94 * (c * k), 0.2f);
    } else if (moving && dist < unk84) {
        float t = path->fn_80027E94(-1.0f, &unk50);
        float k = 1.0f - dist / unk84;
        float v = path->fn_80028938(unk7C, t) < 0.0f ? unk94 : -unk94;
        float speed = 8.0f * (k * v);
        unk8C = fn_lerp(unk8C, speed, 0.2f);
    }

    // Slide as the stick pushes it
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(0, 4);
    if (pad != 0) {
        float sx = pad->unk33[2] / -127.0f;
        float sy = pad->unk33[3] / -127.0f;
        RwMatrixTag* m = RwFrameGetLTM(camera->unk6C);
        const RwV3d& right = m->right;
        Struct_80007C74 push;
        push.x = right.x * sx;
        push.y = right.y * sx;
        push.z = right.z * sx;
        Struct_80007C74 side = fn_across(Struct_80007C74(right), Struct_80007C74(0.0f, 1.0f, 0.0f));
        push.x += side.x * sy;
        push.y += side.y * sy;
        push.z += side.z * sy;
        Struct_80007C74 along;
        path->fn_800283C4(unk7C, &along);
        fn_normalize(along);
        unk8C = fn_lerp(unk8C, unk94 * fn_dot(along, push), 0.2f);
    }
    if (fabsf(unk8C) > 0.01f) {
        path->fn_80028748(unk8C * dt, &unk7C);
        path->fn_80028298(unk7C, &unk44);
    }

    if (unk2C < 1.0f) {
        unk2C = unk30 * dt + unk2C;
        if (unk2C > 1.0f) {
            unk2C = 1.0f;
        }
        float f = -0.5f * cosf(3.1415927f * unk2C) + 0.5f;
        pos.x = f * (unk44.x - unk5C.x) + unk5C.x;
        pos.y = f * (unk44.y - unk5C.y) + unk5C.y;
        pos.z = f * (unk44.z - unk5C.z) + unk5C.z;
        target.x = f * (unk50.x - unk68.x) + unk68.x;
        target.y = f * (unk50.y - unk68.y) + unk68.y;
        target.z = f * (unk50.z - unk68.z) + unk68.z;
        camera->fn_80024A28(f * (unk34 - unk38) + unk38);
    } else {
        pos = unk44;
        target = unk50;
    }
    Struct_80007BC8 m;
    m.unkC = 0;
    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
    fn_800941A4(&m, &pos, &target, &up);
    m.unkC &= ~0x20000;
    RwFrameTransform(camera->unk6C, (RwMatrixTag*)&m, 0);
    room = camera->unk60[0];
    Struct_8006E550* now = camera->unk50->unk58->fn_8001EEA8(room, last, pos);
    if (now != room) {
        camera->fn_80023250(&now, 1);
    }
}

// 0x80053E30
int Struct_80053500::fn_vt38(const char* name, const char* value) {
    if (strcmp(name, "Spline") == 0) {
        unk74 = value;
        unk78.unk0 = 0;
        unk28 = true;
        return 1;
    }
    if (strcmp(name, "SetSplineSmooth") == 0) {
        // A new path, blended onto over the given time
        char path[256];
        float time = 0.0f;
        sscanf(value, "%s %f", path, &time);
        float blend = time;
        unk74 = path;
        unk78.unk0 = 0;
        unk28 = true;
        if (blend > 0.1f) {
            unk5C = unk44;
            unk68 = unk50;
            unk38 = unk34;
            unk2C = 0.0f;
            unk30 = 1.0f / blend;
            if (fn_camera()->unk5C != 0) {
                fn_vt2C(0.0f);
            }
        }
        return 1;
    }
    if (strcmp(name, "MinDist") == 0) {
        if (sscanf(value, "%f", &unk84) > 0) {
            return 1;
        }
    } else if (strcmp(name, "MaxDist") == 0) {
        if (sscanf(value, "%f", &unk88) > 0) {
            return 1;
        }
    } else if (strcmp(name, "WantDist") == 0) {
        if (sscanf(value, "%f", &unk80) > 0) {
            return 1;
        }
    } else if (strcmp(name, "TargetLerpTime") == 0) {
        if (sscanf(value, "%f", &unk90) > 0) {
            return 1;
        }
    } else if (strcmp(name, "SlideSpeed") == 0 && sscanf(value, "%f", &unk94) > 0) {
        return 1;
    }
    return 0;
}
