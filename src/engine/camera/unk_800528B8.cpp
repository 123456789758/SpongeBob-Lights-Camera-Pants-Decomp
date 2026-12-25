// The file name is made up (the original's isn't known).
// The camera's track mode: the camera keeps the view it started with and slides along it (or stays
// on the plane it started on) to follow the objects it tracks, backing off far enough to fit them
// all in the view if it's asked to. The names are made up.
// NON-MATCHING: 1 function. fn_vt2C differs in its stack layout, the shape of one clamp and the register holding the camera.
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

Struct_8004CF80* fn_800528B8(Struct_80023FF8* camera, Struct_80024768* data) {
    // NON-MATCHING: float register allocation, stack layout
    Struct_80052A08* mode = new (fn_800959F4(sizeof(Struct_80052A08), 0)) Struct_80052A08;
    mode->fn_vt10(camera);
    const RwMatrix* m = &camera->unk6C->unk10;
    Struct_8000DCDC plane(m->unk20, mode->unk44);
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

void Struct_80052A08::fn_vt2C(float dt) {
    // NON-MATCHING: branch layout; register allocation (integer and float), stack layout (3 fewer instructions than the original)
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* camera = fn_camera();
    Struct_80007C74 target;
    if (camera->fn_80025AB4(&target, unk8C) <= 0) {
        return;
    }
    Struct_80007C74 last = camera->unk6C->unk10.unk30;
    if (unk28) {
        unk28 = false;
        unk50 = target;
    } else if (unk84 < 0.01f) {
        unk50 = target;
    } else {
        float f = dt / unk84;
        float t = f < lbl_804E5580 ? f : lbl_804E5580;
        unk50.x = t * (target.x - unk50.x) + unk50.x;
        unk50.y = t * (target.y - unk50.y) + unk50.y;
        unk50.z = t * (target.z - unk50.z) + unk50.z;
    }
    if (unk90 > 0.0f) {
        // Back off far enough to fit the objects in the view
        float far = 0.0f;
        for (unsigned int i = 0; i < camera->unkAC.unk4; i++) {
            RwMatrix* ltm = RwFrameGetLTM(fn_80052200(camera, i)->unk6C);
            Struct_80007C74 d(unk50.x - ltm->unk30.x, unk50.y - ltm->unk30.y,
                              unk50.z - ltm->unk30.z);
            float dsq = d.fn_lengthSq();
            if (dsq > far) {
                far = dsq;
            }
        }
        float t = tan(unk34 * 0.5f * unk90);
        float dist = sqrtf(far) / t;
        float now = sqrtf(Struct_80007C74(last.x - unk50.x, last.y - unk50.y, last.z - unk50.z)
                              .fn_lengthSq());
        if (unk84 >= 0.01f) {
            float f = dt / unk84;
            float k = f < lbl_804E5584 ? f : lbl_804E5584;
            dist = k * (dist - now) + now;
        }
        float d = unk88;
        if (unk88 < dist) {
            d = dist;
        }
        d = -d;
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
        float f = -0.5f * (float)cos(3.1415927f * unk2C) + 0.5f;
        target.x = f * (unk50.x - unk68.x) + unk68.x;
        pos.x = f * (unk44.x - unk5C.x) + unk5C.x;
        pos.y = f * (unk44.y - unk5C.y) + unk5C.y;
        pos.z = f * (unk44.z - unk5C.z) + unk5C.z;
        target.y = f * (unk50.y - unk68.y) + unk68.y;
        target.z = f * (unk50.z - unk68.z) + unk68.z;
        camera->fn_80024A28(f * (unk34 - unk38) + unk38);
        roll = f * (unk40 - unk3C) + unk3C;
    } else {
        pos = unk44;
        target = unk50;
        roll = unk40;
    }
    eye = pos;
    if (unkA0 > 0.01f && unk2C >= 1.0f) {
        float f = dt / unkA0;
        float k = f < lbl_804E5588 ? f : lbl_804E5588;
        eye.x = k * (pos.x - last.x) + last.x;
        eye.y = k * (pos.y - last.y) + last.y;
        eye.z = k * (pos.z - last.z) + last.z;
    }
    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
    Struct_80007BC8 m;
    m.unkC = 0;
    fn_800941A4(&m, &eye, &target, &up);
    if (fabsf(roll) > 0.001f) {
        float s = sin(roll);
        float c = cos(roll);
        Struct_800059D4 right = m.unk0;
        Struct_800059D4 up2 = m.unk10;
        m.unk0.x = right.x * c + up2.x * s;
        m.unk10.x = right.x * -s + up2.x * c;
        m.unk0.y = right.y * c + up2.y * s;
        m.unk10.y = right.y * -s + up2.y * c;
        m.unk0.z = right.z * c + up2.z * s;
        m.unk10.z = right.z * -s + up2.z * c;
    }
    m.unkC &= ~0x20000;
    RwFrameTransform(camera->unk6C, (RwMatrix*)&m, 0);
    if (camera->unk5C != 0) {
        Struct_8006E550* room = camera->unk60[0];
        Struct_8006E550* now = camera->unk50->unk58->fn_8001EEA8(room, last, eye);
        if (now != 0 && now != room) {
            camera->fn_80023250(&now, 1);
        }
    }
}

bool Struct_80052A08::fn_vt38(const char* name, const char* value) {
    if (strcmp(name, "TargetLerpTime") == 0) {
        if (sscanf(value, "%f", &unk84) > 0) {
            return true;
        }
    } else if (strcmp(name, "TargetDistance") == 0 && sscanf(value, "%f", &unk88) > 0) {
        return true;
    }
    return false;
}
