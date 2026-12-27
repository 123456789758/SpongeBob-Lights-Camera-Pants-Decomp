// The file name is made up (the original's isn't known).
// The camera's free mode: the left stick flies the camera along its view and across it (faster
// with two buttons held) and the right stick turns it and looks up and down. The names are made
// up.
#include "engine/camera/unk_80052338.h"
#include "engine/input/unk_80029550.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/system/unk_8002096C.h"
#include <math.h>

inline Struct_80007C74::Struct_80007C74() {}

// m made a turn by a about y
inline void fn_setYaw(Struct_80007BC8* m, float a) {
    m->unk0.x = 1.0f;
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.0f;
    m->unk0.y = 0.0f;
    m->unk10.y = 1.0f;
    m->unk20.y = 0.0f;
    m->unk30.y = 0.0f;
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = 1.0f;
    m->unk30.z = 0.0f;
    m->unkC = 0;
    m->unk1C = 0;
    m->unk2C = 0;
    m->unk3C = 0;
    float s = sinf(a);
    float c = cosf(a);
    m->unk20.x = s;
    m->unk0.x = c;
    m->unk20.z = c;
    m->unk0.z = -s;
}

// 0x80052338
Struct_8004CF80* fn_80052338(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_800523BC* mode = new (fn_800959F4(sizeof(Struct_800523BC), 0)) Struct_800523BC;
    mode->fn_vt10(camera);
    return mode;
}

// 0x800523BC
void Struct_800523BC::fn_vt2C(float dt) {
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* camera = fn_camera();
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(0, -1);
    RwMatrixTag* m = &camera->unk6C->unk10;
    unk44.x = m->pos.x;
    unk44.y = m->pos.y;
    unk44.z = m->pos.z;
    Struct_80007C74 last = unk44;
    if (pad != 0) {
        float x = pad->unk33[0] / 127.0f;
        float y = pad->unk33[1] / 127.0f;
        float speed = 30.0f;
        if (pad->unk18 & 0x8000) {
            speed += 70.0f;
        }
        if (pad->unk18 & 0x10000) {
            speed += 500.0f;
        }
        Struct_80007C74 move = m->at;
        move *= speed * (-y * dt);
        unk44 += move;
        move = m->right;
        move *= speed * (-x * dt);
        unk44 += move;
        float turn = pad->unk33[2] / 127.0f;
        float look = pad->unk33[3] / 127.0f;
        unk74 -= 3.1415927f * (turn * dt);
        if (unk74 > 6.2831855f) {
            unk74 -= 6.29f;
        } else if (unk74 < -6.2831855f) {
            unk74 += 6.2831855f;
        }
        unk78 -= 3.1415927f * (look * dt);
        if (unk78 > 1.5707954f) {
            unk78 = 1.5707954f;
        } else if (unk78 < -1.5707973f) {
            unk78 = -1.5707973f;
        }
    }
    // Face the way it's turned, then look up
    Struct_80007BC8 view;
    view.unkC = 0;
    fn_setYaw(&view, unk74);
    float pitch = unk78;
    // Turn it by the pitch about its own x axis
    float s = sinf(pitch);
    float c = cosf(pitch);
    float x = view.unk10.x;
    float y = view.unk10.y;
    float minus = -s;
    float z = view.unk10.z;
    view.unk10.x = x * c + view.unk20.x * s;
    view.unk20.x = x * minus + view.unk20.x * c;
    view.unk10.y = y * c + view.unk20.y * s;
    view.unk20.y = y * minus + view.unk20.y * c;
    view.unk10.z = z * c + view.unk20.z * s;
    view.unk20.z = z * minus + view.unk20.z * c;
    view.unk30.x = unk44.x;
    view.unk30.y = unk44.y;
    view.unk30.z = unk44.z;
    view.unkC &= ~0x20000;
    RwFrameTransform(camera->unk6C, (RwMatrixTag*)&view, 0);
    unk50.x = view.unk20.x;
    unk50.y = view.unk20.y;
    unk50.z = view.unk20.z;
    unk50 *= 3.0f;
    unk50 += unk44;
    Struct_8006E550* room = camera->unk60[0];
    Struct_8006E550* now = camera->unk50->unk58->fn_8001EEA8(room, last, unk44);
    if (now != room) {
        camera->fn_80023250(&now, 1);
    }
}
