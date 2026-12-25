// The file name is made up (the original's isn't known).
// The camera's chase mode: the camera stays behind the object it tracks (the way the object faces,
// or the way the camera does), further back the faster the object moves, pulled in short of walls,
// and kept between a little nearer and a little further than its distance. The names are made up.
// NON-MATCHING: 1 function. fn_vt2C differs in which registers hold the camera and the object, in the stack slots (the target keeps the back vector in memory), and in how the far-clamp mul/adds are fused.
#include "engine/camera/unk_80054110.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

// The most it moves towards where it's to be in a frame
float lbl_804E55A0 = 1.0f;

Struct_8004CF80* fn_800541AC(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_8005428C* mode = new (fn_800959F4(sizeof(Struct_8005428C), 0)) Struct_8005428C;
    mode->fn_vt10(camera);
    const Struct_800541AC* d = reinterpret_cast<const Struct_800541AC*>(data);
    if (d != 0) {
        mode->unk78 = d->unk4;
        mode->unk7C = d->unk8;
        mode->unk80 = d->unkC;
        mode->unk88 = d->unk10;
        mode->unk88 = d->unk14;
    }
    return mode;
}

void Struct_8005428C::fn_vt2C(float dt) {
    // NON-MATCHING: multiply-adds fused differently, float loads and stores, register moves, float arithmetic, branch layout; register allocation (integer and float), stack layout (22 fewer instructions than the original)
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* camera = fn_camera();
    Struct_80021F3C* player = fn_80052200(camera, 0);
    if (player != 0) {
        Struct_80007C74 last = camera->unk6C->unk10.unk30;
        RwMatrix* frame = &player->unk6C->unk10;
        Struct_80007C74 target = frame->unk30;
        if (unk74) {
            frame = &fn_camera()->unk6C->unk10;
        }
        target.y += unk84;
        if (unk28) {
            unk28 = false;
            unk50 = target;
        } else {
            unk50 = target;
        }
        // Further back the faster it goes
        float dist = unk80;
        Struct_800331EC* mover;
        if (player->unk28 != 0 && player->unk28->fn_vt4C() == 3) {
            mover = static_cast<Struct_800331EC*>(player->unk28);
        } else {
            mover = 0;
        }
        if (mover != 0) {
            const Struct_80007C74* v = mover->fn_vt100();
            float speed = sqrtf(v->x * v->x + v->z * v->z);
            dist = unk78 * (dist * speed) + dist;
        }
        Struct_80007C74 back;
        back.x = frame->unk20.x;
        back.y = 0.0f;
        back.z = frame->unk20.z;
        float len = sqrtf(back.fn_lengthSq());
        if (len == 0.0f) {
            back.x = back.y = back.z = 0.0f;
        } else {
            float s = 1.0f / len;
            back.x *= s;
            back.y *= s;
            back.z *= s;
        }
        Struct_80007C74 from(unk50.x, unk50.y + (unk88 - unk84), unk50.z);
        float d = -dist;
        Struct_80007C74 to(back.x * d + from.x, back.y * d + from.y, back.z * d + from.z);
        bool clear = true;
        Struct_8000A870 hit;
        if (player->unk5C != 0 &&
            fn_camera()->unk50->unk58->fn_80015144(0.06f, &from, &to, &hit, 0x100,
                                                   (unsigned int)player->unk60[0])) {
            clear = false;
            to.x = hit.unk18 * (to.x - from.x) + from.x;
            to.y = hit.unk18 * (to.y - from.y) + from.y;
            to.z = hit.unk18 * (to.z - from.z) + from.z;
        }
        if (unk7C < 0.1f) {
            unk44 = to;
        } else {
            float f = dt / unk7C;
            float k = f < lbl_804E55A0 ? f : lbl_804E55A0;
            unk44.x = k * (to.x - unk44.x) + unk44.x;
            unk44.y = k * (to.y - unk44.y) + unk44.y;
            unk44.z = k * (to.z - unk44.z) + unk44.z;
        }
        if (clear) {
            // Keep it from getting too near or too far
            Struct_80007C74 e = unk44 - unk50;
            float elen = sqrtf(e.fn_lengthSq());
            if (elen > 1e-6f) {
                float lo = 0.95f * dist;
                float hi = 1.15f * dist;
                if (elen < lo) {
                    float s = 1.0f / elen;
                    float y = unk44.y;
                    unk44 = unk50 + e * s * lo;
                    unk44.y = y;
                } else if (elen > hi) {
                    float s = 1.0f / elen;
                    float y = unk44.y;
                    unk44.x *= 0.75f;
                    unk44.y *= 0.75f;
                    unk44.z *= 0.75f;
                    unk44.x += (unk50.x + e.x * s * hi) * 0.25f;
                    unk44.y += (unk50.y + e.y * s * hi) * 0.25f;
                    unk44.z += (unk50.z + e.z * s * hi) * 0.25f;
                    unk44.y = y;
                }
            }
        }

        Struct_80007C74 pos;
        if (unk2C < 1.0f) {
            unk2C = unk30 * dt + unk2C;
            if (unk2C > 1.0f) {
                unk2C = 1.0f;
            }
            float f = -0.5f * (float)cos(3.1415927f * unk2C) + 0.5f;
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
        RwFrameTransform(camera->unk6C, (RwMatrix*)&m, 0);

        // Move into the room it's now in (from the object, if it's on the ground)
        Struct_80009DAC* ground;
        if (player->unk5C != 0 && player->unk2C != 0 &&
            (ground = player->unk2C->unk14) != 0) {
            target = ground->unk30;
            Struct_8006E550* room = camera->unk5C > 0 ? camera->unk60[0] : 0;
            Struct_8006E550* now =
                camera->unk50->unk58->fn_8001EEA8(player->unk60[0], target, pos);
            if (now != 0 && now != room) {
                camera->fn_80023250(&now, 1);
            }
        } else {
            if (camera->unk5C != 0) {
                Struct_8006E550* room = camera->unk60[0];
                Struct_8006E550* now = camera->unk50->unk58->fn_8001EEA8(room, last, pos);
                if (now != 0 && now != room) {
                    camera->fn_80023250(&now, 1);
                }
            }
        }
    } else {
        camera->fn_800258BC();
    }
}

bool Struct_8005428C::fn_vt38(const char* name, const char* value) {
    if (strcmp(name, "LockRotation") == 0) {
        int lock;
        if (sscanf(value, "%d", &lock) > 0) {
            if (lock != 0) {
                unk74 = true;
            } else {
                unk74 = false;
            }
        }
        return true;
    }
    if (strcmp(name, "TargetLerpTime") == 0) {
        if (sscanf(value, "%f", &unk78) > 0) {
            return true;
        }
    } else if (strcmp(name, "CameraLerpTime") == 0) {
        if (sscanf(value, "%f", &unk7C) > 0) {
            return true;
        }
    } else if (strcmp(name, "TargetDistance") == 0) {
        if (sscanf(value, "%f", &unk80) > 0) {
            return true;
        }
    } else if (strcmp(name, "CameraHeight") == 0 && sscanf(value, "%f", &unk88) > 0) {
        return true;
    }
    return false;
}
