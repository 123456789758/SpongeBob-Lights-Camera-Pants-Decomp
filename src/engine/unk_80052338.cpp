// The file name is made up (the original's isn't known).
// The camera's free mode: the left stick flies the camera along its view and across it (faster
// with two buttons held) and the right stick turns it and looks up and down. The names are made
// up.
// NON-MATCHING: 1 function. fn_vt2C differs only in float register choice.
#include "engine/unk_80052338.h"
#include "engine/unk_80029550.h"
#include "engine/unk_8009597C.h"
#include "engine/unk_80020014.h"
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
    float s = sin(a);
    float c = cos(a);
    m->unk20.x = s;
    m->unk0.x = c;
    m->unk20.z = c;
    m->unk0.z = -s;
}

// m turned by a about its own x axis
inline void fn_pitch(Struct_80007BC8* m, float a) {
    float s = sin(a);
    float c = cos(a);
    Struct_800059D4 up = m->unk10;
    Struct_800059D4 at = m->unk20;
    m->unk10.x = up.x * c + at.x * s;
    m->unk20.x = up.x * -s + at.x * c;
    m->unk10.y = up.y * c + at.y * s;
    m->unk20.y = up.y * -s + at.y * c;
    m->unk10.z = up.z * c + at.z * s;
    m->unk20.z = up.z * -s + at.z * c;
}

Struct_8004CF80* fn_80052338(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_800523BC* mode = new (fn_800959F4(sizeof(Struct_800523BC), 0)) Struct_800523BC;
    mode->fn_vt10(camera);
    return mode;
}

void Struct_800523BC::fn_vt2C(float dt) {
    // NON-MATCHING: float register allocation
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* camera = fn_camera();
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(0, -1);
    RwMatrix* m = &camera->unk6C->unk10;
    unk44.x = m->unk30.x;
    unk44.y = m->unk30.y;
    unk44.z = m->unk30.z;
    Struct_80007C74 last = unk44;
    if (pad != 0) {
        float x = (signed char)pad->unk33[0] / 127.0f;
        float y = (signed char)pad->unk33[1] / 127.0f;
        float speed = 30.0f;
        if (pad->unk18 & 0x8000) {
            speed += 70.0f;
        }
        if (pad->unk18 & 0x10000) {
            speed += 500.0f;
        }
        float forward = speed * (-y * dt);
        float across = speed * (-x * dt);
        Struct_80007C74 move = m->unk20;
        move *= forward;
        unk44 += move;
        move = m->unk0;
        move *= across;
        unk44 += move;
        float turn = (signed char)pad->unk33[2] / 127.0f;
        float look = (signed char)pad->unk33[3] / 127.0f;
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
    fn_pitch(&view, unk78);
    view.unk30.x = unk44.x;
    view.unk30.y = unk44.y;
    view.unk30.z = unk44.z;
    view.unkC &= ~0x20000;
    RwFrameTransform(camera->unk6C, (RwMatrix*)&view, 0);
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
