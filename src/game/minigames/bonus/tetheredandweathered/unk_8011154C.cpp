// Tethered & Weathered: The tumbleweed manager: the mode part of the objects of type 0x3C. It keeps
// the wind (which changes now and then, and gusts, telling the script when it does), and lets
// clams, tumbleweeds, debris and jellyfish blow past the players: spawning them from templates,
// pushing them with the wind, letting the players catch clams, and taking them off the world once
// they've gone by. The file name and the names in it are made up.
#include "game/minigames/bonus/tetheredandweathered/unk_8011154C.h"
#include "game/system/unk_800CB2A0.h"
#include "game/objects/unk_800DC2D4.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F6150.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F8B90.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include "game/util/unk_8019C608.h"
#include "game/util/unk_801B81FC.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801172A8.h"

// The functions the manager's scripts get (the table is at the end of this file)
extern gmFunctionEntry lbl_8039BC48[];

// 0x80007C74
// The vector's default constructor, inline here (the target never calls it)
inline Struct_80007C74::Struct_80007C74() {
}

// RenderWare (only the parts used)
extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* m, int combine);
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
}

// Sets m to turn by angle (in radians) about the y axis
static inline void fn_setRotationY(Struct_80104D88_Matrix& m, float angle) {
    m.fn_identity();
    float s = sinf(angle);
    float c = cosf(angle);
    m.unk0.right.x = c;
    m.unk0.at.z = c;
    m.unk0.at.x = s;
    m.unk0.right.z = -s;
}

// Sets m to scale by scale
static inline void fn_setScale(Struct_80104D88_Matrix& m, const Struct_80007C74& scale) {
    m.fn_identity();
    m.unk0.right.x = scale.x;
    m.unk0.up.y = scale.y;
    m.unk0.at.z = scale.z;
}

// A random number from min to max
static inline float fn_random(float min, float max) {
    float r = rand() / 32767.0f;
    float v = r * (max - min) + min;
    return v;
}

// Turns the two axes a and b round each other (c and s: the angle's cosine and sine)
static inline void fn_turnAxes(Struct_80007C74& a, Struct_80007C74& b, float c, float s) {
    float z, y, ns, x;
    ns = -s;
    x = a.x;
    a.x = x * c + b.x * ns;
    b.x = x * s + b.x * c;
    y = a.y;
    a.y = y * c + b.y * ns;
    b.y = y * s + b.y * c;
    z = a.z;
    a.z = z * c + b.z * ns;
    b.z = z * s + b.z * c;
}

// Turns m about its y axis by angle (in radians)
static inline void fn_rotateY(Struct_80104D88_Matrix& m, float angle) {
    float s = sin(angle);
    float c = cos(angle);
    fn_turnAxes(reinterpret_cast<Struct_80007C74&>(m.unk0.right),
        reinterpret_cast<Struct_80007C74&>(m.unk0.at), c, s);
}

// v made a unit vector (or 0)
static inline void fn_normalize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.z = 0.0f;
        v.x = 0.0f;
        v.y = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// Sets out to v with a length of 1 (or to 0, if v is 0)
static inline void fn_setNormalized(Struct_80007C74& out, const Struct_80007C74& v) {
    float len = v.fn_length();
    if (len == 0.0f) {
        out.x = out.y = out.z = 0.0f;
    } else {
        out = v * (1.0f / len);
    }
}

// Puts o on the world's list of objects to free, unless it's there already
static inline void fn_queueFree(Struct_8005DF84* world, Struct_80021F3C* o) {
    Struct_80026CAC h(o);
    if (world->unk100.fn_find(h) == -1) {
        world->unk100.fn_80009A94(h);
    }
}

// Gives the mover something to move by at its next step
static inline void fn_push(Struct_800DC534* mover, const Struct_80007C74& v) {
    mover->unk114 = true;
    mover->unk108.x += v.x;
    mover->unk108.y += v.y;
    mover->unk108.z += v.z;
}

// Whether v is nothing (in the plane the game's played in)
static inline bool fn_isZero2D(const Struct_80007C74& v) {
    return v.x == 0.0f && 0.0f == v.y;
}
static inline bool fn_isZeroFlat(Struct_80007C74 v) {
    bool zero = false;
    if (fn_isZero2D(v)) {
        zero = true;
    }
    return zero;
}

// The kite part of the object o
static inline Struct_800F8B90* fn_kite(Struct_80021F3C* o) {
    return (Struct_800F8B90*)o->unk34;
}

// Takes one more clam on the kite's string, if there's room for it
static inline bool fn_takeClam(Struct_800F8B90* kite) {
    if (kite->unk64C >= kite->unk654) {
        return false;
    }
    kite->unk64C++;
    return true;
}

// The manager part

// 0x8011154C
Struct_8011154C::~Struct_8011154C() {}

// 0x80111660
// Makes the manager part for o from its data
Struct_8011154C* fn_80111660(Struct_80021F3C* o, Struct_80111660_Data* data) {
    Struct_8011154C* p = new (fn_800959F4(sizeof(Struct_8011154C), 0)) Struct_8011154C;
    p->fn_vt10(o);
    p->Struct_8011154C_Settings::unk0 = data->unk78.unk0;
    p->Struct_8011154C_Settings::unk4 = data->unk78.unk4;
    p->unk8 = data->unk78.unk8;
    p->unkC = data->unk78.unkC;
    p->unk10 = data->unk78.unk10;
    p->unk14 = data->unk78.unk14;
    p->unk18 = data->unk78.unk18;
    p->Struct_8011154C_Settings::unk1C = data->unk78.unk1C;
    p->Struct_8011154C_Settings::unk20 = data->unk78.unk20;
    p->Struct_8011154C_Settings::unk24 = data->unk78.unk24;
    p->unk28 = data->unk78.unk28;
    p->unk2C = data->unk78.unk2C;
    p->unk30 = data->unk78.unk30;
    p->unk34 = data->unk78.unk34;
    p->unk38 = data->unk78.unk38;
    p->unk3C = data->unk78.unk3C;
    p->unk40 = data->unk78.unk40;
    p->unk44 = data->unk78.unk44;
    p->unk48 = data->unk78.unk48;
    p->unk4C = data->unk78.unk4C;
    p->unk50 = data->unk78.unk50;
    p->unk54 = data->unk78.unk54;
    p->unk58 = data->unk78.unk58;
    p->unk5C = data->unk78.unk5C;
    p->unk60 = data->unk78.unk60;
    p->unk64 = data->unk78.unk64;
    p->unk68 = data->unk78.unk68;
    p->unk6C = data->unk78.unk6C;
    p->unk70 = data->unk78.unk70;
    p->unk74 = data->unk78.unk74;
    p->unk78 = data->unk78.unk78;
    p->unk7C = data->unk78.unk7C;
    p->unk80 = data->unk78.unk80;
    p->unk84 = data->unk78.unk84;
    p->unk88 = data->unk78.unk88;
    p->unk8C = data->unk78.unk8C;
    p->unk90 = data->unk78.unk90;
    p->unk94 = data->unk78.unk94;
    p->unk98 = data->unk78.unk98;
    p->unk9C = data->unk78.unk9C;
    p->unkA0 = data->unk78.unkA0;
    p->unkA4 = data->unk78.unkA4;
    p->unkA8 = data->unk78.unkA8;
    p->unkAC = data->unk78.unkAC;
    p->unkB0 = data->unk78.unkB0;
    p->unkB4 = data->unk78.unkB4;
    p->unkB8 = data->unk78.unkB8;
    p->unkBC = data->unk78.unkBC;
    p->unkC0 = data->unk78.unkC0;
    p->unkC4 = data->unk78.unkC4;
    p->unkC8 = data->unk78.unkC8;
    p->unkCC = data->unk78.unkCC;
    p->unkD0 = data->unk78.unkD0;
    p->unkD4 = data->unk78.unkD4;
    p->unkD8 = data->unk78.unkD8;
    p->unkDC = data->unk78.unkDC;
    p->unkE0 = data->unk78.unkE0;
    p->unkE4 = data->unk78.unkE4;
    p->unkE8 = data->unk78.unkE8;
    p->unkEC = data->unk78.unkEC;
    p->unkF0 = data->unk78.unkF0;
    p->unkF4 = data->unk78.unkF4;
    p->unkF8 = data->unk78.unkF8;
    p->unkFC = data->unk78.unkFC;
    fn_80116EF8(lbl_804E6770);
    return p;
}

// 0x801119B4
// Releases it
void Struct_8011154C::fn_vt0C() {
    this->~Struct_8011154C();
    fn_80095A24(this);
}

// 0x801119F8
// Steps it on: finds where the players are, then moves the wind and everything it blows
void Struct_8011154C::fn_vt2C(float dt) {
    Struct_800CB2A0* level = (Struct_800CB2A0*)lbl_804E67C8;
    unk130 = level->unk18C.unk4;
    unk134.fn_resize(unk130);
    unk144.fn_resize(unk130);
    for (int i = 0; i < unk130; i++) {
        Struct_80026CAC player = level->unk18C[i];
        unk144[i] = fn_findObject(player);
        if (unk144[i] != 0) {
            const RwV3d& p = fn_position(unk144[i]);
            Struct_80007C74& at = unk134[i];
            at.x = p.x;
            at.y = p.y;
            at.z = p.z;
        }
    }
    if (unk12C) {
        fn_80111BBC(dt);
    }
    fn_801122D0(dt);
    fn_80113984(dt);
    fn_80114458(dt);
    fn_80114A8C(dt);
    fn_80114C70(dt);
}

// 0x80111B90
// The floor's height under pos (-20 if there isn't one)
float fn_80111B90(Struct_80021F3C* o, const float* pos) {
    return fn_8019C608(o, pos[0], pos[2], -20.0f);
}

// 0x80111BBC
// Counts the time to the next change of wind (and tells the script when it comes), moves the wind
// to the one it's going to, and starts and fades the gusts
void Struct_8011154C::fn_80111BBC(float dt) {
    unk158 -= dt;
    if (unk158 <= 0.0f) {
        unk158 = fn_random(Struct_8011154C_Settings::unk0, Struct_8011154C_Settings::unk4);
        if (unk154 > 0.0f) {
            unk160 = -1.0f;
        } else {
            unk160 = 1.0f;
        }
        // The plane the wind blows along is turned to face the way it blows
        Struct_80021F3C* plane = Struct_80023F8C::unk4->unk50->fn_8005E4E0("OBJ_Windplane");
        if (plane != 0) {
            Struct_80007C74 scale;
            fn_80094F10(&plane->unk6C->unk10, &scale);
            Struct_80007C74 p = fn_position(plane);
            Struct_80104D88_Matrix m;
            m.fn_identity();
            fn_setScale(m, scale);
            float angle = unk154 < 0.0f ? 3.1415927f : 0.0f;
            fn_rotateY(m, angle);
            fn_setPos(m, p);
            fn_place(plane, m);
        }
        Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
        if (script != 0) {
            if (gmCallScript::BeginObject("OnWindChange", &script->unk18, script->fn_8004724C(),
                                          false)) {
                gmCallScript::AddParamFloat(unk160);
                gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                gmCallScript::End();
            }
        }
    }
    // Moves the wind to the one it's going to
    float before = unk154;
    unk15C = false;
    if (unk154 < unk160) {
        unk154 = unk8 * dt + unk154;
        if (unk154 > unk160) {
            unk154 = unk160;
        }
        if (before < 0.0f) {
            if (unk154 >= 0.0f) {
                unk15C = true;
            }
        }
    } else if (unk154 > unk160) {
        unk154 = unk154 - unk8 * dt;
        if (unk154 < unk160) {
            unk154 = unk160;
        }
        if (before > 0.0f) {
            if (unk154 <= 0.0f) {
                unk15C = true;
            }
        }
    }
    // The gusts
    unk168 -= dt;
    if (unk164 > 0.0f) {
        if (unk168 <= 0.0f) {
            unk164 = 0.0f;
            unk168 = fn_random(Struct_8011154C_Settings::unk1C, Struct_8011154C_Settings::unk20);
            unk16C = 1.0f;
        }
        if (unk16C > 0.0f) {
            unk16C = unk16C - 5.0f * dt;
            if (unk16C < 0.0f) {
                unk16C = 0.0f;
            }
        }
    } else {
        if (unk168 <= 0.0f) {
            unk164 = fn_random(unkC, unk10);
            unk168 = fn_random(unk14, unk18);
            unk16C = 0.0f;
        }
    }
    if (unk16C < 1.0f) {
        unk16C = 5.0f * dt + unk16C;
        if (unk16C > 1.0f) {
            unk16C = 1.0f;
        }
    }
}

// The name of the room o is in
static inline const char* fn_roomOf(Struct_80021F3C* o) {
    return o->unk60[0]->unk2C->unk8;
}

// 0x801122D0
// Spawns clams now and then, and moves them: each is flying with the wind (0), held on a kite's
// string (1), dropped (2), lying where it landed until it flies off (3), let go (4) or flying away (5)
void Struct_8011154C::fn_801122D0(float dt) {
    Struct_8004729C* otherScript;
    Struct_8004729C* script;
    const char* room = fn_roomOf(Struct_80023F8C::unk4);
    Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
    if (unk12A) {
        unk180 -= dt;
        if (unk180 < 0.0f) {
            unk180 = fn_random(Struct_8011154C_Settings::unk24, unk28);
            Struct_80021F3C* clam = world->fn_vt48("TMP_Clam", 0, room, false);
            Struct_8011154C_Entry170& e = unk170.fn_add();
            e.unk10 = 0;
            e.unk0 = clam;
            e.unk4 = fn_random(unk30, unk34);
            e.unkC = fn_random(unk38, unk3C);
            Struct_80104D88_Matrix m;
            Struct_80007C74 at(unk154 < 0.0f ? unk2C - 1.0f : 1.0f - unk2C, e.unkC, 0.0f);
            float angle = unk154 > 0.0f ? 1.5707964f : -1.5707964f;
            fn_setRotationY(m, angle);
            fn_setPos(m, at);
            fn_place(clam, m);
        }
    }
    for (int i = 0; i < (int)unk170.unk4; i++) {
        Struct_8011154C_Entry170& e = unk170[i];
        Struct_80021F3C* clam = fn_findObject(e.unk0);
        if (clam != 0 && clam->unk28 != 0) {
            Struct_800DC534* mover = static_cast<Struct_800DC534*>(clam->unk28);
            Struct_80007C74 p = fn_position(clam);
            if (e.unk10 == 0) {
                // Flying with the wind, unless a player has caught it
                if (!fn_801155C0(&e)) {
                    float lift = unk44 * (float)sin(0.5f * p.x + e.unkC);
                    Struct_80007C74 v(e.unk4 * fn_wind(), lift, 0.0f);
                    fn_push(mover, v * dt);
                    if (unk15C) {
                        Struct_80104D88_Matrix m;
                        float angle = unk154 > 0.0f ? 1.5707964f : -1.5707964f;
                        fn_setRotationY(m, angle);
                        fn_setPos(m, p);
                        fn_place(clam, m);
                    }
                    if (fabsf(p.x) > unk2C) {
                        fn_queueFree(world, clam);
                        unk170.fn_removeAt(i);
                        i--;
                    }
                }
            } else if (e.unk10 == 1) {
                // Held by a player: follows the kite's string
                Struct_80021F3C* holder = fn_getObject(e.unk14);
                Struct_800F8B90* kite = fn_kite(holder);
                Struct_80007C74 point = kite->fn_800FBF54(e.unk18);
                Struct_80007C74 dir = kite->fn_800FBF84(e.unk18);
                fn_push(mover, point - p);
                if (!fn_isZeroFlat(dir)) {
                    float turn = 0.017453292f * mover->fn_vtA8() * dt;
                    Struct_80104D88_Matrix m = fn_matrix(clam);
                    Struct_80007C74 axis(0.0f, 0.0f, 1.0f);
                    fn_801B82DC(&m.unk0, &Struct_80007C74(m.unk0.at),
                                &Struct_80007C74(dir.x, dir.y, 0.0f), &axis, turn);
                    RwMatrixOptimize(&m.unk0, 0);
                    fn_place(clam, m);
                }
            } else if (e.unk10 == 2) {
                // Dropped, falling to the floor (4: and lies there)
                float floor = 0.1f + fn_8019C608(Struct_80023F8C::unk4, p.x, p.z, -20.0f);
                if (p.y <= floor) {
                    fn_80115BF0(&e, clam);
                } else {
                    e.unk8 = e.unk8 - unk50 * dt;
                    Struct_80007C74 v(unk54 * fn_wind() + e.unk4, e.unk8, 0.0f);
                    Struct_80007C74 d = v * dt;
                    if (p.y + d.y < floor) {
                        d.y = floor - p.y;
                    }
                    fn_push(mover, d);
                    if (fn_801154E0(&p, clam)) {
                        fn_queueFree(world, clam);
                        unk170.fn_removeAt(i);
                        i--;
                    }
                }
            } else if (e.unk10 == 3) {
                // Flying away: a little while later it's swapped for a still one, and the script
                // told
                float floor = 0.1f + fn_8019C608(Struct_80023F8C::unk4, p.x, p.z, -20.0f);
                float jitter = 0.0f;
                float drop = floor - p.y;
                e.unk1C += dt;
                if (e.unk1C > unk5C) {
                    e.unk10 = 5;
                    e.unk8 = unk70;
                    e.unk4 = (float)cos(0.5235988f) * fn_random(unk30, unk34);
                    Struct_80021F3C* old = clam;
                    clam = world->fn_vt48("TMP_Clam", 0, room, false);
                    e.unk0 = clam;
                    fn_801172A8(clam, "TransferClamProperties", old);
                    fn_queueFree(world, old);
                    Struct_80104D88_Matrix m;
                    Struct_80104D88_Matrix tilt;
                    float angle = unk154 > 0.0f ? 1.5707964f : -1.5707964f;
                    fn_setRotationY(m, angle);
                    tilt.fn_identity();
                    float s = sin(-0.5235988f);
                    float c = cos(-0.5235988f);
                    tilt.unk0.up.z = s;
                    tilt.unk0.up.y = c;
                    tilt.unk0.at.z = c;
                    tilt.unk0.at.y = -s;
                    fn_800951F8(&tilt.unk0, &m.unk0);
                    fn_setPos(tilt, p);
                    fn_place(clam, tilt);
                    otherScript = clam->unk24;
                    script = Struct_80023F8C::unk4->unk24;
                    if (otherScript != 0 && script != 0) {
                        if (gmCallScript::BeginObject("OnClamFlyAway", &script->unk18,
                                                      script->fn_8004724C(), false)) {
                            gmCallScript::AddParamUser(otherScript->fn_8004724C());
                            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                            gmCallScript::End();
                        }
                    }
                } else if (e.unk1C > unk58) {
                    if (fn_random(0.0f, 1.0f) <
                        unk78 * ((e.unk1C - unk58) / (unk5C - unk58))) {
                        if (e.unk4 >= 0.0f) {
                            e.unk4 = -unk74;
                        } else {
                            e.unk4 = unk74;
                        }
                        jitter = e.unk4;
                    }
                }
                fn_push(mover, Struct_80007C74(jitter, drop, 0.0f));
                if (fn_801154E0(&p, clam)) {
                    fn_queueFree(world, clam);
                    unk170.fn_removeAt(i);
                    i--;
                }
            } else if (e.unk10 == 4) {
                // Dropped, falling to the floor (4: and lies there)
                float floor = 0.1f + fn_8019C608(Struct_80023F8C::unk4, p.x, p.z, -20.0f);
                if (p.y <= floor) {
                    fn_80115BF0(&e, clam);
                } else {
                    e.unk8 = e.unk8 - unk50 * dt;
                    Struct_80007C74 v(unk54 * fn_wind() + e.unk4, e.unk8, 0.0f);
                    Struct_80007C74 d = v * dt;
                    if (p.y + d.y < floor) {
                        d.y = floor - p.y;
                    }
                    fn_push(mover, d);
                    if (fn_801154E0(&p, clam)) {
                        fn_queueFree(world, clam);
                        unk170.fn_removeAt(i);
                        i--;
                    }
                }
            } else if (e.unk10 == 5) {
                // Lying still, carried along by the wind
                if (!fn_801155C0(&e)) {
                    Struct_80007C74 v(e.unk4 * fn_wind(), e.unk8, 0.0f);
                    fn_push(mover, v * dt);
                    if (unk15C) {
                        Struct_80104D88_Matrix m;
                        float angle = unk154 > 0.0f ? 1.5707964f : -1.5707964f;
                        fn_setRotationY(m, angle);
                        fn_setPos(m, p);
                        fn_place(clam, m);
                    }
                    if (fabsf(p.x) > unk2C || fn_801154E0(&p, clam)) {
                        fn_queueFree(world, clam);
                        unk170.fn_removeAt(i);
                        i--;
                    }
                }
            }
        } else {
            unk170.fn_removeAt(i);
            i--;
        }
    }
}

// The script part of o
static inline Struct_8004729C* fn_scriptOf(Struct_80021F3C* o) {
    return o->unk24;
}

// 0x80113984
// Spawns tumbleweeds now and then, and rolls them along (bouncing them off the floor and telling the
// script), tumbling the walkers they hit
void Struct_8011154C::fn_80113984(float dt) {
    Struct_8004729C* otherScript;
    Struct_8004729C* script;
    Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
    const char* room = Struct_80023F8C::unk4->unk60[0]->unk2C->unk8;
    if (unk12B) {
        unk194 -= dt;
        if (unk194 < 0.0f) {
            unk194 = fn_random(unk7C, unk80);
            Struct_80021F3C* t = world->fn_vt48("TMP_Tumbleweed", 0, room, false);
            Struct_8011154C_Entry184& e = unk184.fn_add();
            e.unk0 = t;
            e.unk10 = fn_random(unk84, unk88);
            e.unk4 = e.unk10;
            e.unkC = fn_random(unk94, unk98);
            e.unk8 = e.unkC;
            Struct_80104D88_Matrix m;
            Struct_80007C74 at(unk154 < 0.0f ? unk2C - 1.0f : 1.0f - unk2C, unk8C - 0.001f, 0.0f);
            float angle = unk154 > 0.0f ? 3.1415927f : 0.0f;
            fn_setRotationY(m, angle);
            fn_setPos(m, at);
            fn_place(t, m);
        }
    }
    float speedUp = 3.0f * dt;
    for (int i = 0; i < (int)unk184.unk4; i++) {
        Struct_8011154C_Entry184& e = unk184[i];
        Struct_80021F3C* t = fn_findObject(e.unk0);
        if (t != 0 && t->unk28 != 0) {
            Struct_800DC534* mover = static_cast<Struct_800DC534*>(t->unk28);
            Struct_80007C74 p = fn_position(t);
            // Speeds up to the speed it's to go at
            if (e.unk4 < 0.0f) {
                if (e.unk4 > -e.unk10) {
                    e.unk4 = e.unk4 - speedUp;
                }
            } else if (e.unk4 < e.unk10) {
                e.unk4 = e.unk4 + speedUp;
            }
            float lift = 0.0f;
            if (p.y < unk8C) {
                // On the floor: bounces
                lift = (0.001f + unk8C) - p.y;
                e.unk8 = unkA0 * fabsf(e.unk8);
                if (e.unk8 < e.unkC) {
                    e.unk8 = e.unkC;
                }
                otherScript = fn_scriptOf(t);
                script = fn_scriptOf(Struct_80023F8C::unk4);
                if (otherScript != 0 && script != 0) {
                    if (gmCallScript::BeginObject("OnTumbleweedBounce", &script->unk18,
                                                  script->fn_8004724C(), false)) {
                        gmCallScript::AddParamUser(otherScript->fn_8004724C());
                        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                        gmCallScript::End();
                    }
                }
            } else {
                e.unk8 = e.unk8 - dt * unk9C;
            }
            fn_push(mover, Struct_80007C74(e.unk4 * fn_wind() * dt, e.unk8 * dt + lift, 0.0f));
            if (unk15C) {
                Struct_80104D88_Matrix m;
                float angle = unk154 > 0.0f ? 3.1415927f : 0.0f;
                fn_setRotationY(m, angle);
                fn_setPos(m, p);
                fn_place(t, m);
            }
            // The walkers it runs into
            for (int j = 0; j < unk130; j++) {
                if (unk144[j]->fn_vt44() == 0x3A) {
                    float dx = unk134[j].x - p.x;
                    float dy = (0.2f + unk134[j].y) - p.y;
                    float dx2 = dx * dx;
                    float dy2 = dy * dy;
                    float dist = sqrtf(dx2 + dy2);
                    if (dist <= unkA4) {
                        Struct_800F6150* walker = (Struct_800F6150*)unk144[j]->unk34;
                        if (!walker->fn_800F8764()) {
                            walker->fn_800F84D0();
                        } else {
                            e.unk8 = e.unkC * unk90;
                            e.unk4 = e.unk4 / 100.0f;
                        }
                    }
                }
            }
            if (fabsf(p.x) > unk2C) {
                fn_queueFree(world, t);
                unk184.fn_removeAt(i);
                i--;
            }
        } else {
            unk184.fn_removeAt(i);
            i--;
        }
    }
}

// 0x80114458
// Moves the jellyfish: each picks a spot to drift to, goes there, and is taken off the world when
// it's blown out of sight
void Struct_8011154C::fn_80114458(float dt) {
    Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
    for (int i = 0; i < (int)unk198.unk4; i++) {
        Struct_8011154C_Entry198& e = unk198[i];
        Struct_80021F3C* j = fn_getObject(e.unk0);
        if (j != 0 && j->unk28 != 0) {
            Struct_800DC534* mover = static_cast<Struct_800DC534*>(j->unk28);
            Struct_80007C74 p = fn_position(j);
            if (fabsf(p.x) > unk2C) {
                fn_queueFree(world, j);
                unk198.fn_removeAt(i);
                i--;
            } else {
                e.unk14 -= dt;
                if (e.unk14 <= 0.0f) {
                    // Picks a new spot to drift to
                    e.unk14 = fn_random(unkB4, unkB8);
                    e.unk18 = Struct_80007C74(fn_random(-unkC0, unkC0), fn_random(-unkC4, unkC4), 0.0f);
                    e.unk18.y = fn_clamp(p.y + e.unk18.y, unkAC, unkB0) - p.y;
                }
                Struct_80007C74 d(0.0f, 0.0f, 0.0f);
                fn_setNormalized(d, e.unk18 - e.unk8);
                d *= dt * unkBC;
                e.unk8 += d;
                Struct_80007C74 v(unkA8 * fn_wind(), 0.0f, 0.0f);
                const Struct_80007C74& drift = v * dt;
                fn_push(mover, drift + d);
                Struct_80007C74 target(p.x + e.unk4, p.y, 0.0f);
                mover->fn_vt84(&target);
                mover->fn_vt54(1);
            }
        } else {
            unk198.fn_removeAt(i);
            i--;
        }
    }
}

// 0x80114A8C
// Takes the objects off the world once their time is up
void Struct_8011154C::fn_80114A8C(float dt) {
    Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
    for (int i = 0; i < (int)unk1A8.unk4; i++) {
        Struct_8011154C_Entry1A8& e = unk1A8[i];
        Struct_80021F3C* o = fn_getObject(e.unk0);
        if (o != 0) {
            e.unk4 -= dt;
            if (e.unk4 < 0.0f) {
                fn_queueFree(world, o);
                unk1A8.fn_removeAt(i);
                i--;
            }
        } else {
            unk1A8.fn_removeAt(i);
            i--;
        }
    }
}

// 0x80114C70
// Spawns debris now and then, and blows it along (turning it round when the wind turns)
void Struct_8011154C::fn_80114C70(float dt) {
    Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
    const char* room = Struct_80023F8C::unk4->unk60[0]->unk2C->unk8;
    if (unk129) {
        unk1C8 -= dt;
        if (unk1C8 < 0.0f) {
            unk1C8 = fn_random(unkDC, unkE0);
            Struct_80021F3C* d = world->fn_vt48("TMP_Debris", 0, room, false);
            Struct_8011154C_Entry1B8& e = unk1B8.fn_add();
            e.unk0 = d;
            e.unk4 = fn_random(unkE4, unkE8);
            float y = fn_random(unkEC, unkF0);
            float z = fn_random(-1.0f, 1.0f);
            Struct_80007C74 at(1.0f - unk2C, y, z);
            float angle = 3.1415927f;
            if (unk154 < 0.0f) {
                angle = 0.0f;
                at.x = -at.x;
                e.unk4 = -e.unk4;
            }
            Struct_80007C74 scale;
            fn_80094F10(&d->unk6C->unk10, &scale);
            Struct_80104D88_Matrix m;
            m.fn_identity();
            fn_setScale(m, scale);
            fn_rotateY(m, angle);
            fn_setPos(m, at);
            fn_place(d, m);
        }
    }
    for (int i = 0; i < (int)unk1B8.unk4; i++) {
        Struct_8011154C_Entry1B8& e = unk1B8[i];
        Struct_80021F3C* d = fn_findObject(e.unk0);
        if (d != 0) {
            Struct_80104D88_Matrix m = fn_matrix(d);
            Struct_80007C74 p = m.unk0.pos;
            p.x += dt * (unkF4 * fn_wind() + e.unk4);
            // The wind has turned: the debris turns round
            if ((fn_wind() > 0.0f && e.unk4 <= 0.0f) ||
                (fn_wind() <= 0.0f && e.unk4 > 0.0f)) {
                Struct_80007C74 scale;
                fn_80094F10(&m.unk0, &scale);
                e.unk4 = -e.unk4;
                m.fn_identity();
                fn_setScale(m, scale);
                float angle = fn_wind() < 0.0f ? 0.0f : 3.1415927f;
                fn_rotateY(m, angle);
            }
            fn_setPos(m, p);
            fn_place(d, m);
            if (fabsf(p.x) > unk2C) {
                fn_queueFree(world, d);
                unk1B8.fn_removeAt(i);
                i--;
            }
        } else {
            unk1B8.fn_removeAt(i);
            i--;
        }
    }
}

// 0x801154D4
// Switches it on
bool Struct_8011154C::fn_vt14() {
    return true;
}

// 0x801154DC
// Does nothing
void Struct_8011154C::fn_vt18() {
}

// 0x801154E0
// Whether a walker is near enough under the clam o at pos to have caught it (and tells the script)
bool Struct_8011154C::fn_801154E0(const Struct_80007C74* pos, Struct_80021F3C* o) {
    for (int i = 0; i < unk130; i++) {
        if (unk144[i]->fn_vt44() == 0x3A) {
            const Struct_80007C74& p = unk134[i];
            if (1.3f + p.y > pos->y && fabsf(p.x - pos->x) < 0.3f) {
                fn_801172A8(unk144[i], "OnCollectClam", o);
                return true;
            }
        }
    }
    return false;
}

// 0x801155C0
// Whether a kite is near enough to the clam e to carry it off: if so, swaps the clam for a still one
// and holds it on the kite
bool Struct_8011154C::fn_801155C0(Struct_8011154C_Entry170* e) {
    Struct_80021F3C* clam = fn_getObject(e->unk0);
    Struct_80007C74 p = fn_position(clam);
    int found = -1;
    for (int i = 0; i < unk130; i++) {
        if (unk144[i]->fn_vt44() == 0x3B) {
            const Struct_80007C74& at = unk134[i];
            Struct_80007C74 d(at.x - p.x, at.y + fn_kite(unk144[i])->unk588 - p.y, 0.0f);
            if (sqrtf(d.x * d.x + d.y * d.y) <= unk40) {
                Struct_800F8B90* kite = fn_kite(unk144[i]);
                if (kite->unk560 == 0 && fn_takeClam(kite)) {
                    found = i;
                    break;
                }
            }
        }
    }
    if (found >= 0) {
        Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
        const char* room = Struct_80023F8C::unk4->unk60[0]->unk2C->unk8;
        e->unk10 = 1;
        e->unk14 = unk144[found]->unk58;
        Struct_80021F3C* still = world->fn_vt48("TMP_ClamStill", 0, room, false);
        e->unk0 = still;
        fn_801172A8(still, "TransferClamProperties", clam);
        fn_queueFree(world, clam);
        Struct_800F8B90* kite = fn_kite(fn_getObject(e->unk14));
        e->unk18 = kite->unk64C - 1;
        Struct_80007C74 point = kite->fn_800FBF54(e->unk18);
        const Struct_80007C74& dir = kite->fn_800FBF84(e->unk18);
        Struct_80007C74 heading(dir.x, dir.y, 0.0f);
        if (fn_isZeroFlat(dir)) {
            heading = Struct_80007C74(1.0f, 0.0f, 0.0f);
        } else {
            fn_normalize(heading);
        }
        Struct_80104D88_Matrix m;
        fn_800941A4(reinterpret_cast<Struct_80007BC8*>(&m), &point, &(point + heading),
                    &Struct_80007C74(0.0f, 1.0f, 0.0f));
        fn_setPos(m, point);
        fn_place(still, m);
        fn_80117528(fn_getObject(e->unk14), "OnGrabClam", still, &point.x);
        return true;
    }
    return false;
}

// 0x80115BF0
// Sends the clam e to the landed state (3) and tells the script
void Struct_8011154C::fn_80115BF0(Struct_8011154C_Entry170* e, Struct_80021F3C* clam) {
    e->unk10 = 3;
    e->unk1C = 0.0f;
    {
        Struct_8004729C* otherScript = clam->unk24;
        Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
        if (otherScript != 0 && script != 0) {
            if (gmCallScript::BeginObject("OnClamLand", &script->unk18, script->fn_8004724C(), false)) {
                gmCallScript::AddParamUser(otherScript->fn_8004724C());
                gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                gmCallScript::End();
            }
        }
    }
}

// 0x80115E84
// A walker o has done with the clams it holds: they're dropped (landed) or fly off (not landed)
void Struct_8011154C::fn_80115E84(Struct_80021F3C* o, bool landed, float dt) {
    if (o == 0) {
        return;
    }
    Struct_8004729C* otherScript;
    Struct_8004729C* script;
    for (int i = 0; i < (int)unk170.unk4; i++) {
        Struct_8011154C_Entry170& e = unk170[i];
        if (e.unk10 == 1 && e.unk14 == o->unk58) {
            Struct_80021F3C* clam = fn_getObject(e.unk0);
            if (clam != 0) {
                if (landed) {
                    e.unk10 = 4;
                    e.unk4 = fn_random(-unk48, unk48);
                    e.unk8 = fn_random(unk64, unk68);
                } else {
                    e.unk10 = 2;
                    e.unk8 = 3.0f * (4 - e.unk18);
                    float extra = 0.0f;
                    float x = fn_position(o).x;
                    if (x < unkF8) {
                        extra = unk4C * (unkF8 - x);
                    } else if (x > unkFC) {
                        extra = unk4C * (x - unkFC);
                    }
                    e.unk4 = dt * (unk48 + extra);
                    otherScript = clam->unk24;
                    script = Struct_80023F8C::unk4->unk24;
                    if (otherScript != 0 && script != 0) {
                        if (gmCallScript::BeginObject("OnClamDropped", &script->unk18, script->fn_8004724C(), false)) {
                            gmCallScript::AddParamUser(otherScript->fn_8004724C());
                            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                            gmCallScript::End();
                        }
                    }
                }
            } else {
                unk170.fn_removeAt(i);
                i--;
            }
        }
    }
}

// 0x80116350
// Whether a tumbleweed is upwind of pos and within reach of it
bool Struct_8011154C::fn_80116350(const float* pos, float radius) {
    float wind = fn_wind();
    for (int i = 0; i < (int)unk184.unk4; i++) {
        Struct_80021F3C* t = fn_getObject(unk184[i].unk0);
        if (t != 0) {
            float x = fn_position(t).x;
            if (((wind < 0.0f && x >= pos[0]) || (wind >= 0.0f && x < pos[0])) &&
                fabsf(x - pos[0]) < unkA4 + radius) {
                return true;
            }
        }
    }
    return false;
}

// 0x80116450
// Moves pos to the clam (dropped or flying away) nearest it along x; whether there is one
bool Struct_8011154C::fn_80116450(float* pos) {
    float nearest = 1000.0f;
    Struct_80007C74 from(pos[0], pos[1], pos[2]);
    for (int i = 0; i < (int)unk170.unk4; i++) {
        Struct_8011154C_Entry170& e = unk170[i];
        if (e.unk10 == 2 || e.unk10 == 3) {
            Struct_80021F3C* clam = fn_getObject(e.unk0);
            if (clam != 0) {
                Struct_80007C74 p = fn_position(clam);
                float d = fabsf(from.x - p.x);
                if (d < nearest) {
                    pos[0] = p.x;
                    nearest = d;
                    pos[1] = p.y;
                    pos[2] = p.z;
                }
            }
        }
    }
    return nearest < 999.0f;
}

// Makes a jellyfish at pos, swimming at speed
// 0x80116518
void Struct_8011154C::fn_80116518(Struct_80007C74* pos, float speed) {
    if (unk128) {
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        Struct_8006E550* room;
        Struct_8005DF84* world = o->unk50;
        room = o->unk60[0];
        Struct_80021F3C* j = world->fn_vt48("TMP_Jellyfish", 0, room->unk2C->unk8, false);
        Struct_8011154C_Entry198& e = unk198.fn_add();
        e.unk0 = j;
        e.unk4 = speed;
        e.unk8.x = e.unk8.y = e.unk8.z = 0.0f;
        e.unk14 = 0.0f;
        e.unk18.x = e.unk18.y = e.unk18.z = 0.0f;
        Struct_80007C74 scale;
        fn_80094F10(&j->unk6C->unk10, &scale);
        Struct_80104D88_Matrix m;
        m.fn_identity();
        fn_setScale(m, scale);
        fn_setPos(m, *pos);
        world->fn_8005F8B8(j, room, &m.unk0);
        Struct_800DC534* mover = static_cast<Struct_800DC534*>(j->unk28);
        mover->fn_vt8C(fabsf(e.unk4));
    }
}

// The object the script function is called on
static inline Struct_80021F3C* fn_thisObject(gmThread* a_thread) {
    return (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
}

// The manager part of the object the script function is called on (0 if it isn't one)
static inline Struct_8011154C* fn_manager(gmThread* a_thread) {
    Struct_80021F3C* o = fn_thisObject(a_thread);
    if (o != 0 && o->fn_vt44() == 0x3C) {
        return static_cast<Struct_8011154C*>(o->unk34);
    }
    return 0;
}

// 0x80116720
// TW_ManagerCreateJellyfish(position, speed): makes a jellyfish
int fn_80116720(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, pos, 0);
    GM_CHECK_FLOAT_PARAM(speed, 1);
    Struct_8011154C* manager = fn_manager(a_thread);
    if (manager != 0) {
        manager->fn_80116518(pos, speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116854
// TW_ManagerEnableJellyfish(on)
int fn_80116854(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_8011154C* manager = fn_manager(a_thread);
    if (manager != 0) {
        manager->unk128 = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116924
// TW_ManagerEnableDebris(on)
int fn_80116924(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_8011154C* manager = fn_manager(a_thread);
    if (manager != 0) {
        manager->unk129 = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801169F4
// TW_ManagerEnableClams(on)
int fn_801169F4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_8011154C* manager = fn_manager(a_thread);
    if (manager != 0) {
        manager->unk12A = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116AC4
// TW_ManagerEnableTumbleweed(on)
int fn_80116AC4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_8011154C* manager = fn_manager(a_thread);
    if (manager != 0) {
        manager->unk12B = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116B94
// TW_ManagerEnableWindChange(on)
int fn_80116B94(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_8011154C* manager = fn_manager(a_thread);
    if (manager != 0) {
        manager->unk12C = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116C64
// TW_ManagerGetWindVelocity(): the wind, with the gust on it
int fn_80116C64(gmThread* a_thread) {
    Struct_8011154C* manager = fn_manager(a_thread);
    if (manager != 0) {
        a_thread->PushFloat(manager->fn_wind());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Takes all of the manager's clams off the world
static inline void fn_destroyClams(Struct_8011154C* manager) {
    for (int i = 0; i < (int)manager->unk170.unk4; i++) {
        Struct_80021F3C* clam = fn_getObject(manager->unk170[i].unk0);
        if (clam != 0) {
            fn_queueFree(lbl_804E67C8, clam);
        }
    }
    manager->unk170.fn_resize(0);
}

// 0x80116D50
// TW_DestroyAllClams(): takes all the clams off the world
int fn_80116D50(gmThread* a_thread) {
    Struct_8011154C* manager = fn_manager(a_thread);
    if (manager != 0) {
        fn_destroyClams(manager);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116EF8
// Makes the scripts' functions for the tumbleweed manager known to the machine
void fn_80116EF8(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039BC48, 8);
}

// The scripts' functions for the manager (registered by fn_80116EF8)
gmFunctionEntry lbl_8039BC48[] = {
    {"TW_ManagerCreateJellyfish", fn_80116720},
    {"TW_ManagerEnableJellyfish", fn_80116854},
    {"TW_ManagerEnableDebris", fn_80116924},
    {"TW_ManagerEnableClams", fn_801169F4},
    {"TW_ManagerEnableTumbleweed", fn_80116AC4},
    {"TW_ManagerEnableWindChange", fn_80116B94},
    {"TW_ManagerGetWindVelocity", fn_80116C64},
    {"TW_DestroyAllClams", fn_80116D50},
};
