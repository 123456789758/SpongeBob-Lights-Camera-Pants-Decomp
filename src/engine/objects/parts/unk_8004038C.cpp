// The file name is made up (the original's isn't known).
// An object's movement part that follows a path (a path object found by name): it runs along it
// (waiting and bouncing back at the ends of an open one), or goes to a place on it when a script
// says so (speeding up and slowing down), easing in and out, and turning the object with the path
// if it's asked to. Then the scripts' functions for it (IMoveSplineGoto and the rest). The names
// are made up.
#include "engine/objects/parts/unk_800402B0.h"
#include "engine/objects/unk_80027BDC.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/math/unk_80093884.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80096AA4.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

inline Struct_80007C74::Struct_80007C74() {}

void fn_80094F10(const RwMatrixTag* m, Struct_80007C74* scale);

// The least acceleration and deceleration the scripts can give
#pragma explicit_zero_data on
float lbl_804E54C8 = 0.0f;
float lbl_804E54CC = 0.0f;
float lbl_804E54D0 = 0.0f;
#pragma explicit_zero_data off

// What the object's data gives the part
struct Struct_8004038C_Data {
    /* 0x00 */ int unk0;
    /* 0x04 */ const char* unk4;
    /* 0x08 */ float unk8;
    // Whether it goes there and back, and whether it starts running
    /* 0x0C */ bool unkC;
    /* 0x0D */ bool unkD;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ unsigned char unk1C;
    /* 0x20 */ RwV3d unk20;
    /* 0x2C */ Struct_8003272C unk2C;
};

// 0x8004038C
Struct_80031DC8* fn_8004038C(Struct_80021F3C* o, Struct_80024768* data) {
    Struct_80040560* p = (Struct_80040560*)fn_800959F4(sizeof(Struct_80040560), 0);
    new (p) Struct_80040560;
    p->fn_vt10(o);
    if (data != 0) {
        Struct_8004038C_Data* d = reinterpret_cast<Struct_8004038C_Data*>(data);
        p->fn_vt84(d->unk4);
        p->fn_vt9C(d->unk8);
        if (d->unkC) {
            p->fn_vt64(0x40);
        }
        if (!d->unkD) {
            p->fn_vt94(true);
        }
        p->fn_vt8C(d->unk10);
        p->fn_vtA8(d->unk14);
        p->fn_vtAC(d->unk18);
        p->fn_vtB0(d->unk1C != 0);
        float k = 0.017453292f;
        Struct_80007C74 angles(d->unk20.x * k, d->unk20.y * k, d->unk20.z * k);
        p->fn_vtB4(reinterpret_cast<const RwV3d*>(&angles));
        p->fn_vt7C(&d->unk2C);
    }
    return p;
}

// 0x80040540
void Struct_80040560::fn_vt0C() {
    Struct_80031DC8::fn_vt0C();
}

// 0x80040560
Struct_80040560::Struct_80040560() {
    unkB4 = 0.0f;
    unkB8 = 0.0f;
    unk8C = -1.0f;
    unk90 = 0.0f;
    unkBC = 0.0f;
    unk88 = 0.0f;
    unkB0 = false;
    unkB1 = true;
    unk94 = false;
    unk98.x = unk98.y = unk98.z = 0.0f;
    unkA4.x = unkA4.y = unkA4.z = 1.0f;
    unkC0 = 0.0f;
    unkC4 = 0.0f;
    unkC8 = 0.0f;
}

// 0x80040624
void Struct_80040560::fn_vt10(Struct_80021F3C* o) {
    Struct_80023F8C::unk4 = o;
    Struct_80031DC8_Matrix m;
    fn_copyMatrix(m, o->unk6C->unk10);
    fn_80094F10(&m, &unkA4);
}

// 0x800406E8
Struct_80027BDC* Struct_80040560::fn_800406E8() {
    Struct_80027BDC* path = static_cast<Struct_80027BDC*>(fn_getObject(unk84));
    if (path == 0) {
        Struct_80021F3C* o;
        if (unk80.fn_length() != 0 && (o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk80.unk0)) != 0 &&
            (o->unk54 & 0x40)) {
            path = static_cast<Struct_80027BDC*>(o);
        }
        if (path == 0) {
            return 0;
        }
        unk84 = path;
    }
    return path;
}

// v turned by q
static inline void fn_rotate(Struct_80007C74& v, const RtQuat& q) {
    float xx = q.imag.x * q.imag.x;
    float xy = q.imag.x * q.imag.y;
    float xz = q.imag.x * q.imag.z;
    float xw = q.imag.x * q.real;
    float yy = q.imag.y * q.imag.y;
    float yz = q.imag.y * q.imag.z;
    float yw = q.imag.y * q.real;
    float zz = q.imag.z * q.imag.z;
    float zw = q.imag.z * q.real;
    float rx = 1.0f - 2.0f * (yy + zz);
    float ry = 2.0f * (xy + zw);
    float rz = 2.0f * (xz - yw);
    float ux = 2.0f * (xy - zw);
    float uy = 1.0f - 2.0f * (xx + zz);
    float uz = 2.0f * (yz + xw);
    float ax = 2.0f * (xz + yw);
    float ay = 2.0f * (yz - xw);
    float az = 1.0f - 2.0f * (xx + yy);
    float x1 = rx * v.x + ux * v.y + ax * v.z;
    float y1 = ry * v.x + uy * v.y + ay * v.z;
    float z1 = rz * v.x + uz * v.y + az * v.z;
    v.x = x1;
    v.y = y1;
    v.z = z1;
}

// One of the angles to turn by, as it is now
static inline float fn_angle(const float& angle) {
    return angle;
}

// path's length
static inline float fn_lengthOf(const Struct_80027BDC* path) {
    return path->unk7C;
}

// f (0-1) eased in and out by ease (0-1)
static inline float fn_easeInOut(float f, float ease) {
    float c = cos(3.1415927f * f);
    return ease * ((-0.5f * c + 0.5f) - f) + f;
}

// 0x800407A4
void Struct_80040560::fn_vt2C(float dt) {
    Struct_80031DC8::fn_vt2C(dt);
    Struct_80027BDC* path = fn_800406E8();
    if (path == 0) {
        return;
    }
    if (unkB0) {
        // Going somewhere
        float left = unkB1 ? 0.0f : path->fn_80028938(unkB4, unkB8);
        float dist = fabsf(left);
        if (dist > 0.0f) {
            if (left * unkC8 < 0.0f) {
                // Going the wrong way: slows down
                if (unkC4 < 0.001f) {
                    unkC8 = 0.0f;
                } else if (unkC8 < 0.0f) {
                    unkC8 += unkC4 * dt;
                } else {
                    unkC8 -= unkC4 * dt;
                }
            } else {
                bool stopping = false;
                if (unkC4 > 0.0f) {
                    // Slows down if it'd overshoot otherwise
                    float t = fabsf(unkC8) / unkC4;
                    if (dist <= t * fabsf(unkC8) - t * ((0.5f * unkC4) * t)) {
                        stopping = true;
                        if (unkC8 < 0.0f) {
                            unkC8 += unkC4 * dt;
                        } else {
                            unkC8 -= unkC4 * dt;
                        }
                    }
                }
                if (!stopping) {
                    float top = unkBC;
                    if (fabsf(unkC8) < top) {
                        if (unkC0 > 0.0f) {
                            if (left < 0.0f) {
                                unkC8 -= unkC0 * dt;
                                if (unkC8 < -unkBC) {
                                    unkC8 = -unkBC;
                                }
                            } else {
                                unkC8 += unkC0 * dt;
                                if (unkC8 > unkBC) {
                                    unkC8 = unkBC;
                                }
                            }
                        } else {
                            if (left < 0.0f) {
                                top = -top;
                            }
                            unkC8 = top;
                        }
                    } else if (fabsf(unkC8) - top > 1e-6f) {
                        if (left < 0.0f) {
                            top = -top;
                        }
                        unkC8 = top;
                    }
                }
            }
            path->fn_80028748(unkC8 * dt, &unkB4);
            if (left * path->fn_80028938(unkB4, unkB8) <= 0.0f) {
                unkB4 = unkB8;
                fn_8006CA64("DONE");
                unkB1 = true;
            }
        }
    } else {
        // Running along it
        unk90 -= dt;
        float top = unkBC;
        if (top > 0.001f && unk90 < 0.0f) {
            if (fabsf(top - fabsf(unkC8)) > 0.0001f) {
                float accel = unkC0;
                if (accel < 0.01f) {
                    if (unkC8 < 0.0f) {
                        top = -top;
                    }
                    unkC8 = top;
                } else {
                    if (unkC8 < 0.0f) {
                        top = -top;
                    }
                    if (unkC8 < top) {
                        unkC8 += accel * dt;
                        if (unkC8 > top) {
                            unkC8 = top;
                        }
                    } else {
                        unkC8 -= accel * dt;
                        if (unkC8 < top) {
                            unkC8 = top;
                        }
                    }
                }
            }
            if (!path->fn_80028748(unkC8 * dt, &unkB4)) {
                // Ran off an end: back it comes
                unkC8 = -unkC8;
                fn_8006CA64("BOUNCE");
                if (fn_vt5C(0x40)) {
                    unk90 = unk8C;
                } else {
                    unkBC = 0.0f;
                }
            }
        }
    }
    // Where it is on the path, eased in and out
    float t;
    if (!path->unk70 && unk88 > 0.01f) {
        float f = path->fn_80028A7C(unkB4) / fn_lengthOf(path);
        t = path->fn_80028B70(fn_easeInOut(f, unk88) * fn_lengthOf(path));
    } else {
        t = unkB4;
    }
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_80031DC8_Matrix m;
    m.flags = 0;
    if (unk94) {
        // Turned with the path
        RtQuat q;
        Struct_80007C74 p;
        Struct_80007C74 dir;
        Struct_80007C74 up(0.0f, 1.0f, 0.0f);
        path->fn_80028298(t, &p);
        path->fn_800283C4(t, &dir);
        fn_800970CC(&q, (RwV3d*)&dir, path->fn_80028658(t), 1);
        fn_rotate(up, q);
        fn_800941A4((Struct_80007BC8*)&m, &p, &(p + dir), &up);
        if (fabsf(unk98.y) > 0.001f) {
            fn_turnY(m, fn_angle(unk98.y));
        }
        if (fabsf(unk98.x) > 0.001f) {
            fn_turnX(m, fn_angle(unk98.x));
        }
        if (fabsf(unk98.z) > 0.001f) {
            fn_turnZ(m, fn_angle(unk98.z));
        }
        m.right.x *= unkA4.x;
        m.right.y *= unkA4.x;
        m.right.z *= unkA4.x;
        m.up.x *= unkA4.y;
        m.up.y *= unkA4.y;
        m.up.z *= unkA4.y;
        m.at.x *= unkA4.z;
        m.at.y *= unkA4.z;
        m.at.z *= unkA4.z;
    } else {
        Struct_80007C74 p;
        path->fn_80028298(t, &p);
        fn_copyMatrix(m, o->unk6C->unk10);
        m.pos.x = p.x;
        m.pos.y = p.y;
        m.pos.z = p.z;
    }
    Struct_80030D80* collision = Struct_80023F8C::unk4->unk2C;
    if (collision != 0) {
        collision->fn_80030BD8(&m, unk94, false);
    } else {
        m.flags &= ~0x20000;
        RwFrameTransform(o->unk6C, &m, 0);
    }
}

// The scripts' functions (on objects with this part)

// 0x80041138
// IMoveSplineSetSpline(name)
int fn_80041138(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 4)) {
        GM_CHECK_STRING_PARAM(name, 0);
        static_cast<Struct_80040560*>(o->unk28)->fn_vt84(name);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004121C
// IMoveSplineSetPosition(t)
int fn_8004121C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 4)) {
        GM_CHECK_FLOAT_PARAM(t, 0);
        static_cast<Struct_80040560*>(o->unk28)->fn_vt9C(t);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80041334
// IMoveSplineSetNormalisedPosition(f): puts it a fraction of the way along the path
int fn_80041334(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 4)) {
        GM_CHECK_FLOAT_PARAM(f, 0);
        Struct_80040560* p = static_cast<Struct_80040560*>(o->unk28);
        Struct_80027BDC* path = p->fn_800406E8();
        if (path != 0) {
            float t = 0.0f;
            path->fn_80028748(f * path->unk7C, &t);
            p->fn_vt9C(t);
            a_thread->PushInt(1);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x80041518
// IMoveSplineGoto(t, speed, accel = -1, decel = -1): sends it to a place on the path, and returns its
// handle (signalled GOTO, then DONE when it gets there)
int fn_80041518(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 4)) {
        Struct_80040560* p = static_cast<Struct_80040560*>(o->unk28);
        GM_CHECK_FLOAT_PARAM(t, 0);
        float speed = a_thread->ParamFloat(1, p->unkBC);
        float accel = a_thread->ParamFloat(2, -1.0f);
        float decel = a_thread->ParamFloat(3, -1.0f);
        p->unkB0 = true;
        p->unkB8 = t;
        p->unkBC = speed;
        p->unkC0 = accel > lbl_804E54C8 ? accel : lbl_804E54C8;
        p->unkC4 = decel > lbl_804E54CC ? decel : lbl_804E54CC;
        p->fn_8006CA64("GOTO");
        p->unkB1 = false;
        a_thread->PushUser(p->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004178C
// IMoveSplineStart(speed = 1, accel = -1, ease = 1, bounce = 1, wait = 0): starts it running along
// the path (backwards if speed is negative)
int fn_8004178C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 4)) {
        float speed = a_thread->ParamFloat(0, 1.0f);
        float accel = a_thread->ParamFloat(1, -1.0f);
        float ease = a_thread->ParamFloat(2, 1.0f);
        int bounce = a_thread->ParamInt(3, 1);
        float wait = a_thread->ParamFloat(4, 0.0f);
        Struct_80040560* p = static_cast<Struct_80040560*>(o->unk28);
        p->unkB0 = false;
        p->unkBC = fabsf(speed);
        if (fabsf(p->unkC8) < 0.01f) {
            p->unkC8 = 0.01f;
        }
        if (speed < 0.0f) {
            p->unkC8 = -p->unkC8;
        }
        p->unkC0 = accel > lbl_804E54D0 ? accel : lbl_804E54D0;
        p->unk88 = ease;
        p->fn_vt58(0x40);
        if (bounce != 0) {
            p->fn_vt54(0x40);
        }
        p->unk8C = wait;
        p->fn_8006CA64("START");
        a_thread->PushUser(p->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80041AF4
// IMoveSplineStop(time = 0): stops it over time
int fn_80041AF4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 4)) {
        float time = a_thread->ParamFloat(0, 0.0f);
        Struct_80040560* p = static_cast<Struct_80040560*>(o->unk28);
        p->unkB0 = true;
        p->unkBC = 0.0f;
        p->unkB8 = p->unkB4;
        if (fabsf(p->unkC8) > 0.001f) {
            Struct_80027BDC* path = p->fn_800406E8();
            path->fn_80028748(p->unkC8 * time, &p->unkB8);
            float decel;
            if (time < 0.01f) {
                decel = 0.0f;
            } else {
                decel = fabsf(p->unkC8) / time;
            }
            p->unkC4 = decel;
        } else {
            p->unkC8 = 0.0f;
        }
        p->fn_8006CA64("STOP");
        p->unkB1 = false;
        a_thread->PushUser(p->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80041D50
// IMoveSplineSetSpeed(speed = 1)
int fn_80041D50(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 4)) {
        float speed = a_thread->ParamFloat(0, 1.0f);
        static_cast<Struct_80040560*>(o->unk28)->fn_vt8C(speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_80393C58[] = {
    {"IMoveSplineSetSpline", fn_80041138},
    {"IMoveSplineSetPosition", fn_8004121C},
    {"IMoveSplineSetNormalisedPosition", fn_80041334},
    {"IMoveSplineGoto", fn_80041518},
    {"IMoveSplineStart", fn_8004178C},
    {"IMoveSplineStop", fn_80041AF4},
    {"IMoveSplineSetSpeed", fn_80041D50},
};

// 0x80041E40
// Registers the scripts' functions for it
void fn_80041E40(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393C58, 7);
}
