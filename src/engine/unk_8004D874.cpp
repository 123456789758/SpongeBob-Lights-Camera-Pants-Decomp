// The file name is made up (the original's isn't known).
// The camera's boss mode: it follows the object the camera tracks from behind, turning (at a
// limited speed) to keep a boss (found by name) in front, lets the stick swing it across and up
// and down, keeps it out of walls, and finds the room the camera ends up in. Its properties can be
// set by name. The names are made up.
// NON-MATCHING: fn_vt2C (the camera step, ~82%): register allocation and frame size differ (the target
// keeps more floats live across the sin/cos calls) and some compares use the cror layout. The rest
// matches (fn_8004D874 ~96%).
#include "engine/unk_8004D874.h"
#include "engine/unk_8004EB88.h"
#include "engine/unk_80029550.h"
#include "engine/unk_80030B20.h"
#include "engine/unk_8005C3B0.h"
#include "engine/unk_8009597C.h"
#include "engine/unk_80020014.h"
#include "engine/unk_80093884.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

// The limits of the catch-ups
float lbl_804E5558 = 0.5f;
float lbl_804E555C = 1.0f;
float lbl_804E5560 = 1.0f;
float lbl_804E5564 = -1.0f;
float lbl_804E5568 = 1.0f;
float lbl_804E556C = 1.0f;
float lbl_804E5570 = 1.0f;

static inline float fn_min(const float& a, const float& b) {
    return a < b ? a : b;
}

static inline float fn_max(const float& a, const float& b) {
    return a > b ? a : b;
}

// Makes v a unit vector; its length before
static inline float fn_normalize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.z = 0.0f;
        v.y = 0.0f;
        v.x = 0.0f;
    } else {
        float s = 1.0f / len;
        v.x *= s;
        v.y *= s;
        v.z *= s;
    }
    return len;
}

// v turned about the up axis (by the angle with sine s and cosine c)
static inline void fn_turn(Struct_80007C74* v, float s, float c) {
    Struct_80007BC8 m;
    m.unk0 = Struct_800059D4(c, 0.0f, -s);
    m.unk10 = Struct_800059D4(0.0f, 1.0f, 0.0f);
    m.unk20 = Struct_800059D4(s, 0.0f, c);
    m.unk30 = Struct_800059D4(0.0f, 0.0f, 0.0f);
    Struct_80007C74 p = *v;
    fn_transform(v, &p, &m);
}

// a moved towards b by t
static inline void fn_lerp(Struct_80007C74* a, const Struct_80007C74* b, float t) {
    a->x = t * (b->x - a->x) + a->x;
    a->y = t * (b->y - a->y) + a->y;
    a->z = t * (b->z - a->z) + a->z;
}

Struct_8004CF80* fn_8004D874(Struct_80023FF8* camera, Struct_80024768* data) {
    // NON-MATCHING: integer arithmetic; register allocation (3 fewer instructions than the original)
    Struct_8004DA30* mode = new (fn_800959F4(sizeof(Struct_8004DA30), 0)) Struct_8004DA30;
    mode->fn_vt10(camera);
    const Struct_8004D874_Data* d = reinterpret_cast<const Struct_8004D874_Data*>(data);
    if (d != 0) {
        mode->unk74 = d->unk4;
        mode->unk78 = d->unk8;
        mode->unk7C = fn_max(lbl_804E5558, d->unkC);
        mode->unk80 = d->unk10;
        mode->unk84 = 0.017453292f * d->unk14;
        mode->unk94 = d->unk18;
        mode->unkA8 = false;
        mode->unkAC = d->unk1C;
        mode->unkB8 = 0.017453292f * d->unk20;
        mode->unkBC = d->unk24;
        mode->unkC0 = 0.017453292f * d->unk28;
        mode->unkC4 = d->unk2C;
        mode->unkC8 = !d->unk30;
        mode->unkC9 = d->unk31;
    }
    return mode;
}

void Struct_8004DA30::fn_vt2C(float dt) {
    // NON-MATCHING: multiply-adds fused differently, float loads and stores, register moves, loads and stores, float arithmetic, branch layout; register allocation (integer and float), stack layout (54 fewer instructions than the original)
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* camera = fn_camera();
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(0, 4);
    Struct_80021F3C* player = fn_80052200(camera, 0);
    if (player == 0) {
        camera->fn_800258BC();
        return;
    }

    // Find the boss
    Struct_80021F3C* boss = fn_getObject(unk98);
    if (boss == 0 && unk94.fn_size() != 0 &&
        (boss = fn_camera()->unk50->fn_8005E4E0(unk94.unk0)) != 0) {
        unk98 = boss;
    }
    if (boss != 0) {
        const RwV3d& p = boss->unk6C->unk10.unk30;
        unk9C.x = p.x;
        unk9C.y = p.y;
        unk9C.z = p.z;
        unkA8 = true;
    } else if (!unkA8) {
        return;
    }

    // The look: above the object, raised towards halfway up to the boss when the camera's close
    Struct_80007C74 camPos(camera->unk6C->unk10.unk30);
    Struct_80007C74 look;
    Struct_80007C74 pos;
    look = Struct_80007C74(player->unk6C->unk10.unk30);
    look.y += 1.0f;
    float mid = 0.5f * (unkAC + (look.y - 1.0f + unk9C.y));
    if (mid > look.y) {
        float dist = sqrtf((look - camPos).fn_lengthSq());
        look.y = (dist / unk7C) * (mid - look.y) + look.y;
    }
    if (unk28) {
        unk28 = false;
        unk50 = look;
        unk88.x = unk9C.x - unk50.x;
        unk88.y = unk9C.y - unk50.y;
        unk88.z = unk9C.z - unk50.z;
        unk88.y = 0.0f;
        fn_normalize(unk88);
        unkB0 = 0.0f;
        unkB4 = 0.0f;
    } else if (unk74 < 0.01f) {
        unk50 = look;
    } else {
        fn_lerp(&unk50, &look, fn_min(dt / unk74, lbl_804E555C));
    }

    // The stick
    float sx = 0.0f;
    float sy = 0.0f;
    if (pad != 0) {
        sx = (signed char)pad->unk33[2] / 127.0f;
        sy = (signed char)pad->unk33[3] / 127.0f;
        if (unkC9) {
            sy = -sy;
        }
    }
    if (unkBC < 0.01f) {
        unkB0 = sx;
    } else {
        float t = fn_min(dt / unkBC, lbl_804E5560);
        unkB0 = t * (sx - unkB0) + unkB0;
    }
    if (!unkC8) {
        if (unkC4 < 0.01f) {
            unkB4 = sy;
        } else {
            float t = fn_min(dt / unkC4, lbl_804E556C);
            unkB4 = t * (sy - unkB4) + unkB4;
        }
    } else {
        unkB4 = fn_clamp(unkC4 * (sy * dt) + unkB4, lbl_804E5564, lbl_804E5568);
    }

    // Turn towards the boss
    pos = Struct_80007C74(unk9C.x - unk50.x, 0.0f, unk9C.z - unk50.z);
    float len = fn_normalize(pos);
    if (len <= 0.5f || dt <= 0.001f) {
        pos = unk88;
    } else {
        float angle = 0.0f;
        if (fn_dot(pos, unk88) < 1.0f) {
            angle = acos(fn_dot(pos, unk88));
        }
        float step;
        if (unk84 <= 0.0f || angle <= (step = unk84 * dt)) {
            unk88 = pos;
        } else {
            float s;
            float c;
            if (-unk88.x * pos.z + unk88.z * pos.x + 0.0f * pos.y >= 0.0f) {
                s = sin(step);
                c = cos(step);
            } else {
                float a = -unk84 * dt;
                s = sin(a);
                c = cos(a);
            }
            fn_turn(&unk88, s, c);
            pos = unk88;
            fn_normalize(pos);
        }
    }

    // Swing it with the stick
    float pitch = unkB4 * unkC0;
    float c = cos(pitch);
    pos.x *= c;
    pos.z *= c;
    pos.y = sin(pitch);
    float yaw = unkB0 * unkB8;
    fn_turn(&pos, sin(yaw), cos(yaw));

    // Where the camera wants to be, kept out of walls
    float back = -unk7C;
    Struct_80007C74 want;
    want.x = pos.x * back + unk50.x;
    want.z = pos.z * back + unk50.z;
    want.y = pos.y * back + unk50.y + (unk80 - 1.0f);
    Struct_8000A870 hit;
    if (camera->unk50->unk58->fn_80015144(0.06f, &unk50, &want, &hit, 0x100,
                                          (unsigned int)player->unk60[0])) {
        want.x = hit.unk18 * (want.x - unk50.x) + unk50.x;
        want.y = hit.unk18 * (want.y - unk50.y) + unk50.y;
        want.z = hit.unk18 * (want.z - unk50.z) + unk50.z;
    }
    if (unk78 < 0.01f) {
        unk44 = want;
    } else {
        fn_lerp(&unk44, &want, fn_min(dt / unk78, lbl_804E5570));
    }

    // Blend in from the last mode
    if (unk2C >= 1.0f) {
        pos = unk44;
        look = unk50;
    } else {
        unk2C = unk30 * dt + unk2C;
        if (unk2C > 1.0f) {
            unk2C = 1.0f;
        }
        float t = -0.5f * (float)cos(3.1415927f * unk2C) + 0.5f;
        pos.x = t * (unk44.x - unk5C.x) + unk5C.x;
        pos.y = t * (unk44.y - unk5C.y) + unk5C.y;
        pos.z = t * (unk44.z - unk5C.z) + unk5C.z;
        look.x = t * (unk50.x - unk68.x) + unk68.x;
        look.y = t * (unk50.y - unk68.y) + unk68.y;
        look.z = t * (unk50.z - unk68.z) + unk68.z;
        camera->fn_80024A28(t * (unk34 - unk38) + unk38);
    }
    Struct_80007BC8 m;
    m.unkC = 0;
    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
    fn_800941A4(&m, &pos, &look, &up);
    m.unkC &= ~0x20000;
    RwFrameTransform(camera->unk6C, (RwMatrix*)&m, 0);

    // The room the camera ends up in
    Struct_80030D80* body = player->unk2C;
    if (player->unk5C != 0 && body != 0 && body->unk14 != 0) {
        Struct_80007C74 center(*body->unk14->fn_center());
        Struct_8006E550* room = camera->unk5C >= 1 ? camera->unk60[0] : 0;
        Struct_8006E550* now =
            camera->unk50->unk58->fn_8001EEA8(player->unk60[0], center, pos);
        if (now != 0 && now != room) {
            camera->fn_80023250(&now, 1);
        }
    } else if (camera->unk5C != 0) {
        Struct_8006E550* room = camera->unk60[0];
        Struct_8006E550* now = camera->unk50->unk58->fn_8001EEA8(room, camPos, pos);
        if (now != 0 && now != room) {
            camera->fn_80023250(&now, 1);
        }
    }
}

bool Struct_8004DA30::fn_vt38(const char* name, const char* value) {
    if (strcmp(name, "TargetLerpTime") == 0) {
        if (sscanf(value, "%f", &unk74) > 0) {
            return true;
        }
    } else if (strcmp(name, "CameraLerpTime") == 0) {
        if (sscanf(value, "%f", &unk78) > 0) {
            return true;
        }
    } else if (strcmp(name, "TargetDistance") == 0) {
        if (sscanf(value, "%f", &unk7C) > 0) {
            if (unk7C < 0.5f) {
                unk7C = 0.5f;
            }
            return true;
        }
    } else if (strcmp(name, "CameraHeight") == 0) {
        if (sscanf(value, "%f", &unk80) > 0) {
            return true;
        }
    } else if (strcmp(name, "BossName") == 0) {
        unk94 = value;
        unkA8 = false;
        return true;
    }
    return false;
}

Struct_8004DA30::~Struct_8004DA30() {}
