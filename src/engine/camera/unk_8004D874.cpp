// The file name is made up (the original's isn't known).
// The camera's boss mode: it follows the object the camera tracks from behind, turning (at a
// limited speed) to keep a boss (found by name) in front, lets the stick swing it across and up
// and down, keeps it out of walls, and finds the room the camera ends up in. Its properties can be
// set by name. The names are made up.
#include "engine/math/unk_80007C74.h"
#include "engine/camera/unk_8004D874.h"
#include "engine/camera/unk_8004EB88.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/system/unk_8002096C.h"
#include "engine/math/unk_80093884.h"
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

// The turn by a about the up axis (from an identity transform)
static inline void fn_rotY(Struct_80007BC8* m, float a) {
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
    float s = sin(a);
    float c = cos(a);
    m->unk0.x = c;
    m->unk20.x = s;
    m->unk0.z = -s;
    m->unk20.z = c;
}

// v turned about the up axis by a
static inline void fn_turn(Struct_80007C74* v, float a) {
    Struct_80007BC8 m;
    fn_rotY(&m, a);
    Struct_80007C74 turned;
    fn_transform(&turned, v, &m);
    v->x = turned.x;
    v->y = turned.y;
    v->z = turned.z;
}

// a moved towards b by t
static inline void fn_lerp(Struct_80007C74* a, const Struct_80007C74* b, float t) {
    a->x = t * (b->x - a->x) + a->x;
    a->y = t * (b->y - a->y) + a->y;
    a->z = t * (b->z - a->z) + a->z;
}

// 0x8004D874
Struct_8004CF80* fn_8004D874(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_8004DA30* mode = new (fn_800959F4(sizeof(Struct_8004DA30), 0)) Struct_8004DA30;
    mode->fn_vt10(camera);
    const Struct_8004D874_Data* d = reinterpret_cast<const Struct_8004D874_Data*>(data);
    if (d != 0) {
        mode->unk74 = d->unk4;
        mode->unk78 = d->unk8;
        mode->unk7C = fn_greater(d->unkC, lbl_804E5558);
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
        mode->unkC9 = d->unk31 != 0;
    }
    return mode;
}

// From a to b by t
static inline float fn_towards(float a, float b, float t) {
    return t * (b - a) + a;
}

// Brings out back towards a, to the fraction t of the way from a
static inline void fn_between(Struct_80007C74* out, const Struct_80007C74& a, float t) {
    out->x = t * (out->x - a.x) + a.x;
    out->y = t * (out->y - a.y) + a.y;
    out->z = t * (out->z - a.z) + a.z;
}

// 0x8004DA30
void Struct_8004DA30::fn_vt2C(float dt) {
    Struct_8004CF80::fn_vt2C(dt);
    Struct_80023FF8* const camera = fn_camera();
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(0, 4);
    Struct_80021F3C* player = fn_80052200(camera, 0);
    if (player == 0) {
        camera->fn_800258BC();
        return;
    }

    // Find the boss
    Struct_80021F3C* boss;
    if ((boss = fn_getObject(unk98)) == 0 && unk94.fn_size() != 0 &&
        (boss = fn_camera()->unk50->fn_8005E4E0(unk94.unk0)) != 0) {
        unk98 = boss;
    }
    if (boss != 0) {
        const RwV3d& p = boss->unk6C->unk10.pos;
        unk9C.x = p.x;
        unk9C.y = p.y;
        unk9C.z = p.z;
        unkA8 = true;
    } else if (!unkA8) {
        return;
    }

    // The look: above the object, raised towards halfway up to the boss when the camera's close
    Struct_80007C74 camPos(camera->unk6C->unk10.pos);
    Struct_80007C74 look;
    Struct_80007C74 pos;
    look = player->unk6C->unk10.pos;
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
        fn_lerp(&unk50, &look, fn_lesser(dt / unk74, lbl_804E555C));
    }

    // The stick
    float sx = 0.0f;
    float sy = 0.0f;
    if (pad != 0) {
        sx = pad->unk33[2] / 127.0f;
        sy = pad->unk33[3] / 127.0f;
        if (unkC9) {
            sy = -sy;
        }
    }
    if (unkBC < 0.01f) {
        unkB0 = sx;
    } else {
        unkB0 = fn_towards(unkB0, sx, fn_lesser(dt / unkBC, lbl_804E5560));
    }
    if (unkC8) {
        unkB4 = fn_clamp(unkC4 * (sy * dt) + unkB4, lbl_804E5564, lbl_804E5568);
    } else {
        if (unkC4 < 0.01f) {
            unkB4 = sy;
        } else {
            unkB4 = fn_towards(unkB4, sy, fn_lesser(dt / unkC4, lbl_804E556C));
        }
    }

    // Turn towards the boss
    pos.x = unk9C.x - unk50.x;
    pos.y = unk9C.y - unk50.y;
    pos.z = unk9C.z - unk50.z;
    pos.y = 0.0f;
    float len = fn_normalize(pos);
    if (len > 0.5f && dt > 0.001f) {
        float angle;
        if (fn_dot(pos, unk88) < 1.0f) {
            angle = acos(fn_dot(pos, unk88));
        } else {
            angle = 0.0f;
        }
        float step;
        if (unk84 > 0.0f && angle > (step = unk84 * dt)) {
            Struct_80007BC8 m;
            if (fn_dot(Struct_80007C74(unk88.z, 0.0f, -unk88.x), pos) < 0.0f) {
                fn_rotY(&m, -unk84 * dt);
            } else {
                fn_rotY(&m, step);
            }
            fn_place(&unk88, &m);
            pos = unk88;
            fn_normalize(pos);
        } else {
            unk88 = pos;
        }
    } else {
        pos = unk88;
    }

    // Swing it with the stick
    float pitch = unkB4 * unkC0;
    float s = sin(pitch);
    float c = cos(pitch);
    pos *= c;
    pos.y = s;
    fn_turn(&pos, unkB0 * unkB8);

    // Where the camera wants to be, kept out of walls
    float back = -unk7C;
    Struct_80007C74 want;
    want.x = pos.x * back + unk50.x;
    want.y = pos.y * back + unk50.y;
    want.z = pos.z * back + unk50.z;
    want.y += unk80 - 1.0f;
    Struct_8000A870 hit;
    if (fn_camera()->unk50->unk58->fn_80015144(0.05f + 0.01f, &unk50, &want, &hit, 0x100,
                                          (unsigned int)player->unk60[0])) {
        fn_between(&want, unk50, hit.unk18);
    }
    if (unk78 < 0.01f) {
        unk44 = want;
    } else {
        fn_lerp(&unk44, &want, fn_lesser(dt / unk78, lbl_804E5570));
    }

    // Blend in from the last mode
    if (unk2C < 1.0f) {
        unk2C = unk30 * dt + unk2C;
        if (unk2C > 1.0f) {
            unk2C = 1.0f;
        }
        float t = -0.5f * cosf(3.1415927f * unk2C) + 0.5f;
        pos.x = t * (unk44.x - unk5C.x) + unk5C.x;
        pos.y = t * (unk44.y - unk5C.y) + unk5C.y;
        pos.z = t * (unk44.z - unk5C.z) + unk5C.z;
        look.x = t * (unk50.x - unk68.x) + unk68.x;
        look.y = t * (unk50.y - unk68.y) + unk68.y;
        look.z = t * (unk50.z - unk68.z) + unk68.z;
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
    Struct_80030D80* body;
    if (player->unk5C != 0 && (body = player->unk2C) != 0 && body->unk14 != 0) {
        look = *body->unk14->fn_center();
        Struct_8006E550* room;
        if (camera->unk5C > 0) {
            room = camera->unk60[0];
        } else {
            room = 0;
        }
        Struct_8006E550* now =
            camera->unk50->unk58->fn_8001EEA8(player->unk60[0], look, pos);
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

// 0x8004E9DC
int Struct_8004DA30::fn_vt38(const char* name, const char* value) {
    if (strcmp(name, "TargetLerpTime") == 0) {
        if (sscanf(value, "%f", &unk74) > 0) {
            return 1;
        }
    } else if (strcmp(name, "CameraLerpTime") == 0) {
        if (sscanf(value, "%f", &unk78) > 0) {
            return 1;
        }
    } else if (strcmp(name, "TargetDistance") == 0) {
        if (sscanf(value, "%f", &unk7C) > 0) {
            if (unk7C < 0.5f) {
                unk7C = 0.5f;
            }
            return 1;
        }
    } else if (strcmp(name, "CameraHeight") == 0) {
        if (sscanf(value, "%f", &unk80) > 0) {
            return 1;
        }
    } else if (strcmp(name, "BossName") == 0) {
        unk94 = value;
        unkA8 = false;
        return 1;
    }
    return 0;
}

// 0x8004EB88
Struct_8004DA30::~Struct_8004DA30() {}
