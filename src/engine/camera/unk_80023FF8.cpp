// The file name is made up (the original's isn't known).
// The camera: setting it up from its data, its modes, putting it in RenderWare's camera, its shake,
// its view's planes, the objects it tracks, and its script functions. The names are made up.
// NON-MATCHING: 8 of 30 functions still differ (each has a note). fn_normalize is an extra copy
// (the original's linker stripped it; it's compiled before fn_80025110 so the float constants
// are pooled in the original's order).
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/util/unk_8009A140.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/camera/unk_8004CF80.h"
#include "engine/math/unk_8009D3A8.h"
#include "gmThread.h"
#include <stdio.h>
#include <string.h>

// RenderWare (only the parts used)
extern "C" {
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float z);
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float z);
RwCamera* RwCameraSetViewWindow(RwCamera* camera, const RwV2d* window);
RwCamera* RwCameraSetViewOffset(RwCamera* camera, const RwV2d* offset);
}

// What draws the world for each camera
extern Struct_8010D524* lbl_804E6A20;

// The camera's modes (each made by its own unit)
Struct_8004CF80* fn_8004EC24(Struct_80023FF8* camera, Struct_80024768* data);
Struct_8004CF80* fn_8004FBA0(Struct_80023FF8* camera, Struct_80024768* data);
Struct_8004CF80* fn_80052338(Struct_80023FF8* camera, Struct_80024768* data);
Struct_8004CF80* fn_800528B8(Struct_80023FF8* camera, Struct_80024768* data);
Struct_8004CF80* fn_800533E0(Struct_80023FF8* camera, Struct_80024768* data);
Struct_8004CF80* fn_800541AC(Struct_80023FF8* camera, Struct_80024768* data);
Struct_8004CF80* fn_8004D874(Struct_80023FF8* camera, Struct_80024768* data);
Struct_8004CF80* fn_801CDD44(Struct_80023FF8* camera, Struct_80024768* data);
Struct_8004CF80* fn_801FF988(Struct_80023FF8* camera, Struct_80024768* data);

// Moves plane by m
void fn_8009674C(Struct_80025034* plane, const RwMatrix* m);

// The script types of the objects and of the vectors
extern gmType lbl_804E6800;
extern gmType GM_VECTOR3;

inline Struct_80007C74::Struct_80007C74() {}

// The shortest a shake's offsets last, and how smoothly it can move between them
#pragma explicit_zero_data on
float lbl_804E5468 = 0.0f;
float lbl_804E546C = 0.0f;
float lbl_804E5470 = 1.0f;
#pragma explicit_zero_data reset

Struct_80023FF8::Struct_80023FF8(const Struct_80026CAC& h, int type)
    : Struct_80021F3C(h, type | 8) {
    unk88 = -1;
    unk70 = 1.0471976f;
    unk74 = 0.75f * unk70;
    unk70 = unk74 * lbl_804E676C->fn_aspect();
    unk80 = 0.3f;
    unk84 = 500.0f;
    unk89 = false;
    unkA4 = 0;
    unkA8 = 0;
    unk94 = 0;
    unkA0 = 0;
    unk98 = 0;
    unk9C = false;
}

Struct_80023FF8::~Struct_80023FF8() {}

void Struct_80023FF8::fn_vt20() {
    if (unkA0 != 0) {
        unkA0->fn_8010C218(this);
        unkA0 = 0;
    }
    if (unk94 != 0) {
        fn_80095A24(unk94);
        unk94 = 0;
    }
    if (unk98 != 0) {
        fn_80095A24(unk98);
        unk98 = 0;
    }
    if (unkA4 != 0) {
        fn_80095A24(unkA4);
        unkA4 = 0;
    }
    Struct_80021F3C::fn_vt20();
}

bool Struct_80023FF8::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    // NON-MATCHING: the field of view's terms are loaded in a different order, and one branch is
    // scheduled differently around d->unk60.
    Struct_8002421C* d = static_cast<Struct_8002421C*>(data);
    Struct_80021F3C::fn_vt24(world, data);
    fn_80024A28(0.75f * (0.017453292f * d->unk64) * (lbl_804E676C->unkC * lbl_804E676C->unk10));
    unk78 = d->unk68;
    unk7C = d->unk6C;
    unk80 = d->unk70;
    unk84 = d->unk74;
    unk8C = d->unk78;
    unk8C.fn_8009B0E4("; \t");
    unk90 = unk8C;
    unk89 = d->unk7C != 0;
    if (unkA4 == 0) {
        unkA4 = (Struct_80007C74*)fn_800959F4(sizeof(Struct_80007C74), 0);
    }
    *unkA4 = Struct_80007C74(unk6C->unk10.unk30);
    unkA8 = world->fn_8005DF84(d->unk4C);
    if (unkA8 == 0) {
        Struct_80021F3C* o = world->fn_8005E4E0(d->unk4C);
        if (o != 0 && o->unk5C > 0) {
            unkA8 = o->unk60[0];
        }
    }
    unk24 = fn_80046EA8(this, 0, 0);
    fn_80022900();
    if (d->unk60 != 0) {
        int mode = d->unk60->unk0;
        fn_80024768(mode, d->unk60, 0.0f);
        if (mode == 0) {
            Struct_80024768* target = d->unk60->unk10;
            if (target != 0) {
                if (target->unk0 == 0) {
                    unk28 = fn_8003CB24(this, target);
                } else if (target->unk0 == 1) {
                    unk28 = fn_8003A04C(this, target, d);
                } else if (target->unk0 == 3) {
                    unk28 = fn_8004038C(this, target);
                }
                if (unk28 != 0) {
                    Struct_8003272C update = {4, 0, false};
                    unk28->fn_vt7C(&update);
                }
            }
        }
    } else {
        fn_800229E4();
    }
    Struct_8010BFDC* drawer = lbl_804E6A20->fn_first();
    if (drawer != 0 && drawer->fn_8010C1A0() == 0) {
        drawer->fn_8010C3A8(this, true, 0.0f);
    }
    return true;
}

bool Struct_80023FF8::fn_vt4C(RwCamera* camera) {
    RwCameraSetNearClipPlane(camera, unk80);
    RwCameraSetFarClipPlane(camera, unk84);
    RwFrameTransform(camera->unk4, RwFrameGetLTM(unk6C), 0);
    if (fn_shaking()) {
        Struct_80007C74 offset;
        if (unk94->unk14 >= 0.01f) {
            float t = unk94->unk10 / unk94->unk14;
            float smooth = unk94->unk18;
            if (smooth > 0.001f) {
                float c = cos(3.1415927f * t);
                t += smooth * ((0.5f - 0.5f * c) - t);
            }
            offset.x = t * (unk94->unk28.x - unk94->unk34.x) + unk94->unk34.x;
            offset.y = t * (unk94->unk28.y - unk94->unk34.y) + unk94->unk34.y;
            offset.z = t * (unk94->unk28.z - unk94->unk34.z) + unk94->unk34.z;
        } else {
            offset = unk94->unk28;
        }
        RwFrameTranslate(camera->unk4, (RwV3d*)&offset, 1);
    }
    if (unk98 != 0) {
        if (unk9C) {
            RwFrameTransform(camera->unk4, unk98, 1);
        } else {
            RwFrameTransform(camera->unk4, unk98, 2);
        }
    }
    // Every so often its frame is made orthonormal again
    static int count = 0;
    if (count++ >= 100) {
        count = 0;
        RwFrameOrthoNormalize(camera->unk4);
    } else {
        camera->unk4->unk10.unkC |= 3;
        RwFrameGetLTM(camera->unk4)->unkC |= 3;
    }
    float x = 0.5f * unk70;
    float y = 0.5f * unk74;
    if (unkA0 != 0) {
        x *= unkA0->unk8.unkC;
        y *= unkA0->unk8.unk8;
    }
    RwV2d window;
    window.x = tan(x);
    window.y = tan(y);
    if (window.x != camera->unk68.x || window.y != camera->unk68.y) {
        RwCameraSetViewWindow(camera, &window);
    }
    RwV2d offset;
    offset.x = window.x * unk78;
    offset.y = window.y * unk7C;
    if (offset.x != camera->unk78.x || offset.y != camera->unk78.y) {
        RwCameraSetViewOffset(camera, &offset);
    }
    return true;
}

void Struct_80023FF8::fn_80024768(int mode, Struct_80024768* data, float t) {
    // NON-MATCHING: the last mode is kept in r29, not r4 (register allocation).
    bool drawn = false;
    if (unkA0 != 0 && unkA0->fn_8010C1A0() == this) {
        drawn = true;
    }
    RwV3d pos;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    RwV3d target;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 0.0f;
    float fov = unk70;
    float x = 0.0f;
    if (drawn && unk34 != 0) {
        Struct_8004CF80* last = fn_mode();
        if (t >= 0.1f) {
            pos = unk6C->unk10.unk30;
            target = last->fn_8004D5FC();
        } else {
            t = 0.0f;
        }
        x = last->fn_8004D77C();
        last->fn_vt48();
    } else {
        t = 0.0f;
    }
    unk88 = mode;
    switch ((signed char)mode) {
    case -1:
        fn_80022CB8(fn_8004CFFC(this, data));
        break;
    case 0:
        fn_80022CB8(fn_8004EC24(this, data));
        break;
    case 1:
        fn_80022CB8(fn_8004FBA0(this, data));
        break;
    case 2:
        fn_80022CB8(fn_80052338(this, data));
        break;
    case 3:
        fn_80022CB8(fn_800528B8(this, data));
        break;
    case 4:
        fn_80022CB8(fn_800533E0(this, data));
        break;
    case 5:
        fn_80022CB8(fn_800541AC(this, data));
        break;
    case 6:
        fn_80022CB8(fn_8004D874(this, data));
        break;
    case 7:
        fn_80022CB8(fn_801CDD44(this, data));
        break;
    case 8:
        fn_80022CB8(fn_801FF988(this, data));
        break;
    default:
        fn_800229E4();
        break;
    }
    if (drawn && unk34 != 0) {
        fn_mode()->fn_vt44(t, fov, x, &pos, &target);
    }
}

void Struct_80023FF8::fn_80024A28(float fov) {
    unk70 = fov;
    unk74 = unk70 / lbl_804E676C->fn_aspect();
}

void Struct_80023FF8::fn_80024A4C(const RwMatrix* m, bool pre) {
    if (unk98 == 0) {
        unk98 = (RwMatrix*)fn_800959F4(sizeof(RwMatrix), 0);
    }
    *unk98 = *m;
    unk9C = pre;
}

void Struct_80023FF8::fn_80024B30(float in, float hold, float out, float period, float smooth,
                                  const Struct_80007C74* amount) {
    if (unk94 == 0) {
        unk94 = (Struct_80024CAC*)fn_800959F4(sizeof(Struct_80024CAC), 0);
    }
    unk94->unk0 = 0.0f;
    unk94->unk4 = in;
    unk94->unk8 = out;
    unk94->unkC = out + (in + hold);
    unk94->unk14 = period > lbl_804E5468 ? period : lbl_804E5468;
    unk94->unk18 = period > 0.1f ? fn_clamp(smooth, lbl_804E546C, lbl_804E5470) : 0.0f;
    unk94->unk10 = unk94->unk14;
    unk94->unk1C = *amount;
    unk94->unk28 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk94->fn_80024CAC(0.0f);
}

void Struct_80024CAC::fn_80024CAC(float dt) {
    // NON-MATCHING: the time is kept in f3, not f31 (register allocation).
    unk0 += dt;
    float time = unk0;
    if (time >= unkC) {
        unk14 = -1.0f;
        return;
    }
    if (unk14 >= 0.01f) {
        unk10 += dt;
        if (unk10 < unk14) {
            return;
        }
        unk10 = 0.0f;
        unk34 = unk28;
        time += unk14;
    }
    float f;
    if (time <= unk4) {
        f = time / unk4;
    } else if (time > unkC) {
        f = 0.0f;
    } else if (time > unkC - unk8) {
        f = (unkC - time) / unk8;
    } else {
        f = 1.0f;
    }
    unk28.x = f * fn_randRange(-unk1C.x, unk1C.x);
    unk28.y = f * fn_randRange(-unk1C.y, unk1C.y);
    unk28.z = f * fn_randRange(-unk1C.z, unk1C.z);
}

void Struct_80023FF8::fn_80024E94() {
    if (unkA0 != 0) {
        unkA0->fn_8010C1A0();
    }
    Struct_80007C74 pos = lbl_804C0F60;
    if (unkA4 != 0) {
        pos = *unkA4;
    }
    unk6C->unk10.unk30 = (RwV3d&)pos;
    if (unkA8 != 0 && unkA8 != unk60[0]) {
        fn_80023250(&unkA8, 1);
    }
    fn_80024F5C(false);
}

bool Struct_80023FF8::fn_80024F5C(bool room) {
    // NON-MATCHING: the room flag and the mode swap registers.
    Struct_8004CF80* mode = fn_mode();
    if (mode != 0) {
        Struct_80007C74 pos = mode->fn_8004D47C();
        mode->fn_vt10(this);
        if (room) {
            Struct_8006E550* last = unk60[0];
            Struct_8001ED98* finder = unk50->unk58;
            Struct_8006E550* now = finder->fn_8001EEA8(last, pos, mode->fn_8004D47C());
            if (now != last) {
                fn_80023250(&now, 1);
            }
        }
    }
    return true;
}

void Struct_80023FF8::fn_80025034(int side, Struct_80025034* plane) {
    switch (side) {
    case 0:
        fn_80025110(0, 1, 2, plane);
        break;
    case 1:
        fn_80025110(4, 5, 6, plane);
        break;
    case 2:
        fn_80025110(4, 3, 7, plane);
        break;
    case 3:
        fn_80025110(5, 2, 6, plane);
        break;
    case 4:
        fn_80025110(5, 0, 1, plane);
        break;
    case 5:
        fn_80025110(6, 3, 2, plane);
        break;
    }
}

// Makes v a unit vector (one with no length is left as zero)
static void fn_normalize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        float inv = 1.0f / len;
        v.x *= inv;
        v.y *= inv;
        v.z *= inv;
    }
}

// A corner of its view (0-3 near, 4-7 far, going round from the top right)
inline Struct_80007C74 Struct_80023FF8::fn_corner(unsigned char i) {
    float w = tan(0.5f * unk70);
    float h = tan(0.5f * unk74);
    float z = i <= 3 ? fn_randRange(unk80, 2.0f) : unk84;
    float x;
    switch (i) {
    case 0:
    case 3:
    case 4:
    case 7:
        x = z * w;
        break;
    default:
        x = -z * w;
        break;
    }
    float y;
    switch (i) {
    case 0:
    case 1:
    case 4:
    case 5:
        y = z * h;
        break;
    default:
        y = -z * h;
        break;
    }
    return Struct_80007C74(x, y, z);
}

void Struct_80023FF8::fn_80025110(unsigned char a, unsigned char b, unsigned char c,
                                  Struct_80025034* plane) {
    // NON-MATCHING: the corners' floats are given different registers.
    Struct_80007C74 p2 = fn_corner(c);
    Struct_80007C74 p1 = fn_corner(b);
    Struct_80007C74 p0 = fn_corner(a);
    plane->unk0 = fn_cross(p2 - p0, p1 - p0);
    fn_normalize(plane->unk0);
    plane->unkC = fn_dot(plane->unk0, p0);
    fn_8009674C(plane, RwFrameGetLTM(unk6C));
}

void Struct_80023FF8::fn_8002563C(Struct_80021F3C* o, float weight) {
    fn_80025868();
    if (o != 0) {
        fn_addTrack(o, weight);
    }
}

void Struct_80023FF8::fn_800256D0(Struct_80021F3C* o, float weight) {
    Struct_8002563C t;
    t.unk0 = o;
    t.unk4 = weight;
    for (unsigned int i = 0; i < unkAC.unk4; i++) {
        if (unkAC.unk0[i].unk4 < weight) {
            unkAC.fn_insert(i, t);
            return;
        }
    }
    unkAC.fn_80009A94(t);
}

void Struct_80023FF8::fn_80025868() {
    unk90.fn_8009A2FC();
    unkAC.fn_resize(0);
}

bool Struct_80023FF8::fn_800258BC() {
    while (unk90.fn_length() != 0) {
        int end = unk90.fn_8009B318(';');
        Struct_8009A2A8 name;
        if (end < 0) {
            name = unk90;
        } else {
            name = unk90.fn_8009AC64(end);
        }
        name.fn_8009AF24();
        // A name can be followed by its weight ("name:weight")
        float weight = 1.0f;
        if (name.fn_8009B318(':') >= 0) {
            int colon = name.fn_8009B318(':');
            sscanf(name.unk0 + colon + 1, "%f", &weight);
            name.fn_8009B250(colon, -1);
            name.fn_8009AF24();
        }
        if (name.fn_length() != 0) {
            Struct_80021F3C* o = unk50->fn_8005E4E0(name.unk0);
            if (o == 0) {
                return false;
            }
            Struct_8002563C& t = unkAC.fn_add();
            t.unk0 = o;
            t.unk4 = weight;
        }
        if (end < 0) {
            unk90.fn_8009A2FC();
            return true;
        }
        unk90.fn_8009B250(0, end + 1);
        unk90.fn_8009AFB8();
    }
    return true;
}

int Struct_80023FF8::fn_80025AB4(Struct_80007C74* out, float dy) {
    // NON-MATCHING: the total and the weight swap registers.
    if (!fn_800258BC()) {
        return -1;
    }
    *out = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unsigned int n = 0;
    if (unk89) {
        float total = 0.0f;
        for (unsigned int i = 0; i < unkAC.unk4; i++) {
            Struct_80021F3C* o = fn_getObject(unkAC.unk0[i].unk0);
            if (o != 0) {
                float w = unkAC.unk0[i].unk4;
                Struct_80007C74 pos = RwFrameGetLTM(o->unk6C)->unk30;
                out->x += pos.x * w;
                out->y += pos.y * w;
                out->z += pos.z * w;
                n++;
                total += unkAC.unk0[i].unk4;
            }
        }
        if (n == 0) {
            return 0;
        }
        if (fabsf(total) > 0.001f) {
            *out *= 1.0f / total;
        } else {
            *out = Struct_80007C74(0.0f, 0.0f, 0.0f);
        }
    } else {
        for (unsigned int i = 0; i < unkAC.unk4; i++) {
            Struct_80021F3C* o = fn_getObject(unkAC.unk0[i].unk0);
            if (o != 0) {
                *out += Struct_80007C74(RwFrameGetLTM(o->unk6C)->unk30);
                n++;
            }
        }
        if (n > 1) {
            *out *= 1.0f / n;
        }
    }
    out->y += dy;
    return n;
}

int fn_80025D64(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 8) != 0) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
        camera->fn_80024E94();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

int fn_80025E94(gmThread* a_thread) {
    // NON-MATCHING: two saved registers are swapped.
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 8) != 0) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
        GM_INT_PARAM(room, 0, 0);
        camera->fn_80024F5C(room > 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

int fn_80025FD4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 8) != 0) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
        a_thread->PushInt(camera->unk88);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

int fn_80026048(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 8) != 0) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
        GM_CHECK_INT_PARAM(mode, 0);
        GM_CHECK_FLOAT_PARAM(t, 1);
        camera->fn_80024768(mode, 0, t);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

int fn_80026118(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 8) != 0) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
        GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, track, 0);
        GM_INT_PARAM(only, 1, 0);
        GM_FLOAT_PARAM(weight, 2, 1.0f);
        if (only != 0) {
            camera->fn_8002563C(track, weight);
        } else {
            camera->fn_800256D0(track, weight);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

int fn_80026418(gmThread* a_thread) {
    // NON-MATCHING: the original shares one return path (4 bytes shorter).
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 8) != 0) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
        if (GM_NUM_PARAMS == 0) {
            camera->fn_80025868();
            return GM_OK;
        }
        GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, track, 0);
        if (track != 0) {
            for (unsigned int i = 0; i < camera->unkAC.unk4; i++) {
                if (camera->unkAC.unk0[i].unk0 == track) {
                    camera->unkAC.fn_eraseOrdered(i);
                    return GM_OK;
                }
            }
            // It may not have been looked up yet
            if (camera->unk90.fn_length() != 0) {
                int i = camera->unk90.fn_8009B408(track->unk48.unk0);
                if (i >= 0) {
                    camera->unk90.fn_8009B250(i, track->unk48.fn_length() + 1);
                }
            }
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

int fn_800265B4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 8) != 0) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(o);
        GM_CHECK_NUM_PARAMS(4);
        GM_FLOAT_PARAM(in, 0, 0.0f);
        GM_FLOAT_PARAM(hold, 1, 0.0f);
        GM_FLOAT_PARAM(out, 2, 1.0f);
        GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, amount, 3);
        GM_FLOAT_PARAM(period, 4, 0.0f);
        GM_FLOAT_PARAM(smooth, 5, 0.0f);
        camera->fn_80024B30(in, hold, out, period, smooth, amount);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_803932D8[] = {
    {"CameraRestore", fn_80025D64},
    {"CameraUpdate", fn_80025E94},
    {"CameraGetMode", fn_80025FD4},
    {"CameraSetMode", fn_80026048},
    {"CameraTrack", fn_80026118},
    {"CameraStopTracking", fn_80026418},
    {"CameraShake", fn_800265B4},
};

void fn_80026814(gmMachine* a_machine, gmType a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_803932D8, sizeof(lbl_803932D8) / sizeof(lbl_803932D8[0]));
}
