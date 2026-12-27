// The file name is made up (the original's isn't known).
// The camera mode that looks at the objects the camera tracks from where the camera is (or from
// what it's attached to): it turns to keep them in view, keeps the camera's roll, finds the room the
// camera ends up in, and now and then switches to the camera in its group that sees them best. Its
// properties are the time it takes to switch and whether it looks at the objects at all. The names
// are made up.
#include "engine/camera/unk_8004EB88.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

// The smallest step towards the objects a frame
float lbl_804E5578 = 1.0f;

// 0x8004EC24
Struct_8004CF80* fn_8004EC24(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_8004EE0C* mode = new (fn_800959F4(sizeof(Struct_8004EE0C), 0)) Struct_8004EE0C;
    mode->fn_vt10(camera);
    const Struct_8004EC24* d = reinterpret_cast<const Struct_8004EC24*>(data);
    if (d != 0) {
        mode->unk74 = d->unk4;
        if (d->unk8) {
            mode->unk78 = true;
        }
        mode->unk80 = d->unkC;
    }
    // Keep the camera's roll
    RwMatrixTag* m = &camera->unk6C->unk10;
    float x = m->right.x;
    float y = m->right.y;
    float z = m->right.z;
    if (fabsf(y) > 0.0001f) {
        mode->unk40 = asin(y / sqrtf(x * x + y * y + z * z));
    }
    return mode;
}

// 0x8004EE0C
void Struct_8004EE0C::fn_vt44(float t, float fov, float roll, const RwV3d* pos,
                              const RwV3d* target) {
    float keep = unk74;
    unk74 = t;
    Struct_8004CF80::fn_vt44(t, fov, roll, pos, target);
    unk74 = keep;
}

// The group of cameras the camera is in (0 if none)
static inline Struct_80021D14* fn_group(Struct_80023FF8* camera) {
    return camera->unk68;
}

// 0x8004EE54
void Struct_8004EE0C::fn_vt50() {
    Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(Struct_80023F8C::unk4);
    if (camera == 0) {
        return;
    }
    Struct_80021D14* group = fn_group(camera);
    if (group == 0) {
        return;
    }
    if (group->unk8.unk4 <= 1) {
        return;
    }
    Struct_80007C74 where;
    if (camera->fn_80025AB4(&where, unk80) == 0) {
        return;
    }
    float best = 3.4028235e38f;
    Struct_80021F3C* bestCamera = 0;
    for (unsigned int i = 0; i < group->unk8.unk4; i++) {
        Struct_80023FF8* o = static_cast<Struct_80023FF8*>(group->unk8.unk0[i]);
        if ((o->unk54 & 8) && o->unk88 == 0) {
            Struct_80007C74 pos = o->fn_mode()->fn_8004D47C();
            Struct_80007C74 seen = pos;
            float d = (where - seen).fn_lengthSq();
            if (group->unk8.unk0[i] == Struct_80023F8C::unk4) {
                // Keep to this one unless another is a good bit closer
                d *= 0.8f * 0.8f;
            }
            if (d < best && static_cast<Struct_80023FF8*>(group->unk8.unk0[i])
                                    ->fn_80025AB4(&seen, unk80) != 0) {
                if (!((where - seen).fn_lengthSq() > 0.01f)) {
                    bestCamera = group->unk8.unk0[i];
                    best = d;
                }
            }
        }
    }
    if (bestCamera != Struct_80023F8C::unk4) {
        camera->unkA0->fn_8010C6DC(bestCamera, unk74);
    }
}

// 0x8004F030
void Struct_8004EE0C::fn_vt2C(float dt) {
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* camera = fn_camera();
    Struct_80007C74 last = camera->unk6C->unk10.pos;
    Struct_80007C74 target;
    Struct_80007C74 pos;
    if (unk2C < 1.0f) {
        // Blending in: start from the blend's position, looking along it
        Struct_80007BC8 m;
        m.unkC = 0;
        Struct_80007C74 up(0.0f, 1.0f, 0.0f);
        fn_800941A4(&m, &unk44, &unk50, &up);
        m.unkC &= ~0x20000;
        RwFrameTransform(camera->unk6C, (RwMatrixTag*)&m, 0);
        fn_moveRoom(camera, last, unk44);
        last = unk44;
    }
    if (camera->unk28 != 0) {
        // Let the camera's movement part move it first
        camera->unk28->fn_vt2C(dt);
        RwMatrixTag* cm = &camera->unk6C->unk10;
        unk44.x = cm->pos.x;
        unk44.y = cm->pos.y;
        unk44.z = cm->pos.z;
        fn_moveRoom(camera, last, unk44);
        last = unk44;
    }
    int n = camera->fn_80025AB4(&target, unk80);
    if (n < 0) {
        return;
    }
    Struct_8002CF54* node = camera->unk3C;
    if (node != 0 && node->fn_parent() != 0) {
        Struct_80021F3C* parent = node->fn_parent()->fn_80023F9C();
        Struct_80007BC8 inv;
        inv.unkC = 0;
        fn_800948F4(&inv, (Struct_80007BC8*)RwFrameGetLTM(parent->unk6C));
        fn_place(&target, &inv);
    }
    if (n != 0 && !unk78) {
        if (unk28) {
            unk28 = false;
            unk50 = target;
        } else {
            float step = fn_lesser(dt / 0.4f, lbl_804E5578);
            unk50.x = step * (target.x - unk50.x) + unk50.x;
            unk50.y = step * (target.y - unk50.y) + unk50.y;
            unk50.z = step * (target.z - unk50.z) + unk50.z;
        }
    } else if (camera->unk28 != 0) {
        // Look ahead
        RwMatrixTag* cm = &camera->unk6C->unk10;
        unk50.x = cm->at.x;
        unk50.y = cm->at.y;
        unk50.z = cm->at.z;
        unk50 *= 3.0f;
        unk50 += unk44;
    }
    if (unk2C >= 1.0f) {
        if (n != 0) {
            unk7C += dt;
            if (unk7C >= 0.1f) {
                unk7C = 0.0f;
                fn_vt50();
            }
        } else {
            return;
        }
    }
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
    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
    fn_800941A4(&m, &pos, &target, &up);
    if (fabsf(roll > 0.001f)) {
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
    fn_moveRoom(camera, last, pos);
}

// 0x8004FA34
int Struct_8004EE0C::fn_vt38(const char* name, const char* value) {
    if (strcmp(name, "GroupLerpTime") == 0) {
        if (sscanf(value, "%f", &unk74) > 0) {
            return 1;
        }
    } else if (strcmp(name, "NoTarget") == 0) {
        int n;
        if (sscanf(value, "%d", &n) > 0) {
            unk78 = n > 0;
            return 1;
        }
    }
    return 0;
}
