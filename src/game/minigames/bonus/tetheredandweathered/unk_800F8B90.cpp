// Tethered & Weathered: The kite's behaviour part: a kite on its rope that a walker holds, steered
// by a pad or by itself (turning, firing and dropping what it carries), swinging, crashing, getting
// zapped and carried, with a string of points that trails behind it and the effect that draws it;
// and the scripts' functions for switching its control, its scripted state, and the change over.
// The file name and the names in it are made up.
// NON-MATCHING: 11 functions
#include "game/minigames/bonus/tetheredandweathered/unk_800F8B90.h"
#include "game/effects/unk_800A6FC4.h"
#include "game/system/unk_800CB2A0.h"
#include "game/objects/unk_800DC2D4.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F5B18.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/minigames/bonus/tetheredandweathered/unk_8011154C.h"
#include "game/unk_ids.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/input/unk_8006FB30.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "engine/files/unk_80063AFC.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

extern "C" {
RwMatrix* RwFrameGetLTM(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int combine);
}

// unk_8004FBA0.cpp: v's length, and v made a unit long (giving how long it was)
float fn_80051E04(const Struct_80007C74& v);
float fn_80051B94(Struct_80007C74* v);

// Registers the scripts' functions for the kite
void fn_800FCB30(gmMachine* a_machine);

// A flag of the effects (unk_800A6FC4.cpp)
extern signed char lbl_804E6938;

// How fast the kite's flapping settles
float lbl_804E5868 = 0.5f;
unsigned int lbl_804E586C = 4;

// What the kite is made from: its data's own part, after what every object's has
struct Struct_800F8DBC_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x7C];
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ float unkF8;
    /* 0xFC */ float unkFC;
    /* 0x100 */ float unk100;
    /* 0x104 */ float unk104;
    /* 0x108 */ float unk108;
    /* 0x10C */ float unk10C;
    /* 0x110 */ float unk110;
    /* 0x114 */ float unk114;
    /* 0x118 */ float unk118;
    /* 0x11C */ float unk11C;
    /* 0x120 */ float unk120;
    /* 0x124 */ float unk124;
    /* 0x128 */ float unk128;
    /* 0x12C */ float unk12C;
    /* 0x130 */ int unk130;
    /* 0x134 */ float unk134;
    /* 0x138 */ float unk138;
    /* 0x13C */ float unk13C;
    /* 0x140 */ int unk140;
    /* 0x144 */ int unk144;
    /* 0x148 */ float unk148;
    /* 0x14C */ float unk14C;
    /* 0x150 */ float unk150;
    /* 0x154 */ float unk154;
    /* 0x158 */ const char* unk158;
    /* 0x15C */ float unk15C;
    /* 0x160 */ float unk160;
    /* 0x164 */ float unk164;
    /* 0x168 */ float unk168;
    /* 0x16C */ float unk16C;
    /* 0x170 */ float unk170;
};

// Whether the button on the pad was pressed this frame
static inline bool fn_pressed(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    unsigned char bit = pad->unkC != 0 ? pad->unkC[button] : button;
    unsigned int mask = 1 << bit;
    return (pad->unk18 & mask) != 0 && (pad->unk14 & mask) == 0;
}

static inline void fn_zero(Struct_80007C74& v) {
    // NON-MATCHING: first draft
    v.x = v.y = v.z = 0.0f;
}

// The sign of x (0 if it's 0)
static inline float fn_sign(float x) {
    // NON-MATCHING: first draft
    float sign = 0.0f;
    if (x > sign) {
        sign = 1.0f;
    } else if (x < -0.0f) {
        sign = -1.0f;
    }
    return sign;
}

// The wind (negative to the left): what always blows, and what the gust adds to it
static inline float fn_wind(Struct_8011154C* wind) {
    // NON-MATCHING: first draft
    if (wind->unk154 < 0.0f) {
        return wind->unk154 - wind->unk16C * wind->unk164;
    }
    return wind->unk154 + wind->unk16C * wind->unk164;
}

// The manager part (which has the wind) of the object the kite's data names
static inline Struct_8011154C* fn_windPart(Struct_80021F3C* kite) {
    // NON-MATCHING: first draft
    return static_cast<Struct_8011154C*>(fn_getObject(static_cast<Struct_800F5B18*>(kite)->unk98)->unk34);
}

// A matrix as its words
struct Struct_800F8B90_Words {
    /* 0x00 */ float unk0[16];
};

// Copies a matrix whole
static inline void fn_copyMatrix(RwMatrix* out, const RwMatrix& m) {
    // NON-MATCHING: first draft
    *reinterpret_cast<Struct_800F8B90_Words*>(out) = reinterpret_cast<const Struct_800F8B90_Words&>(m);
}

// Scales the axes of m
static inline void fn_scaleAxes(RwMatrix& m, const Struct_80007C74& scale) {
    // NON-MATCHING: first draft
    m.unk0.x *= scale.x;
    m.unk0.y *= scale.x;
    m.unk0.z *= scale.x;
    m.unk10.x *= scale.y;
    m.unk10.y *= scale.y;
    m.unk10.z *= scale.y;
    m.unk20.x *= scale.z;
    m.unk20.y *= scale.z;
    m.unk20.z *= scale.z;
}

// 0x800FCC58
// Makes m the rotation by angle about the x axis (about its up and at axes)
inline void fn_800FCC58(RwMatrix* m, float angle) {
    fn_identity(m);
    float s = sin(angle);
    float c = cos(angle);
    m->unk10.y = c;
    m->unk20.z = c;
    m->unk10.z = s;
    m->unk20.y = -s;
}

// How fast a wind takes it along: the harder it blows and the more it's tilted, the faster
inline float Struct_800F8B90::fn_windSpeed(float wind) {
    // NON-MATCHING: first draft
    return wind * (unk604 * fabsf((float)sin(unk53C)) + unk608) * fabsf(wind);
}

// Turns a flying movement part to dir
static inline void fn_turnTo(Struct_800DC534* mover, const Struct_80007C74& dir) {
    // NON-MATCHING: first draft
    mover->fn_vt84(&dir);
}

// 0x800F8B90
Struct_800F8B90::Struct_800F8B90() {
    unk538 = 0.0f;
    unk53C = 0.0f;
    unk540 = 1.0f;
    unk544 = 1.0f;
    unk558 = 0.0f;
    unk548 = false;
    unk54C.x = unk54C.y = unk54C.z = 0.0f;
    unk64C = 0;
    unk668 = 0;
    unk66C = 0;
    unk560 = 0;
    unk55C = true;
    unk68C = 0.0f;
    unk520.z = 0.0f;
    unk520.y = 0.0f;
    unk520.x = 0.0f;
    unk51C = 0.0f;
    unk52C.z = 0.0f;
    unk52C.y = 0.0f;
    unk52C.x = 0.0f;
    unk564 = 0.0f;
    unk650 = 0.0f;
    unk568 = 0;
    unk56C.z = 0.0f;
    unk56C.y = 0.0f;
    unk56C.x = 0.0f;
    unk578 = 0;
    unk57C = 0;
    unk580 = 0;
    unk58C.x = 1.0f;
    unk58C.y = 1.0f;
    unk58C.z = 1.0f;
    unk598 = 0.0f;
    unk59C = 0.0f;
    unk5A0 = 0.0f;
    unk5A4 = 0.25f;
    unk5A8 = 0.25f;
    fn_identity(&unk5B0.unk0);
    unk584 = 0.0f;
    unk588 = 0.0f;
    unk684 = false;
    unk688 = 0.0f;
}

// 0x800F8D20
Struct_800F8B90::~Struct_800F8B90() {
}

// 0x800F8DBC
// The part for o, set up from its data
Struct_800F8B90* fn_800F8DBC(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_800F8DBC_Data* d = static_cast<Struct_800F8DBC_Data*>(data);
    Struct_800F8B90* p = (Struct_800F8B90*)fn_800959F4(sizeof(Struct_800F8B90), 0);
    new (p) Struct_800F8B90;
    p->fn_vt10(o);
    p->fn_800BEBE8(reinterpret_cast<Struct_800BEBE8_Data*>(data), true);
    p->unk584 = d->unkDC;
    p->unk588 = d->unkE0;
    p->unk5F0 = 0.017453292f * d->unkE4;
    p->unk5F4 = 0.017453292f * d->unkE8;
    p->unk5F8 = 0.017453292f * d->unkEC;
    p->unk5FC = 0.017453292f * d->unkF0;
    p->unk600 = d->unkF4;
    p->unk604 = d->unkF8;
    p->unk608 = d->unkFC;
    p->unk60C = d->unk100;
    p->unk610 = d->unk104;
    p->unk614 = d->unk108;
    p->unk618 = d->unk10C;
    p->unk61C = d->unk110;
    p->unk620 = d->unk114;
    p->unk624 = d->unk118;
    p->unk628 = d->unk11C;
    p->unk62C = d->unk120;
    p->unk630 = d->unk124;
    p->unk634 = d->unk128;
    p->unk638 = d->unk12C;
    p->unk63C = d->unk130;
    p->unk640 = d->unk134;
    p->unk644 = d->unk138;
    p->unk648 = d->unk13C;
    p->unk654 = d->unk140;
    p->unk66C = d->unk144;
    p->unk670 = d->unk148;
    p->unk674 = d->unk14C;
    p->unk678 = d->unk150;
    p->unk67C = d->unk154;
    p->unk680 = d->unk158;
    p->unk690 = d->unk15C;
    p->unk694 = d->unk160;
    p->unk698 = d->unk164;
    p->unk69C = d->unk168;
    p->unk6A0 = d->unk16C;
    p->unk6A4 = d->unk170;
    for (int i = 0; i < p->unk66C; i++) {
        p->unk658.fn_add();
        fn_zero(p->unk658.unk0[i].unk0);
        fn_zero(p->unk658.unk0[i].unkC);
    }
    fn_800FCB30(lbl_804E6770);
    return p;
}

// 0x800F9038
// Switches it on: finds the effect that draws its string, and puts all the string's points at the
// kite
bool Struct_800F8B90::fn_vt14() {
    bool on = Struct_800BE874::fn_vt14();
    if (unk680 != 0) {
        Struct_8006784C* res = fn_8006784C(unk680);
        if (res != 0) {
            unk668 = static_cast<Struct_800A76D8*>(res->fn_80067BF0());
            if (unk668 != 0) {
                unk668->fn_800A752C(1);
            }
        }
    }
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_80007C74 pos(o->unk6C->unk10.unk30);
    for (int i = unk66C - 1; i >= 0; i--) {
        unk658[i].unk0 = pos;
    }
    unk688 = 57.295776f * static_cast<Struct_800DC534*>(Struct_80023F8C::unk4->unk28)->unkE0;
    return on;
}

// 0x800F91E4
// Steps it on by dt: flies it where the wind and its tilt take it (keeping it on the rope, and
// drifting about), lets it fall when it's too low, brings it back to the walker and off it again,
// folds and unfolds its model, and plays its animations
void Struct_800F8B90::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(Struct_80023F8C::unk4->unk28);
    mover->unkE0 = 0.017453292f * unk688;
    if (!Struct_80023F8C::unk4->unk2C->unk18) {
        // Out of the collision world, its collision object follows the frame
        Struct_80031DC8_Pos at = mover->fn_vt78();
        RwFrame* frame = Struct_80023F8C::unk4->unk6C;
        Struct_80009DAC* collidable = Struct_80023F8C::unk4->unk2C->unk14;
        Struct_80007C74 offset(frame->unk10.unk30.x - at.x, frame->unk10.unk30.y - at.y,
                               frame->unk10.unk30.z - at.z);
        if (collidable != 0) {
            collidable->unk18 = offset;
        }
    }
    fn_800FAC40(dt);
    bool turn = false;
    if (unk560 == 1) {
        fn_800FC524(dt);
        return;
    }
    if (unk55C && unk560 == 0) {
        fn_800FB2C4(&turn, dt);
    }
    Struct_80021F3C* model = fn_getObject(unk580);
    if (model != 0) {
        Struct_80031DC8_Matrix m = model->fn_matrix();
        fn_80094B58((Struct_80007BC8*)&m, 0);
        fn_scaleAxes(m, unk58C);
        m.unkC &= ~0x20000;
        RwFrameTransform(model->unk6C, &m, 0);
    }
    Struct_800F5B18* self = static_cast<Struct_800F5B18*>(Struct_80023F8C::unk4);
    Struct_8001DA18* anim = self->unk30;
    Struct_8011154C* wind = fn_windPart(self);
    Struct_80021F3C* walker = fn_getObject(self->unk9C);
    Struct_800F6150* walkerPart = static_cast<Struct_800F6150*>(walker->unk34);
    RwMatrix* ltm = RwFrameGetLTM(self->unk6C);
    Struct_80007C74 pos(ltm->unk30);
    Struct_80007C74 walkerPos(RwFrameGetLTM(walker->unk6C)->unk30);
    if (unk560 == 0 || unk560 == 2) {
        // Flying: it turns to where it's to face (telling the script whether that's into the wind)
        float blow = fn_wind(fn_windPart(self));
        float blowWay = fn_sign(blow);
        float way = fn_sign(ltm->unk20.x);
        bool against = way != blowWay;
        if (turn && unk544 != unk540) {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(self->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnChangeDir", &script->unk18,
                                                         script->fn_8004724C())) {
                gmCallScript::AddParamInt(against);
                gmCallScript::Thread()->m_user = (int)self;
                gmCallScript::End();
            }
            unk540 = unk544;
        }
        if (unk540 != way) {
            fn_turnTo(mover, Struct_80007C74(0.01f * unk540, (float)sin(unk53C), (float)cos(unk53C)));
        } else {
            fn_turnTo(mover, Struct_80007C74(unk540 * ((float)cos(unk5F0) * (float)cos(unk53C)),
                                             (float)sin(unk53C), (float)sin(unk5F0)));
        }
        mover->fn_vt64(1);
        mover->fn_vt54(2);
        // The wind takes it along, and lifts it by how it's tilted. With the rope as long as it goes
        // it's swung up (or down) round the walker instead.
        Struct_80007C74 start(pos);
        pos.x = start.x - unk520.x;
        pos.y = start.y - unk520.y;
        pos.z = start.z - unk520.z;
        float speed = fn_windSpeed(blow);
        float along;
        float climb;
        if (unk548 && against && unk560 == 0) {
            float angle = atan(fabsf((pos.y - walkerPos.y) / (pos.x - walkerPos.x)));
            climb = fabsf(speed);
            if (unk53C < 0.0f) {
                climb = -climb;
            }
            along = speed * (float)sin(angle);
        } else {
            along = speed;
            climb = unk60C * (((float)cos(unk53C) - 1.0f) - unk618);
        }
        pos.x += along * dt;
        float ease = 0.2f * fabsf(unk538 - climb);
        fn_800FCFA0(&unk538, climb, lbl_804E5868 > ease ? lbl_804E5868 : ease);
        pos.y += unk538 * dt;
        // The push it was given wears off
        pos += unk56C * dt;
        float push = fn_80051E04(unk56C);
        float drag = dt * unk638;
        if (drag >= push) {
            unk56C.x = unk56C.y = unk56C.z = 0.0f;
        } else {
            unk56C -= unk56C * (drag / push);
        }
        // Keeps it on the rope
        Struct_80007C74 away = pos - walkerPos;
        float dist = fn_80051B94(&away);
        if (0.2f + dist > unk600) {
            unk548 = true;
        } else {
            unk548 = false;
        }
        if (dist > unk600) {
            pos = walkerPos + away * unk600;
        }
        // Drifts to another place now and then, the more the harder the wind blows
        unk51C -= dt;
        if (unk51C <= 0.0f) {
            unk51C = fn_randRange(unk61C, unk620);
            float reach = unk624 * fabsf(blow);
            unk52C = Struct_80007C74(fn_randRange(-reach, reach), fn_randRange(-reach, reach), 0.0f);
        }
        Struct_80007C74 drift = unk52C - unk520;
        float left = fn_80051B94(&drift);
        float step = unk628 * (dt * fabsf(blow));
        if (step > left) {
            step = left;
        }
        drift *= step;
        unk520 += drift;
        pos += unk520;
        // It stays above the walker
        float lowest = walkerPos.y - 0.01f;
        pos.y = pos.y > lowest ? pos.y : lowest;
        fn_800FC4BC(pos - start);
        if (unk560 == 0 && pos.y < fn_80111B90(Struct_80023F8C::unk4, &pos.x) + unk610) {
            // Too near the ground: it falls
            unk560 = 3;
            fn_800FBBB8(true);
            unk54C.x = unk54C.y = unk54C.z = 0.0f;
            unk62C = 0.0f;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(self->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnMinimumHeight", &script->unk18,
                                                         script->fn_8004724C())) {
                gmCallScript::Thread()->m_user = (int)self;
                gmCallScript::End();
            }
        }
    }
    if (unk560 == 3) {
        // Falling: its model folds up (at once when it's on something)
        Struct_80009DAC* ground = Struct_80023F8C::unk4->unk2C->unk14->unk78;
        if (model != 0) {
            Struct_80031DC8_Matrix m;
            m.unkC = 0;
            fn_copyMatrix(&m, model->fn_matrix());
            Struct_80007C74 scale;
            fn_80094F10(&m, &scale);
            fn_80094B58((Struct_80007BC8*)&m, 0);
            float size = fn_80051B94(&scale) - dt * unk584;
            if (size < 0.001f || ground != 0) {
                size = 0.001f;
            }
            scale *= size;
            fn_scaleAxes(m, scale);
            m.unkC &= ~0x20000;
            RwFrameTransform(model->unk6C, &m, 0);
        }
        if (ground != 0 || pos.y <= unk614) {
            unk560 = 4;
            fn_800FBBB8(true);
            Struct_8004729C* script = static_cast<Struct_8004729C*>(self->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnCrashed", &script->unk18,
                                                         script->fn_8004724C())) {
                gmCallScript::Thread()->m_user = (int)self;
                gmCallScript::End();
            }
        } else {
            unk62C += dt;
            if (unk62C > unk630) {
                unk54C.y -= dt * unk648;
                fn_800FC4BC(unk54C * dt);
            }
            // It levels out
            if (unk53C < 0.0f) {
                unk53C += unk5FC * dt;
                if (unk53C > 0.0f) {
                    unk53C = 0.0f;
                }
            } else if (unk53C > 0.0f) {
                unk53C -= unk5FC * dt;
                if (unk53C < 0.0f) {
                    unk53C = 0.0f;
                }
            }
            if (mover->fn_vt80()->x < 0.0f) {
                unk544 = unk540 = -1.0f;
            } else {
                unk544 = unk540 = 1.0f;
            }
            fn_turnTo(mover, Struct_80007C74(unk540 * ((float)cos(0.1f) * (float)cos(unk53C)),
                                             (float)sin(unk53C), (float)sin(0.1f)));
            mover->fn_vt64(1);
            mover->fn_vt54(2);
        }
    }
    if (unk560 == 4) {
        // Crashed: out of the collision world, and back to the walker
        self->unk2C->fn_vt20(false);
        unk56C.x = unk56C.y = unk56C.z = 0.0f;
        unk560 = 5;
    }
    if ((unk560 == 5 || unk560 == 8) && fn_800FC028() && unk560 == 8) {
        unk684 = true;
    }
    if (unk560 == 6) {
        // Carried: it's put on the walker's bone
        if (walker->unk30 != 0) {
            Struct_8001DA18* walkerAnim = walker->unk30;
            if (walkerAnim != 0) {
                if (unk57C <= 0) {
                    if (self->unk3C != 0) {
                        unk57C = self->unk3C->fn_8002D820(self->unk88.fn_80069074());
                    }
                }
                float x;
                float y;
                float z;
                float tilt;
                if (walkerPart->unk528 >= 0) {
                    Struct_80007C74 bone = walkerAnim->fn_8002B0CC(walkerPart->unk528, false);
                    x = bone.x;
                    y = bone.y;
                    z = bone.z;
                    tilt = walkerAnim->fn_8002B0CC(walkerPart->unk528, true).z;
                } else {
                    tilt = z = y = x = 0.0f;
                }
                Struct_80031DC8_Matrix m = self->fn_matrix();
                fn_copyMatrix(&m, walker->fn_matrix());
                Struct_80031DC8_Matrix turned;
                turned.unkC = 0;
                fn_800FCC58(&turned, tilt);
                fn_800953D0(&m, &turned);
                m.unk30.x = x;
                m.unk30.y = y;
                m.unk30.z = z;
                m.unkC &= ~0x20000;
                RwFrameTransform(self->unk6C, &m, 0);
            }
        }
        mover->fn_vt54(0);
    }
    if (unk560 == 7) {
        // Flying off: up and with the wind, until it's slowed down or at the rope's end
        float blow = fn_wind(wind);
        float speed = fn_windSpeed(blow);
        unk54C.y -= dt * unk648;
        unk54C.x = speed;
        Struct_80007C74 away = pos - walkerPos;
        float dist = fn_80051B94(&away);
        if (unk54C.y <= 0.0f || 0.2f + dist >= unk600) {
            unk560 = 0;
            unk520.x = unk520.y = unk520.z = 0.0f;
            unk52C.x = unk52C.y = unk52C.z = 0.0f;
            unk51C = 0.0f;
            self->unk2C->fn_vt20(true);
        } else {
            fn_800FC4BC(unk54C * dt);
        }
        if (model != 0) {
            // Its model unfolds (it's whole once it flies)
            Struct_80031DC8_Matrix m;
            m.unkC = 0;
            fn_copyMatrix(&m, model->fn_matrix());
            Struct_80007C74 scale;
            fn_80094F10(&m, &scale);
            fn_80094B58((Struct_80007BC8*)&m, 0);
            float size = fn_80051B94(&scale) + dt * unk584;
            if (size > 1.732f || unk560 == 0) {
                fn_copyMatrix(&m, unk5B0.unk0);
                fn_80094B58((Struct_80007BC8*)&m, 0);
                size = 1.732f;
            }
            scale *= size;
            fn_scaleAxes(m, scale);
            m.unkC &= ~0x20000;
            RwFrameTransform(model->unk6C, &m, 0);
        }
    }
    unk68.fn_8001CE00(anim);
    // Zapped: it starts, it's stunned for a while, and it recovers
    if (unk39C[1].unk10 > 0.0f) {
        if (unk39C[1].unk4 != 0 && unk39C[1].fn_phase() < 0.99f) {
            unk39C[1].unkC = 1.0f;
        } else {
            unk39C[1].unkC = -1.0f;
            if (unk39C[2].unk0 != 0) {
                unk39C[2].unkC = 1.0f;
                unk564 = 0.0f;
            } else {
                unk560 = 0;
            }
        }
    }
    if (unk39C[2].unk10 > 0.0f) {
        unk564 += dt;
        if (unk39C[2].unk4 != 0 && unk564 < unk62C) {
            unk39C[2].unkC = 1.0f;
        } else {
            unk39C[2].unkC = -1.0f;
            if (unk39C[3].unk0 != 0) {
                unk39C[3].unkC = 1.0f;
            } else {
                unk560 = 0;
            }
        }
    }
    if (unk39C[3].unk10 > 0.0f) {
        if (unk39C[3].unk4 != 0 && unk39C[3].fn_phase() < 0.99f) {
            unk39C[3].unkC = 1.0f;
        } else {
            unk39C[3].unkC = -1.0f;
            unk560 = 0;
        }
    }
    // On the ground it runs or stands
    if (unk560 == 5 || unk560 == 4 || unk560 == 8) {
        if (mover->fn_vtA0() > 0.01f) {
            unk39C[5].unkC = 1.0f;
        } else {
            unk39C[6].unkC = 1.0f;
        }
    } else {
        unk39C[5].unkC = -1.0f;
        unk39C[6].unkC = -1.0f;
    }
    // Falling
    if (unk560 == 3) {
        unk39C[4].unkC = 1.0f;
    } else {
        unk39C[4].unkC = -1.0f;
    }
    // Flying
    if (unk560 == 0 || unk560 == 7) {
        unk39C[0].unkC = 1.0f;
    } else {
        unk39C[0].unkC = -1.0f;
    }
    // Carried
    if (unk560 == 6) {
        unk39C[7].unkC = 1.0f;
    } else {
        unk39C[7].unkC = -1.0f;
    }
    unk68.fn_8001CE54();
    if (unk560 != 6) {
        fn_800FBFD4();
    }
    if (model != 0) {
        // Its model warps, in three waves that run at random speeds
        if (unk5A4 != unk5A8) {
            if (unk5A8 > unk5A4) {
                unk5A4 += dt;
                if (unk5A4 > unk5A8) {
                    unk5A4 = unk5A8;
                }
            } else {
                unk5A4 -= dt;
                if (unk5A4 < unk5A8) {
                    unk5A4 = unk5A8;
                }
            }
        }
        Struct_80031DC8_Matrix m = model->fn_matrix();
        fn_80094F10(&m, &unk58C);
        unk598 += dt * fn_randRange(7.0f, 10.0f);
        unk59C += dt * fn_randRange(8.0f, 10.0f);
        unk5A0 += dt * fn_randRange(9.0f, 10.0f);
        if (unk598 > 6.2831855f) {
            unk598 -= 6.2831855f;
        }
        if (unk59C > 6.2831855f) {
            unk59C -= 6.2831855f;
        }
        if (unk5A0 > 6.2831855f) {
            unk5A0 -= 6.2831855f;
        }
        Struct_80007C74 scale(unk58C);
        float a = cos(unk598);
        float b = cos(unk59C);
        float c = cos(unk5A0);
        float wave = (a + b + c) / 3.0f * unk5A4;
        scale.x += unk58C.x * wave;
        scale.y -= unk58C.y * wave;
        fn_80094B58((Struct_80007BC8*)&m, 0);
        fn_scaleAxes(m, scale);
        m.unkC &= ~0x20000;
        RwFrameTransform(model->unk6C, &m, 0);
    }
    fn_vt70(dt);
    fn_800BEE7C(true, dt);
}

// 0x800FABC8
void Struct_800F8B90::fn_vt18() {
    Struct_800BE874::fn_vt18();
    unk668 = 0;
}

// 0x800FABFC
// Releases it
void Struct_800F8B90::fn_vt0C() {
    this->~Struct_800F8B90();
    fn_80095A24(this);
}

// 0x800FAC40
// Moves the string's points on by dt: each is pulled along by the one before it (the first by the
// kite's bone), with gravity, and kept within its length of it
void Struct_800F8B90::fn_800FAC40(float dt) {
    // NON-MATCHING: first draft
    Struct_800F5B18* self = static_cast<Struct_800F5B18*>(Struct_80023F8C::unk4);
    Struct_8011154C* wind = fn_windPart(self);
    float weight = -unk67C * unk674;
    float pull = unk678 * fn_wind(wind);
    // What a point's pulled by the one after it
    Struct_80007C74 carry(0.0f, 0.0f, 0.0f);
    if (unk578 <= 0) {
        if (self->unk3C != 0) {
            unk578 = self->unk3C->fn_8002D820(self->unk8C.fn_80069074());
        }
    }
    Struct_80007C74 anchor;
    if (self->unk30 != 0) {
        anchor = self->unk30->fn_8002B0CC(unk578, false);
    }
    for (int i = unk66C - 1; i >= 0; i--) {
        Struct_80007C74 force(pull + carry.x, weight + carry.y, 0.0f + carry.z);
        Struct_80007C74 away(0.0f, 0.0f, 0.0f);
        Struct_80007C74 dir;
        if (i == 0) {
            dir = anchor - unk658[i].unk0;
        } else {
            dir = unk658[i - 1].unk0 - unk658[i].unk0;
        }
        float len = fn_normalize(dir);
        if (len > unk670) {
            // The string's tight: it takes what pulls and moves the point along it
            Struct_80007C74& speed = unk658[i].unkC;
            away = dir * -fn_dot(force, dir);
            force += away;
            float along = -fn_dot(speed, dir);
            if (along > 0.0f) {
                speed += dir * along;
            }
        }
        unk658[i].unkC += force * (dt / unk674);
        if (i > 0) {
            carry = -away;
        }
    }
    for (int i = 0; i < unk66C; i++) {
        unk658[i].unk0 += unk658[i].unkC * dt;
        if (unk658[i].unk0.y < 0.1f) {
            unk658[i].unk0.y = 0.1f;
        }
        Struct_80007C74 dir;
        if (i == 0) {
            dir = anchor - unk658[i].unk0;
        } else {
            dir = unk658[i - 1].unk0 - unk658[i].unk0;
        }
        float len = fn_normalize(dir);
        if (len > unk670) {
            unk658[i].unk0 += dir * (len - unk670);
        }
    }
}

// 0x800FB2C4
// Steers it by the pad (or lets it choose): which way it turns, whether it drops what it carries
void Struct_800F8B90::fn_800FB2C4(bool* turn, float dt) {
    // NON-MATCHING: first draft
    bool drop = false;
    float steerY = 0.0f;
    float steerX = 0.0f;
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    Struct_80021F3C* walker = fn_getObject(static_cast<Struct_800F5B18*>(self)->unk98);
    Struct_8011154C* wind = static_cast<Struct_8011154C*>(walker->unk34);
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        Struct_8010BFDC* drawer = lbl_804E6A20->fn_get(unk14C);
        Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
        if (pad != 0 && camera != 0 && static_cast<Struct_800CB2A0*>(self->unk50)->unk38.unk4 == 0) {
            steerY = pad->fn_80029FFC(1) / 127.0f;
            steerX = pad->fn_80029FFC(0) / 127.0f;
            if (fn_pressed(pad, 0x37)) {
                drop = true;
            }
            unk544 = -1.0f * fn_sign(fn_wind(wind));
            *turn = true;
        } else {
            self->unk28->fn_vt54(0);
        }
    } else {
        unk68C += dt;
        if (unk68C > fn_800BF968(0, 0, unk150)) {
            fn_800FB630(turn, &drop, &steerX, &steerY, unk68C);
            unk68C = 0.0f;
        } else {
            fn_800FBA74(&steerX, &steerY, unk68C);
        }
    }
    unk650 = steerX > 0.1f ? 1.0f : (steerX < -0.1f ? -1.0f : 0.0f);
    if (drop) {
        fn_800FBBB8(false);
    }
    if (steerY != 0.0f) {
        unk53C = -(dt * (steerY * unk5FC) - unk53C);
        if (unk53C > unk5F8) {
            unk53C = unk5F8;
        } else if (unk53C < unk5F4) {
            unk53C = unk5F4;
        }
    }
}

// 0x800FB630
// Chooses what to do when no pad steers it: which way it moves, whether it turns and drops
void Struct_800F8B90::fn_800FB630(bool* turn, bool* fire, float* x, float* y, float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    Struct_8011154C* const wind = fn_windPart(self);
    Struct_80021F3C* walker = fn_getObject(static_cast<Struct_800F5B18*>(self)->unk9C);
    RwMatrix* ltm = RwFrameGetLTM(self->unk6C);
    float myX = ltm->unk30.x;
    float myY = ltm->unk30.y;
    float walkerX = RwFrameGetLTM(walker->unk6C)->unk30.x;
    float toWalker = walkerX - myX;
    *x = toWalker > 1.0f ? 1.0f : (toWalker < -1.0f ? -1.0f : 0.0f);
    if (unk548) {
        int best = -1;
        if (unk64C < unk654) {
            float nearest = 100000.0f;
            float targetY;
            for (int i = 0; i < wind->unk170.unk4; i++) {
                Struct_8011154C_Entry170& clam = wind->unk170[i];
                Struct_80021F3C* o = fn_getObject(clam.unk0);
                if (o != 0) {
                    float clamX = o->unk6C->unk10.unk30.x;
                    targetY = o->unk6C->unk10.unk30.y;
                    float t = (myX - clamX) / (clam.unk4 * fn_wind(wind));
                    if (t > 0.0f && t > fabsf(myY - targetY) / unk6A4 && t < nearest) {
                        nearest = t;
                        best = i;
                    }
                }
            }
            if (best >= 0) {
                float slack = 0.5f * wind->unk68;
                float wantY = myY + unk588;
                if (targetY > wantY + slack) {
                    *y = -1.0f;
                } else if (targetY < wantY - slack) {
                    *y = 1.0f;
                } else {
                    *y = 0.0f;
                }
            } else {
                float level = 0.7f * unk600;
                if (myY < level - 0.5f) {
                    *y = -1.0f;
                } else if (myY > level + 0.5f) {
                    *y = 1.0f;
                } else {
                    *y = 0.0f;
                }
            }
        }
    }
    unk544 = -1.0f * fn_sign(fn_wind(wind));
    *turn = true;
    if (unk64C > 0 && myX > unk694 && myX < unk698) {
        Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50);
        float otherX;
        for (int i = 0; i < world->unk18C.unk4; i++) {
            Struct_80021F3C* o = fn_getObjectCopy(world->unk18C[i]);
            if (o != 0 && o != walker && o->fn_vt44() == 0x3Au) {
                otherX = RwFrameGetLTM(o->unk6C)->unk30.x;
                break;
            }
        }
        float reachX = unk690 * (myX - walkerX) + myX;
        float lo = reachX < walkerX ? reachX : walkerX;
        float hi = walkerX;
        if (reachX > hi) {
            hi = reachX;
        }
        if (lo > otherX || hi < otherX) {
            *fire = true;
        }
    }
}

// 0x800FBA74
// Drifts down when it's too low
void Struct_800F8B90::fn_800FBA74(float* x, float* y, float dt) {
    float level = 0.7f * unk600;
    if (Struct_80023F8C::unk4->unk6C->unk10.unk30.y < level - 0.5f) {
        *y = -1.0f;
        return;
    }
    *y = 0.0f;
}

// 0x800FBAB4
// Lets the kite go (if it's carried), flying away from the rope's end
void Struct_800F8B90::fn_800FBAB4() {
    // NON-MATCHING: first draft
    if (unk560 == 6) {
        Struct_80021F3C* self = Struct_80023F8C::unk4;
        Struct_8011154C* wind = fn_windPart(self);
        unk560 = 7;
        self->unk28->fn_vt54(0);
        unk54C.z = 0.0f;
        unk54C.x = 0.0f;
        unk54C.y = unk644;
        if (fn_wind(wind) > 0.0f) {
            unk540 = -1.0f;
            unk544 = -1.0f;
        } else {
            unk540 = 1.0f;
            unk544 = 1.0f;
        }
        unk53C = 0.0f;
    }
}

// 0x800FBBB8
// Drops the clams it's carrying (telling the rope's part and the script), and starts over
void Struct_800F8B90::fn_800FBBB8(bool landed) {
    // NON-MATCHING: first draft
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    fn_windPart(self)->fn_80115E84(self, landed, unk650);
    if (unk64C > 0) {
        Struct_8004729C* script = static_cast<Struct_8004729C*>(self->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnDropClams", &script->unk18,
                                                     script->fn_8004724C())) {
            gmCallScript::Thread()->m_user = (int)self;
            gmCallScript::End();
        }
    }
    unk64C = 0;
}

// 0x800FBE2C
// Draws the kite's string: puts the effect at each point in turn, leading from the one before
void fn_800FBE2C(Struct_80042090* part) {
    Struct_800F8B90* kite = static_cast<Struct_800F8B90*>(part->Struct_80023F8C::unk4->unk34);
    if (kite->unk668 == 0 || kite->unk66C == 0) {
        return;
    }
    Struct_80007C74 from;
    if (kite->Struct_80023F8C::unk4->unk30 != 0) {
        from = kite->Struct_80023F8C::unk4->unk30->fn_8002B0CC(kite->unk578, false);
    }
    lbl_804E6938 = -1;
    for (int i = 0; i < kite->unk66C; i++) {
        kite->unk668->fn_800A76D8((const RwV3d*)&from);
        kite->unk668->fn_800A7704((const RwV3d*)&kite->unk658.unk0[i]);
        kite->unk668->fn_vt14(0.001f);
        kite->unk668->fn_vt18();
        from = kite->unk658.unk0[i].unk0;
    }
    lbl_804E6938 = 0;
}

// 0x800FBF54
// The position of the i'th pair of the string's points
void fn_800FBF54(Struct_80007C74* out, Struct_800F8B90* kite, int i) {
    *out = kite->unk658.unk0[i * 2 + 1].unk0;
}

// 0x800FBF84
// The difference of the i'th pair of the string's points
void fn_800FBF84(Struct_80007C74* out, Struct_800F8B90* kite, int i) {
    *out = kite->unk658[i * 2].unk0 - kite->unk658[i * 2 + 1].unk0;
}

// 0x800FBFD4
// Keeps the kite in its plane
void Struct_800F8B90::fn_800FBFD4() {
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    if (self->unk28 != 0) {
        fn_800FC4BC(Struct_80007C74(0.0f, 0.0f, unk558 - self->unk6C->unk10.unk30.z));
    }
}

// 0x800FC028
// Goes to the walker when it's carried or zapped (true when it's got there)
bool Struct_800F8B90::fn_800FC028() {
    // NON-MATCHING: first draft
    Struct_800F5B18* self = static_cast<Struct_800F5B18*>(Struct_80023F8C::unk4);
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(self->unk28);
    Struct_80021F3C* walker = fn_getObject(self->unk9C);
    Struct_800F6150* walkerPart = static_cast<Struct_800F6150*>(walker->unk34);
    float x = self->unk6C->unk10.unk30.x;
    float y = self->unk6C->unk10.unk30.y;
    Struct_80007C74 target(walker->unk6C->unk10.unk30);
    if (Struct_80023F8C::unk4->unk2C->unk18) {
        Struct_80023F8C::unk4->unk2C->fn_vt20(false);
    }
    Struct_80007C74 d(target.x - x, target.y - y, 0.0f);
    float dist = sqrtf(d.fn_lengthSq());
    if (dist < unk640) {
        mover->fn_vt54(0);
        mover->fn_vtA4(0.0f);
        if (walkerPart->fn_800F8784() && unk560 != 8) {
            unk560 = 6;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(self->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnKitePickedUp", &script->unk18,
                                                         script->fn_8004724C())) {
                gmCallScript::Thread()->m_user = (int)self;
                gmCallScript::End();
            }
        }
        return true;
    }
    target.y = 0.0f;
    mover->fn_vt64(0);
    mover->fn_vt84(&target);
    mover->fn_vt54(1);
    mover->unkE0 = 0.0f;
    return false;
}

// Pushes a flying movement part by v (moving it at once)
static inline void fn_push(Struct_800DC534* mover, const Struct_80007C74* v) {
    // NON-MATCHING: first draft
    mover->unk114 = true;
    mover->unk108.x += v->x;
    mover->unk108.y += v->y;
    mover->unk108.z += v->z;
}

// 0x800FC4BC
// Pushes the kite by v (which is kept from taking it below the floor)
void Struct_800F8B90::fn_800FC4BC(Struct_80007C74 v) {
    Struct_80021F3C* self = Struct_80023F8C::unk4;
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(self->unk28);
    float height = self->unk6C->unk10.unk30.y;
    if (v.y + height < 0.0f) {
        v.y = -height;
    }
    fn_push(mover, &v);
}

// 0x800FC524
// Plays the animations (while the script has it)
void Struct_800F8B90::fn_800FC524(float dt) {
    unk68.fn_8001CE00(Struct_80023F8C::unk4->unk30);
    unk68.fn_8001CE54();
}

// 0x800FC564
// Names the animations: idle, zapped (start, stunned, recover), crash, kite run, stand idle, carried
void Struct_800F8B90::fn_vt58() {
    // NON-MATCHING: first draft
    unk39C[1].unk28 = "Idle";
    unk39C[1].unk14 = 2;
    unk39C[2].unk28 = "ZappedStart";
    unk39C[2].unkC = 0.1f;
    unk39C[3].unk28 = "ZappedStunned";
    unk39C[3].unk14 = 2;
    unk39C[4].unk28 = "ZappedRecover";
    unk39C[4].unkC = 0.1f;
    unk39C[5].unk28 = "Crash";
    unk39C[5].unkC = 0.1f;
    unk39C[6].unk28 = "KiteRun";
    unk39C[6].unk14 = 2;
    unk39C[7].unk28 = "StandIdle";
    unk39C[7].unk14 = 2;
    unk39C[8].unk28 = "CarriedIdle";
    unk39C[8].unk14 = 2;
}

// The kite's part of the object found from the script's this (0 if it isn't a kite)
static inline Struct_800F8B90* fn_kitePart(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && o->fn_vt44() == 0x3B) {
        return static_cast<Struct_800F8B90*>(o->unk34);
    }
    return 0;
}

// 0x800FC66C
// Switches whether the kite is steered by a script
int fn_800FC66C(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_800F8B90* p = fn_kitePart(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->unk55C = on != 0;
    return GM_OK;
}

// 0x800FC73C
// Hands the kite over to the script's own state (zapped, or back)
int fn_800FC73C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_800F8B90* p = fn_kitePart(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    if ((on != 0) != (p->unk560 == 1)) {
        p->Struct_80023F8C::unk4->unk28->fn_vt54(0);
        if (on != 0) {
            p->unk560 = 1;
        } else {
            p->unk560 = 0;
        }
    }
    return GM_OK;
}

// 0x800FC858
// Starts the change over: the kite goes to the walker, or is dropped
int fn_800FC858(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_800F8B90* p = fn_kitePart(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    int on = 0;
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_INT_PARAM(flag, 0);
        on = flag != 0;
    }
    if (on) {
        if (p->unk560 == 6) {
            p->unk684 = 1;
        } else {
            p->unk684 = 0;
            p->unk560 = 8;
        }
    }
    return GM_OK;
}

// 0x800FC95C
// Whether the change over is complete
int fn_800FC95C(gmThread* a_thread) {
    Struct_800F8B90* p = fn_kitePart(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk684 != 0);
    return GM_OK;
}

// 0x800FCA2C
// Sets how fast the kite's warp settles (from an int or a float)
int fn_800FCA2C(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    float level;
    switch (a_thread->ParamType(0)) {
    case GM_FLOAT:
        level = a_thread->Param(0).m_value.m_float;
        break;
    case GM_INT:
        level = a_thread->Param(0).m_value.m_int;
        break;
    default:
        return GM_EXCEPTION;
    }
    Struct_800F8B90* p = fn_kitePart(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->unk5A8 = level;
    return GM_OK;
}

gmFunctionEntry lbl_8039B8A8[] = {
    {"TW_KitePlayerSetControl", fn_800FC66C},
    {"TW_KitePlayerSetScriptedState", fn_800FC73C},
    {"TW_KitePlayerBeginChangeOver", fn_800FC858},
    {"TW_KitePlayerIsChangeOverComplete", fn_800FC95C},
    {"TW_KitePlayerSetSandyKiteWarpLevel", fn_800FCA2C},
};

// 0x800FCB30
// Registers the scripts' functions for the kite
void fn_800FCB30(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039B8A8, 5);
}

// 0x800FCF90
// The array of animations the kite blends (and how many)
Struct_8001C9D4* Struct_800F8B90::fn_vt54(int* count) {
    *count = 8;
    return unk39C;
}
