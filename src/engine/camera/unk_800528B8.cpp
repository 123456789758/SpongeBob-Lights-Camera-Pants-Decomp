// The file name is made up (the original's isn't known).
// The camera's track mode: the camera keeps the view it started with and slides along it (or stays
// on the plane it started on) to follow the objects it tracks, backing off far enough to fit them
// all in the view if it's asked to. The names are made up.
#include "engine/camera/unk_80052830.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "engine/physics/unk_8000C478.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

// The most the objects and the camera move towards where they're to be in a frame
float lbl_804E5580 = 1.0f;
float lbl_804E5584 = 1.0f;
float lbl_804E5588 = 1.0f;

// Aims m at the target from eye
static inline void fn_aim(Struct_80007BC8* m, const Struct_80007C74* eye,
                          const Struct_80007C74* target) {
    fn_lookAt(m, eye, target);
}

// 0x800528B8
Struct_8004CF80* fn_800528B8(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_80052A08* mode = new (fn_800959F4(sizeof(Struct_80052A08), 0)) Struct_80052A08;
    mode->fn_vt10(camera);
    const RwMatrixTag* m = &camera->unk6C->unk10;
    Struct_80007C74 normal = m->at;
    Struct_8000DCDC plane;
    plane.unkC = fn_dot(normal, mode->unk44);
    plane.unk0 = normal;
    mode->unk74 = plane.unk0;
    mode->unk80 = plane.unkC;
    const Struct_800528B8* d = reinterpret_cast<const Struct_800528B8*>(data);
    if (d != 0) {
        mode->unk84 = d->unk4;
        mode->unk88 = d->unk8;
        mode->unk8C = d->unkC;
        mode->unk90 = d->unk10;
        mode->unk94.x = d->unk14.x;
        mode->unk94.y = d->unk14.y;
        mode->unk94.z = d->unk14.z;
        mode->unkA0 = d->unk20;
    }
    return mode;
}

// 0x80052A08
void Struct_80052A08::fn_vt2C(float dt) {
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(Struct_80023F8C::unk4);
    Struct_80007C74 target;
    if (camera->fn_80025AB4(&target, unk8C) <= 0) {
        return;
    }
    Struct_80007C74 last = camera->unk6C->unk10.pos;
    if (unk28) {
        unk28 = false;
        unk50 = target;
    } else if (unk84 < 0.01f) {
        unk50 = target;
    } else {
        float t = fn_lesser(dt / unk84, lbl_804E5580);
        unk50.x = t * (target.x - unk50.x) + unk50.x;
        unk50.y = t * (target.y - unk50.y) + unk50.y;
        unk50.z = t * (target.z - unk50.z) + unk50.z;
    }
    if (unk90 > 0.0f) {
        // Back off far enough to fit the objects in the view
        float far = 0.0f;
        for (unsigned int i = 0; i < camera->unkAC.unk4; i++) {
            RwMatrixTag* ltm = RwFrameGetLTM(fn_80052200(camera, i)->unk6C);
            Struct_80007C74 d(unk50.x - ltm->pos.x, unk50.y - ltm->pos.y,
                              unk50.z - ltm->pos.z);
            float dsq = d.fn_lengthSq();
            if (dsq > far) {
                far = dsq;
            }
        }
        float t = tan(unk34 / 2.0f * unk90);
        float dist = sqrtf(far) / t;
        float now = fn_distance(last, unk50);
        if (unk84 >= 0.01f) {
            float k = fn_lesser(dt / unk84, lbl_804E5584);
            dist = k * (dist - now) + now;
        }
        float d = -fn_greater(dist, unk88);
        unk44.x = unk74.x * d + unk50.x;
        unk44.y = unk74.y * d + unk50.y;
        unk44.z = unk74.z * d + unk50.z;
    } else if (unk88 > 0.0f) {
        float d = -unk88;
        unk44.x = unk74.x * d + unk50.x;
        unk44.y = unk74.y * d + unk50.y;
        unk44.z = unk74.z * d + unk50.z;
    } else {
        // Stay on the plane
        float d = -(fn_dot(unk74, unk50) - unk80);
        unk44.x = unk74.x * d + unk50.x;
        unk44.y = unk74.y * d + unk50.y;
        unk44.z = unk74.z * d + unk50.z;
    }
    unk44.x += unk94.x;
    unk44.y += unk94.y;
    unk44.z += unk94.z;

    Struct_80007C74 eye;
    Struct_80007C74 pos;
    float roll;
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
        roll = f * (unk40 - unk3C) + unk3C;
    } else {
        pos = unk44;
        target = unk50;
        roll = unk40;
    }
    Struct_80007BC8 m;
    m.unkC = 0;
    eye = pos;
    if (unkA0 > 0.01f && unk2C >= 1.0f) {
        float k = fn_lesser(dt / unkA0, lbl_804E5588);
        eye.x = k * (pos.x - last.x) + last.x;
        eye.y = k * (pos.y - last.y) + last.y;
        eye.z = k * (pos.z - last.z) + last.z;
    }
    fn_aim(&m, &eye, &target);
    if (fabsf(roll) > 0.001f) {
        // Turn it about its own z axis
        float s = sinf(roll);
        float c = cosf(roll);
        float x = m.unk0.x;
        float y = m.unk0.y;
        float minus = -s;
        float z = m.unk0.z;
        m.unk0.x = x * c + m.unk10.x * s;
        m.unk10.x = x * minus + m.unk10.x * c;
        m.unk0.y = y * c + m.unk10.y * s;
        m.unk10.y = y * minus + m.unk10.y * c;
        m.unk0.z = z * c + m.unk10.z * s;
        m.unk10.z = z * minus + m.unk10.z * c;
    }
    m.unkC &= ~0x20000;
    RwFrameTransform(camera->unk6C, (RwMatrixTag*)&m, 0);
    if (camera->unk5C != 0) {
        Struct_8006E550* room = camera->unk60[0];
        Struct_8006E550* now = camera->unk50->unk58->fn_8001EEA8(room, last, eye);
        if (now != 0 && now != room) {
            camera->fn_80023250(&now, 1);
        }
    }
}

// 0x80053288
int Struct_80052A08::fn_vt38(const char* name, const char* value) {
    if (strcmp(name, "TargetLerpTime") == 0) {
        if (sscanf(value, "%f", &unk84) > 0) {
            return 1;
        }
    } else if (strcmp(name, "TargetDistance") == 0 && sscanf(value, "%f", &unk88) > 0) {
        return 1;
    }
    return 0;
}
