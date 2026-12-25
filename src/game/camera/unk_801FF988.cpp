// The file name is made up (the original's isn't known).
// The camera mode that follows a camera track, keeping an offset from it or looking at the camera's
// targets, and its script functions (TrackCam). The names are made up.
// NON-MATCHING: 1 function

#include "game/camera/unk_801FF988.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>

inline Struct_80007C74::Struct_80007C74() {}

#pragma explicit_zero_data on

int lbl_804E5E80 = 0;
int lbl_804E5E84 = 3;
float lbl_804E5E88 = 0.0f;
float lbl_804E5E8C = 1.0f;

void fn_80200ED8(gmMachine* machine);
int fn_80200D40(gmThread* a_thread);

// The track camera's script functions, at the end of the file
extern gmFunctionEntry lbl_8039F418[];

static inline Struct_801FF988* fn_80200E4C(gmThread* a_thread);

// mode, kept to what the camera can do with its target
static inline int fn_clampMode(int mode) {
    if (mode < lbl_804E5E80) {
        return lbl_804E5E80;
    }
    if (mode > lbl_804E5E84) {
        return lbl_804E5E84;
    }
    return mode;
}

// 0x801FF988
// Makes a track camera mode for a camera from its data
Struct_8004CF80* fn_801FF988(Struct_80023FF8* camera, Struct_80024768* data) {
    Struct_801FF988* mode = (Struct_801FF988*)fn_800959F4(sizeof(Struct_801FF988), 0);
    new (mode) Struct_801FF988;
    mode->fn_vt10(camera);
    if (data != 0) {
        Struct_801FF988_Data* d = (Struct_801FF988_Data*)data;
        mode->unkB4 = d->unk4;
        mode->unk94 = d->unk8;
        mode->unkA0 = d->unk14;
        mode->unkAD = d->unk20;
        mode->unkAE = d->unk21;
        mode->unkB0 = fn_clampMode(d->unk24);
    }
    fn_80200ED8(lbl_804E6770);
    return mode;
}

// 0x801FFB54
// Switches it on
bool Struct_801FF988::fn_vt14() {
    return fn_801FFB98(unkB4.fn_80069074());
}

// 0x801FFB78
// Switches it off
void Struct_801FF988::fn_vt18() {
    fn_801FFC54();
}

// 0x801FFB98
// Loads a track and uses it
bool Struct_801FF988::fn_801FFB98(const char* name) {
    Struct_8006784C* res = fn_80067744(name, fn_800674C8("camtrack"), 0);
    if (res != 0) {
        unk84 = (Struct_80201490*)res->fn_80067BF0();
        if (unk84 == 0) {
            res->fn_80067BCC();
            return false;
        }
        unkB4 = name;
        fn_80200570();
        if (unkAD) {
            unk8C = true;
        }
        return true;
    }
    return false;
}

// 0x801FFC54
// Lets go of its track
void Struct_801FF988::fn_801FFC54() {
    if (unk84 != 0) {
        Struct_8006784C* res = fn_8006784C(unkB4.fn_80069074());
        if (res != 0) {
            res->fn_80067BCC();
        }
    }
    unk84 = 0;
}

// The camera's i'th target (0 if it has none; one that's gone is taken out)
static inline Struct_80021F3C* fn_target(Struct_80023FF8* camera, unsigned int i) {
    if (i >= camera->unkAC.unk4) {
        return 0;
    }
    Struct_80021F3C* target = fn_getObject(camera->unkAC.unk0[i].unk0);
    if (target == 0) {
        camera->unkAC.fn_eraseOrdered(i);
    }
    return target;
}

// Moves v from from to where it is, by t
static inline void fn_blend(Struct_80007C74& v, const Struct_80007C74& from, float t) {
    v.x = (v.x - from.x) * t + from.x;
    v.y = (v.y - from.y) * t + from.y;
    v.z = (v.z - from.z) * t + from.z;
}

// Turns a vector about the y axis
// NON-MATCHING: first draft
inline void fn_turnY(RwV3d& v, float s, float c) {
    float x = v.x * c + v.z * s;
    v.z = v.x * -s + v.z * c;
    v.x = x;
}
// Turns a vector about the z axis
// NON-MATCHING: first draft
inline void fn_turnZ(RwV3d& v, float s, float c) {
    float x = v.x * c + v.y * -s;
    v.y = v.x * s + v.y * c;
    v.x = x;
}
// Copies s to d
static inline void fn_copy(RwMatrix* d, const RwMatrix* s) {
    d->unk0.x = s->unk0.x;
    d->unk0.y = s->unk0.y;
    d->unk0.z = s->unk0.z;
    d->unkC = s->unkC;
    d->unk10.x = s->unk10.x;
    d->unk10.y = s->unk10.y;
    d->unk10.z = s->unk10.z;
    d->unk1C = s->unk1C;
    d->unk20.x = s->unk20.x;
    d->unk20.y = s->unk20.y;
    d->unk20.z = s->unk20.z;
    d->unk2C = s->unk2C;
    d->unk30.x = s->unk30.x;
    d->unk30.y = s->unk30.y;
    d->unk30.z = s->unk30.z;
    d->unk3C = s->unk3C;
}

// Makes m a turn about the x axis
// NON-MATCHING: first draft
inline void fn_setRotationX(RwMatrix* m, float angle) {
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
    float s = sin(angle);
    float c = cos(angle);
    m->unk10.z = s;
    m->unk10.y = c;
    m->unk20.z = c;
    m->unk20.y = -s;
}
// Turn m about the y and z axes
// NON-MATCHING: first draft
inline void fn_rotateY(RwMatrix* m, float angle) {
    float s = sin(angle);
    float c = cos(angle);
    fn_turnY(m->unk0, s, c);
    fn_turnY(m->unk10, s, c);
    fn_turnY(m->unk20, s, c);
    fn_turnY(m->unk30, s, c);
}
// NON-MATCHING: first draft
inline void fn_rotateZ(RwMatrix* m, float angle) {
    float s = sin(angle);
    float c = cos(angle);
    fn_turnZ(m->unk0, s, c);
    fn_turnZ(m->unk10, s, c);
    fn_turnZ(m->unk20, s, c);
    fn_turnZ(m->unk30, s, c);
}

// 0x801FFCA4
// Moves the camera along the track
void Struct_801FF988::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    Struct_8004CF80::fn_vt2C(dt);
    if (unk84 != 0) {
        Struct_80023FF8* camera = fn_camera();
        bool tracking = unkB0 != 0 && camera->fn_800258BC();
        Struct_80021F3C* target = 0;
        if (tracking) {
            target = fn_target(camera, 0);
            if (target == 0) {
                tracking = false;
            }
        }
        if (unk8C && !unkAC) {
            unk88 += dt * unk90;
        }
        if (unk8C || tracking || unk2C < 1.0f || unkAC) {
            Struct_80007C74 pos;
            RtQuat q;
            float fov;
            if (unk84->fn_80200FD0(unk88, &pos, &q, &fov, unkAE)) {
                Struct_80031DC8_Matrix m = camera->unk6C->unk10;
                Struct_80007C74 oldPos = m.unk30;
                if (unkB0 == 2 && tracking) {
                    Struct_80007C74 at(0.0f, 0.0f, 0.0f);
                    camera->fn_80025AB4(&at, 0.0f);
                    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
                    fn_800941A4(reinterpret_cast<Struct_80007BC8*>(&m), &pos, &at, &up);
                } else {
                    fn_80093DFC(&m, &q);
                    m.unk20.x = -m.unk20.x;
                    m.unk20.y = -m.unk20.y;
                    m.unk20.z = -m.unk20.z;
                    m.unk0.x = -m.unk0.x;
                    m.unk0.y = -m.unk0.y;
                    m.unk0.z = -m.unk0.z;
                    m.unk30.x = pos.x;
                    m.unk30.y = pos.y;
                    m.unk30.z = pos.z;
                }

                // The offset, turned about each axis
                Struct_80201614_Matrix offset;
                fn_setRotationX(&offset.rw, 0.0174533f * unkA0.x);
                fn_rotateY(&offset.rw, 0.0174533f * unkA0.y);
                fn_rotateZ(&offset.rw, 0.0174533f * unkA0.z);
                offset.unk30.x = unk94.x;
                offset.unk30.y = unk94.y;
                offset.unk30.z = unk94.z;
                fn_800951F8(&m, &offset.rw);
                if (unkB0 == 1 && tracking) {
                    fn_copy(&offset.rw, RwFrameGetLTM(target->unk6C));
                    fn_800951F8(&m, &offset.rw);
                }

                unk44.x = m.unk30.x;
                unk44.y = m.unk30.y;
                unk44.z = m.unk30.z;
                m.unk3C &= ~0x20000;
                RwFrameTransform(camera->unk6C, &m, 0);
                fov = 0.0174533f * fov;
                unk34 = 0.75f * fov * lbl_804E676C->fn_aspect();
                camera->fn_80024A28(unk34);
                unk50.x = m.unk20.x;
                unk50.y = m.unk20.y;
                unk50.z = m.unk20.z;
                unk50 *= 3.0f;
                unk50 += unk44;

                if (unk2C < 1.0f) {
                    unk2C += unk30 * dt;
                    if (unk2C > 1.0f) {
                        unk2C = 1.0f;
                    }
                    float t = -0.5f * (float)cos(3.14159f * unk2C) + 0.5f;
                    fn_blend(unk44, unk5C, t);
                    fn_blend(unk50, unk68, t);
                    camera->fn_80024A28((unk34 - unk38) * t + unk38);
                    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
                    fn_800941A4(reinterpret_cast<Struct_80007BC8*>(&m), &unk44, &unk50, &up);
                    m.unk3C &= ~0x20000;
                    RwFrameTransform(camera->unk6C, &m, 0);
                }

                if (unkAC && target != 0) {
                    if (lbl_804E67C8 != 0 && target->unk5C != 0) {
                        lbl_804E67C8->fn_8005F8B8(camera, target->unk60[0], &m);
                    }
                } else if (camera->unk5C != 0) {
                    Struct_8006E550* room = camera->unk60[0];
                    Struct_8006E550* now =
                        camera->unk50->unk58->fn_8001EEA8(room, oldPos, unk44);
                    if (now != 0 && now != room) {
                        camera->fn_80023250(&now, 1);
                    }
                }
            }
        }
        if (unk8C && unk88 > unk84->unkC && !unkAE) {
            unk8C = false;
            fn_802005AC();
        }
        if (unkAC) {
            unkAC = false;
        }
    } else if (unk8C) {
        unk8C = false;
        fn_802005AC();
    }
}

// 0x80200570
// Goes back to the track's start
void Struct_801FF988::fn_80200570() {
    unk88 = 0.0f;
    unkAC = true;
    fn_vt2C(0.0f);
}

// 0x802005AC
void Struct_801FF988::fn_802005AC() {
    fn_8006CA64("CamTrack_Finished");
}

// 0x802005DC
// Script: TrackCam_Stop()
int fn_802005DC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801FF988* c = fn_80200E4C(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    c->unk8C = false;
    return GM_OK;
}

// 0x8020062C
// Script: TrackCam_Play()
int fn_8020062C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801FF988* c = fn_80200E4C(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    c->unk8C = true;
    if (!c->unkAE) {
        a_thread->PushUser(c->fn_8006CA14());
    }
    return GM_OK;
}

// 0x802006E4
// Script: TrackCam_Reset()
int fn_802006E4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801FF988* c = fn_80200E4C(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    c->fn_80200570();
    return GM_OK;
}

// 0x8020074C
// Script: TrackCam_SetLooping(looping)
int fn_8020074C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801FF988* c = fn_80200E4C(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(looping, 0);
    c->unkAE = looping == 1;
    return GM_OK;
}

// 0x802007D8
// Script: TrackCam_SetTargetMode(mode)
int fn_802007D8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801FF988* c = fn_80200E4C(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(mode, 0);
    if (mode >= 0 && mode < 3) {
        c->unkB0 = fn_clampMode(mode);
    }
    return GM_OK;
}

// 0x8020088C
// Script: TrackCam_SetPosOffset(v)
int fn_8020088C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801FF988* c = fn_80200E4C(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
    c->unk94 = *v;
    return GM_OK;
}

// 0x80200928
// Script: TrackCam_SetRotOffset(v)
int fn_80200928(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801FF988* c = fn_80200E4C(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
    c->unkA0 = *v;
    return GM_OK;
}

// 0x802009C4
// Script: TrackCam_SetCameraTrack(name)
int fn_802009C4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801FF988* c = fn_80200E4C(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    c->fn_801FFC54();
    if (c->fn_801FFB98(name)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(-1);
    }
    return GM_OK;
}

// 0x80200B90
// Script: TrackCam_SetPlaySpeed(speed)
int fn_80200B90(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801FF988* c = fn_80200E4C(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(speed, 0);
    c->unk90 = speed;
    return GM_OK;
}

// The value t of the way from a to b
static inline float fn_mix(float a, float b, float t) {
    return t * (b - a) + a;
}

// 0x80200C48
// Script: TrackCam_SetPlayPos(pos), from 0 at the start to 1 at the end
int fn_80200C48(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801FF988* c = fn_80200E4C(a_thread);
    if (c == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(pos, 0);
    float t = fn_clamp(pos, lbl_804E5E88, lbl_804E5E8C);
    c->unk88 = fn_mix(0.0f, c->unk84->unkC, t);
    c->unkAC = true;
    return GM_OK;
}

// 0x80200D40
// Gives the script 1 once the track camera has stopped, -1 while it hasn't
int fn_80200D40(gmThread* a_thread)
{
    if (a_thread->GetNumParams() < 0) {
        return GM_EXCEPTION;
    }
    Struct_801FF988* camera = fn_80200E4C(a_thread);
    if (camera == 0) {
        return GM_EXCEPTION;
    }
    if (camera->fn_camera() != 0) {
        if (camera->fn_camera()->unkA0 == 0) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(-1);
        }
    } else {
        a_thread->PushInt(-1);
    }
    return GM_OK;
}

// 0x80200E4C
// The track camera of the camera object the script function was called on
static inline Struct_801FF988* fn_80200E4C(gmThread* a_thread)
{
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 3U) {
        return 0;
    }
    if (static_cast<Struct_80023FF8*>(o)->unk88 != 8) {
        return 0;
    }
    return static_cast<Struct_801FF988*>(o->unk34);
}

// 0x80200ED8
void fn_80200ED8(gmMachine* m)
{
    m->RegisterTypeLibrary(lbl_804E6800, lbl_8039F418, 11);
}

// 0x80200F08
Struct_801FF988::~Struct_801FF988()
{
    unk84 = 0;
}

gmFunctionEntry lbl_8039F418[] = {
    {"TrackCam_Stop", fn_802005DC},
    {"TrackCam_Play", fn_8020062C},
    {"TrackCam_Reset", fn_802006E4},
    {"TrackCam_SetLooping", fn_8020074C},
    {"TrackCam_SetTargetMode", fn_802007D8},
    {"TrackCam_SetPosOffset", fn_8020088C},
    {"TrackCam_SetRotOffset", fn_80200928},
    {"TrackCam_SetCameraTrack", fn_802009C4},
    {"TrackCam_SetPlaySpeed", fn_80200B90},
    {"TrackCam_SetPlayPos", fn_80200C48},
    {"TrackCam_IsNotOnViewPort", fn_80200D40},
};
