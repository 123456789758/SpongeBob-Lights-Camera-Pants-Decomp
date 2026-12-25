// Pedal of Honor: The player's part: it pedals along a lane, steers itself or by the pad, jumps off
// ramps and does tricks, runs into things, keeps score and tells the scripts. The file name and the
// names in it are made up.
// NON-MATCHING: 9 functions

#include "engine/physics/unk_80013D40.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/animation/unk_8001BE4C.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/memory/unk_8009597C.h"
#include "game/system/unk_800DA790.h"
#include "game/system/unk_800DA9D0.h"
#include "game/minigames/boatingschool/pedalofhonor/unk_801D2C88.h"
#include "game/unk_ids.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

// The bounds the values below are kept between
static float lbl_804E5DA0 = 0.0f;
static float lbl_804E5DA4 = 1.0f;
static int lbl_804E5DA8 = 0;  // the lowest score
static float lbl_804E5DAC = 0.1f;
static float lbl_804E5DB0 = 1.0f;
static float lbl_804E5DB4 = 0.1f;
static float lbl_804E5DB8 = 1.0f;
static float lbl_804E5DBC = 0.1f;
static float lbl_804E5DC0 = 1.0f;

// How much each thing ahead counts when steering: a ramp, something solid, a coral tree, slow
// ground, and a clear way
static float lbl_8039E4E8[5] = {100.0f, 1.0f, 2.0f, 5.0f, 10.0f};

static void fn_801D5874(Struct_80009DAC* self, Struct_80009DAC* other, int touch,
                        const Struct_8000A870* hit);
// Call the script function name of o, if it has one, with the given parameters

// 0x801D6984
inline void fn_801D6984(const Struct_80021F3C* o, const char* name, const Struct_8009A2A8& arg) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamString(arg.fn_80069074());
        gmCallScript::End();
    }
}

// 0x801D6BFC
inline void fn_801D6BFC(const Struct_80021F3C* o, const char* name, const int& arg) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(arg);
        gmCallScript::End();
    }
}

// 0x801D6E68
inline void fn_801D6E68(const Struct_80021F3C* o, const char* name, const int& a, const int& b) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::AddParamInt(b);
        gmCallScript::End();
    }
}

// 0x801D7118
inline void fn_801D7118(const Struct_80021F3C* o, const char* name, const Struct_80007C74& pos,
                        const Struct_8009A2A8& s) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(
            gmVector3_Create(gmCallScript::Thread()->GetMachine(), &pos.x));
        gmCallScript::AddParamString(s.fn_80069074());
        gmCallScript::End();
    }
}

// 0x801D73F4
inline void fn_801D73F4(const Struct_80021F3C* o, const char* name, const Struct_80026CAC& h) {
    if (fn_beginScript(o, name)) {
        Struct_80021F3C* other = fn_getObject(h);
        if (other != 0) {
            gmCallScript::AddParamUser(
                static_cast<Struct_8004729C*>(other->fn_80022D64())->fn_8004724C());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::End();
    }
}

// Whether a pad's button is held, and whether it was pressed this frame (through the pad's
// button map, if it has one)
static inline bool fn_held(const Struct_80029550* pad, int button) {
    int mapped = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << mapped)) != 0;
}

static inline bool fn_pressed(const Struct_80029550* pad, int button) {
    unsigned char mapped = pad->unkC != 0 ? pad->unkC[button] : button;
    int bit = 1 << mapped;
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

// How far through its animation s is (0 if it isn't playing)
static inline float fn_phaseOf(const Struct_8001C9D4& s) {
    return s.unk4 != 0 ? s.unk4->fn_phase() : 0.0f;
}

// How long its animation is (0 if it has none)
static inline float fn_lengthOf(const Struct_8001C9D4& s) {
    return s.unk0 != 0 ? s.unk0->unk8 : 0.0f;
}

// 0x801D2C88
Struct_801D2C88::Struct_801D2C88() {
    unk3D4 = 0;
    unk3D8.x = unk3D8.y = unk3D8.z = 0.0f;
    unk3E4 = 1.0f;
    unk3E8 = true;
    unk3E9 = false;
    unk3EC = 0.0f;
    unk3F0 = 0.0f;
    unk3F4 = 1.0f;
    unk3F8 = 1.0f;
    unk3FC = 1.0f;
    unk404 = 0.0f;
    unk408 = 0.0f;
    unk40C = 0;
    unk410 = -1;
    unk428 = 100.0f;
    unk42C = false;
    unk42D = false;
    unk430 = "";
    unk484 = false;
    unk485 = false;
    unk7C0 = -1.0f;
    unk400 = false;
    unk488 = -1;
    unk41C = false;
    unk48C = 0.8f;
}

// 0x801D2DB4
Struct_801D2C88::~Struct_801D2C88() {
    unk3A0 = false;
}

// 0x801D2E4C
Struct_8002CE84* fn_801D2E4C(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_801D2C88* p = (Struct_801D2C88*)fn_800959F4(sizeof(Struct_801D2C88), 0);
    new (p) Struct_801D2C88;
    Struct_801D2C88_Data* d = static_cast<Struct_801D2C88_Data*>((Struct_800BEBE8_Data*)data);
    p->fn_vt10(o);
    p->fn_800BEBE8(d, true);
    p->unk46C = d->unkC4;
    p->unk474 = d->unkC8;
    p->unk478 = d->unkCC;
    p->unk434 = d->unkD0;
    p->unk438 = d->unkD4;
    p->unk43C = d->unkD8;
    p->unk440 = d->unkDC;
    p->unk444 = d->unkE0;
    p->unk448 = d->unkE4;
    p->unk44C = d->unkE8;
    p->unk450 = d->unkEC;
    p->unk420 = d->unkF0;
    p->unk424 = d->unkF4;
    p->unk454 = d->unkF8;
    p->unk460 = d->unk104;
    p->unk464 = d->unk108;
    p->unk468 = d->unk10C;
    p->fn_801D31D8(1);
    fn_801D530C(lbl_804E6770);
    return p;
}

// 0x801D2F78
// Releases it
void Struct_801D2C88::fn_vt0C() {
    this->~Struct_801D2C88();
    fn_80095A24(this);
}

// 0x801D2FBC
// Switches it on: finds the ramps and the object attached to it, and takes over the collisions
bool Struct_801D2C88::fn_vt14() {
    // NON-MATCHING: first draft
    bool result = Struct_800BE874::fn_vt14();
    Struct_800BE874_Object* o = fn_object();
    float c = fn_800BF968(3, false, unk150);
    if (unk148 >= 0) {
        unk438 *= 1.0f - c;
    } else {
        unk438 *= 1.0f + c;
    }
    Struct_80021F3C* ramps = o->unk50->fn_8005E4E0(unk46C);
    if (ramps != 0 && ramps->fn_vt44() == 99U && ramps->unk34 != 0) {
        unk470 = ramps->fn_80061590();
    }
    if (o->unk2C != 0) {
        Struct_80009DAC* col = o->unk2C->unk14;
        if (col != 0 && col->unk14 != 0) {
            unk480 = col->unk14;
            col->unk14 = fn_801D5874;
        }
    }
    Struct_80021F3C* a = o->unk50->fn_8005E4E0(unk478);
    if (a != 0) {
        unk47C = a->fn_80061590();
        Struct_80031DC8_Matrix m;
        m.unk30.x = m.unk30.y = m.unk30.z = 0.0f;
        m.unk0.x = 1.0f;
        m.unk0.y = 0.0f;
        m.unk0.z = 0.0f;
        m.unk10.x = 0.0f;
        m.unk10.y = 1.0f;
        m.unk10.z = 0.0f;
        m.unk20.x = 0.0f;
        m.unk20.y = 0.0f;
        m.unk20.z = 1.0f;
        m.unkC = 0;
        m.unk1C = 0;
        m.unk2C = 0;
        m.unk3C = 0;
        m.unk30.x = 0.0f;
        m.unk30.y = 0.0f;
        m.unk30.z = -5.0f;
        m.unkC &= ~0x20000;
        RwFrameTransform(a->unk6C, &m, 0);
        o->fn_80022E30()->fn_8002D240(a->fn_80022E30(), 0);
    }
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    mover->fn_vt64(0);
    mover->fn_vt98(0.0f);
    mover->fn_vt54(0);
    return result;
}

// 0x801D31D8
inline void Struct_801D2C88::fn_801D31D8(int state) {
    if (state == unk39C) {
        return;
    }
    switch (state) {
    case 0:
        unk3E8 = true;
        unk40C = 0;
        break;
    case 1:
        break;
    case 2:
        break;
    }
    unk39C = state;
}

// 0x801D320C
void Struct_801D2C88::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    unk428 += dt;
    if (unk3E9) {
        if (unk3F8 > 1.0f) {
            if (unk3EC < 0.2f) {
                float t = fn_clamp(unk3EC / 0.2f, lbl_804E5DA0, lbl_804E5DA4);
                float f = fn_800BF968(4, false, t);
                unk3E4 = f * (unk3F8 - unk3F4) + unk3F4;
            } else if (unk3E4 != unk3F8) {
                unk3E4 = unk3F8;
            }
        }
        unk3EC += dt;
        if (unk3EC >= unk3F0) {
            if (unk3E4 > 1.0f) {
                fn_800DA790(fn_object(), "OnBoostFinish");
            }
            unk3E4 = 1.0f;
            unk3E9 = false;
        }
    }
    if (!unk42C && unk42D) {
        unk42C = true;
        fn_801D6984(fn_object(), "OnSlowTerrainStart", unk430);
        Struct_80021F3C* o = fn_object();
        if (o != 0) {
            Struct_80031DC8_Matrix m = o->fn_matrix();
            Struct_80007C74 pos(m.unk30);
            pos.x += 0.1f;
            pos.y += 0.2f;
            m.unk30.x = pos.x;
            m.unk30.y = pos.y;
            m.unk30.z = pos.z;
            m.unkC &= ~0x20000;
            RwFrameTransform(o->unk6C, &m, 0);
        }
    }
    if (unk42C && !unk42D) {
        unk42C = false;
        fn_801D6984(fn_object(), "OnSlowTerrainEnd", unk430);
    }
    switch (unk39C) {
    case 0:
        fn_801D34F8(dt);
        break;
    case 1:
        fn_801D4260(dt);
        break;
    case 2:
        fn_801D42A8(dt);
        break;
    }
    fn_vt70(dt);
    unk42D = false;
}

// 0x801D34F8
void Struct_801D2C88::fn_801D34F8(float dt) {
    // NON-MATCHING: first draft
    Struct_800BE874_Object* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    float gravity = mover->fn_vtF0()->y;
    Struct_8001DA18* anim = o->unk30;
    fn_800BF8D8(&unk490[4]);
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    Struct_80007C74 pos(m.unk30);
    if (unk40C == 0 && unk7C0 > 0.0f && pos.x > unk7C0 + unk7C4 + 0.8f) {
        unk7C0 = -1.0f;
        fn_800DA790(fn_object(), "OnDeactivateRamp");
    }
    if (unk40C == 1 && pos.x >= unk408) {
        unk41C = false;
        unk3D8.y = unk404;
        float root = sqrtf(2.0f * gravity * -pos.y + unk404 * unk404);
        unk418 = 0.0f;
        unk414 = (-root - unk404) / gravity;
        unk40C = 2;
        unk7C0 = -1.0f;
        mover->fn_vt114(false);
        fn_801D6BFC(fn_object(), "OnJumpLaunch", unk410);
    }
    if (unk40C == 2) {
        unk3D8.y += gravity * dt;
        unk418 += dt;
        if (!mover->fn_vt104() || unk410 == -1) {
            unk40C = 3;
        }
    } else if (unk40C == 3) {
        unk3D8.y += gravity * dt;
        unk418 += dt;
        if (mover->fn_vt104()) {
            if (unk488 >= 0) {
                unk41C = true;
                unk3E4 = 1.0f;
                unk3E9 = false;
                unk3D8.x = unk3D8.y = unk3D8.z = 0.0f;
                fn_801D6BFC(fn_object(), "OnJumpStack", unk410);
            } else {
                if (unk410 >= 0) {
                    unk428 = 0.0f;
                }
                fn_801D6BFC(fn_object(), "OnJumpLand", unk410);
            }
            unk3E8 = true;
            mover->fn_vt114(true);
            unk40C = 0;
            unk485 = true;
            unk488 = -1;
            unk3D8.y = 0.0f;
        }
    }
    if (unk40C == 3 || unk40C == 2) {
        int trick = -1;
        if (unk148 >= 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                if (fn_pressed(pad, 0x59)) {
                    trick = 0;
                }
                if (fn_pressed(pad, 0x5B)) {
                    trick = 1;
                }
                if (fn_pressed(pad, 0x5A)) {
                    trick = 2;
                }
            }
        } else {
            trick = fn_801D3F94();
        }
        if (trick > -1) {
            if (unk488 == -1) {
                unk488 = trick;
                fn_801D6BFC(fn_object(), "OnTrickStart", unk488);
            } else {
                int i = -1;
                if (unk488 == 0) {
                    i = 11;
                } else if (unk488 == 1) {
                    i = 12;
                } else if (unk488 == 2) {
                    i = 13;
                }
                if (i != -1 && fn_phaseOf(unk490[i]) > unk48C) {
                    fn_801D6BFC(fn_object(), "OnTrickComplete", unk488);
                    if (unk488 == trick && unk490[i].unk4 != 0) {
                        unk490[i].unk4->fn_setPhase(0.0f);
                    }
                    unk488 = trick;
                    fn_801D6BFC(fn_object(), "OnTrickStart", unk488);
                }
            }
        }
    }
    bool pedal = false;
    if (!unk3A0) {
        if (unk148 >= 0) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                float x = pad->fn_80029FFC(0) / 127.0f;
                if (fabsf(x) > 0.1f && unk40C != 1) {
                    unk3D8.z = x * unk434;
                } else {
                    unk3D8.z = 0.0f;
                }
                if (unk3E4 <= 1.0f && mover->fn_vt104() && fn_held(pad, 0x58)) {
                    pedal = true;
                }
            } else {
                mover->fn_vt54(0);
            }
        } else {
            fn_801D3E70(dt, &pedal);
        }
    }
    if (unk42C) {
        unk3D8.z *= unk448;
    }
    if (unk3E4 <= 1.0f) {
        if (mover->fn_vt104()) {
            if (pedal) {
                float max = unk3E4 * unk438;
                if (unk42C) {
                    max *= unk448;
                }
                float gain = unk43C * dt;
                float v = unk3D8.x + gain;
                if (v < max) {
                    unk3D8.x = v;
                }
                if (!unk400) {
                    unk400 = true;
                    fn_800DA790(fn_object(), "OnPedalPress");
                }
            } else {
                unk400 = false;
                if (unk42C) {
                    unk3D8.x -= dt * (unk444 * unk3D8.x);
                } else {
                    unk3D8.x -= dt * (unk440 * unk3D8.x);
                }
                if (unk3D8.x < 0.1f) {
                    unk3D8.x = 0.0f;
                }
            }
        }
    } else {
        unk3D8.x = unk3FC * (unk3E4 * unk438);
        if (unk42C) {
            unk3D8.x *= unk448;
        }
    }
    Struct_80007C74 step = unk3D8 * dt;
    mover->fn_vt118(&step, false);
    unk68.fn_8001CE00(anim);
    fn_801D4410(mover, anim);
    unk68.fn_8001CE54();
}

// 0x801D3E70
void Struct_801D2C88::fn_801D3E70(float dt, bool* pedal) {
    // NON-MATCHING: first draft
    bool found = false;
    Struct_800BE874_Object* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    const RwV3d& p = o->unk6C->unk10.unk30;
    Struct_800059D4 pos;
    pos.x = p.x;
    pos.y = p.y;
    pos.z = p.z;
    if (unk3E4 <= 1.0f && mover->fn_vt104()) {
        *pedal = true;
    }
    unk3D8.z = 0.0f;
    Struct_800059D4 target;
    Struct_801D1ECC* ramps = fn_801D43C4();
    if (ramps != 0) {
        found = ramps->fn_801D21E8(&pos, unk474, &target);
    }
    if (unk40C != 1) {
        if (!found) {
            target = pos;
        }
        unk3D8.z = fn_801D5944(&target) * unk434;
    }
}

// 0x801D3F94
// The tricks are picked for the whole jump at once: as many as fit in it when the skill says so,
// otherwise at random
int Struct_801D2C88::fn_801D3F94() {
    if (unk3A4) {
        unk3A4 = false;
        if (fn_randRange(0.0f, 1.0f) > fn_800BF968(1, false, unk150)) {
            for (int i = 0; i < 10; i++) {
                unk3A8[i] = (int)fn_randRange(0.0f, 3.0f);
                if (i != 0 && unk3A8[i] == unk3A8[i - 1]) {
                    unk3A8[i] = (unk3A8[i] + 1) % 3;
                }
            }
        } else {
            float lengths[3];
            lengths[0] = fn_lengthOf(unk490[11]) / unk464;
            lengths[1] = fn_lengthOf(unk490[12]) / unk464;
            lengths[2] = fn_lengthOf(unk490[13]) / unk464;
            float t = 0.0f;
            for (int i = 0; i < 10; i++) {
                int k = (int)fn_randRange(0.0f, 3.0f);
                if (i != 0 && k == unk3A8[i - 1]) {
                    k = (k + 1) % 3;
                }
                if (t + lengths[k] < unk414) {
                    t += lengths[k];
                    unk3A8[i] = k;
                } else {
                    unk3A8[i] = -1;
                }
            }
        }
        unk3D0 = 0;
    }
    int trick;
    if (unk488 == -1) {
        trick = unk3A8[unk3D0];
        if (trick > -1) {
            unk3D0++;
        }
    } else {
        trick = -1;
    }
    return trick;
}

// 0x801D4260
void Struct_801D2C88::fn_801D4260(float dt) {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk490[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x801D42A8
void Struct_801D2C88::fn_801D42A8(float dt) {
    Struct_800BE874_Object* o = fn_object();
    unk68.fn_8001CE00(o->unk30);
    unk490[9].unkC = 1.0f;
    if (fn_phaseOf(unk490[9]) > 0.9f) {
        static_cast<Struct_800331EC*>(o->unk28)->fn_vt12C();
        unk490[0].unkC = 1.0f;
        fn_801D31D8(0);
    }
    unk68.fn_8001CE54();
}

// 0x801D4364
void Struct_801D2C88::fn_801D4364(int points) {
    unk3D4 += points;
    unk3D4 = lbl_804E5DA8 > unk3D4 ? lbl_804E5DA8 : unk3D4;
    fn_801D6E68(fn_object(), "OnScoreUpdate", unk3D4, points);
}

// 0x801D43C4
inline Struct_801D1ECC* Struct_801D2C88::fn_801D43C4() {
    Struct_80021F3C* o = fn_getObject(unk470);
    return o != 0 ? static_cast<Struct_801D1ECC*>(o->unk34) : 0;
}

// 0x801D4410
void Struct_801D2C88::fn_801D4410(Struct_800331EC* mover, Struct_8001DA18* anim) {
    // NON-MATCHING: first draft
    float speed = sqrtf(unk3D8.fn_lengthSq());
    unk490[0].unkC = -1.0f;
    if (speed > 0.001f) {
        if (unk40C == 2 || unk40C == 3) {
            int i = 10;
            unk490[14].unkC = -1.0f;
            if (unk488 == 0) {
                i = 11;
            } else if (unk488 == 1) {
                i = 12;
            } else if (unk488 == 2) {
                i = 13;
            }
            if (unk488 >= 0) {
                if (unk148 >= 0) {
                    if (unk150 < 0.33f) {
                        unk490[i].fn_setSpeed(unk460);
                    } else if (unk150 > 0.66f) {
                        unk490[i].fn_setSpeed(unk468);
                    } else {
                        unk490[i].fn_setSpeed(unk464);
                    }
                } else {
                    unk490[i].fn_setSpeed(unk464);
                }
            }
            unk490[i].unkC = 1.0f;
            if (unk488 >= 0 && fn_phaseOf(unk490[i]) > 0.9f) {
                unk490[10].unkC = 1.0f;
                fn_801D6BFC(fn_object(), "OnTrickComplete", unk488);
                unk488 = -1;
            }
        } else if (unk484) {
            unk490[8].unkC = 1.0f;
            if (fn_phaseOf(unk490[8]) > 0.9f) {
                unk490[1].unkC = 1.0f;
                unk484 = false;
            }
        } else if (unk42C) {
            unk490[7].fn_setSpeed(fn_clamp(speed, lbl_804E5DAC, lbl_804E5DB0));
            unk490[7].unkC = 1.0f;
        } else if (unk485) {
            int i = 14;
            if (unk41C) {
                i = 15;
            }
            unk490[i].unkC = 1.0f;
            if (fn_phaseOf(unk490[i]) > 0.9f) {
                if (unk41C) {
                    unk490[0].unkC = 1.0f;
                } else {
                    unk490[4].unkC = 1.0f;
                }
                unk485 = false;
                unk41C = false;
            }
        } else if (unk3E4 >= 1.0f && speed >= 0.5f * unk438) {
            if (unk3D8.z > 2.0f) {
                unk490[6].unkC = 1.0f;
            } else if (unk3D8.z < -2.0f) {
                unk490[5].unkC = 1.0f;
            } else {
                unk490[4].unkC = 1.0f;
            }
        } else {
            float t = fn_clamp(speed, lbl_804E5DB4, lbl_804E5DB8);
            if (unk3D8.z > 2.0f) {
                unk490[3].fn_setSpeed(t);
                unk490[3].unkC = 1.0f;
            } else if (unk3D8.z < -2.0f) {
                unk490[2].fn_setSpeed(t);
                unk490[2].unkC = 1.0f;
            } else {
                unk490[1].fn_setSpeed(t);
                unk490[1].unkC = 1.0f;
            }
        }
    } else {
        if (unk490[0].unk4 == 0) {
            unk400 = false;
            int riding = unk3A0 ? 0 : 1;
            fn_801D6BFC(fn_object(), "OnIdleAnimStart", riding);
            if (unk3A0) {
                fn_801D31D8(1);
            }
        }
        unk490[0].unkC = 1.0f;
    }
}

// 0x801D4944
void Struct_801D2C88::fn_vt58() {
    unk490[0].unk14 = 2;
    unk490[0].unk28 = "Idle";
    unk490[1].unk14 = 2;
    unk490[1].unk28 = "PedalSlow";
    unk490[2].unk14 = 2;
    unk490[2].unk28 = "PedalLeftSlow";
    unk490[3].unk14 = 2;
    unk490[3].unk28 = "PedalRightSlow";
    unk490[4].unk14 = 2;
    unk490[4].unk28 = "PedalFast";
    unk490[5].unk14 = 2;
    unk490[5].unk28 = "PedalLeftFast";
    unk490[6].unk14 = 2;
    unk490[6].unk28 = "PedalRightFast";
    unk490[7].unk14 = 2;
    unk490[7].unk28 = "PedalRough";
    unk490[8].unk14 = 8;
    unk490[8].unk28 = "TreeHit";
    unk490[8].unk1C = 0.1f;
    unk490[9].unk14 = 8;
    unk490[9].unk28 = "WallHit";
    unk490[9].unk1C = 0.1f;
    unk490[10].unk14 = 2;
    unk490[10].unk28 = "JumpIdle";
    unk490[11].unk14 = 8;
    unk490[11].unk28 = "TrickSmall";
    unk490[11].unk1C = 0.1f;
    unk490[12].unk14 = 8;
    unk490[12].unk28 = "TrickMedium";
    unk490[12].unk1C = 0.1f;
    unk490[13].unk14 = 8;
    unk490[13].unk28 = "TrickLong";
    unk490[13].unk1C = 0.1f;
    unk490[14].unk14 = 8;
    unk490[14].unk28 = "JumpLand";
    unk490[14].unk1C = 0.1f;
    unk490[15].unk14 = 8;
    unk490[15].unk28 = "JumpStack";
    unk490[15].unk1C = 0.1f;
}

// 0x801D4B64
// The pedalling events play a sound while it's on the ground
void Struct_801D2C88::fn_vt5C(Struct_8001C9D4* s, const char* event) {
    Struct_800BE874::fn_vt5C(s, event);
    Struct_8009A2A8 name(event);
    name.fn_8009AE88();
    if (strcmp(name.fn_80069074(), "pedal_r") == 0 || strcmp(name.fn_80069074(), "pedal_l") == 0) {
        if (static_cast<Struct_800331EC*>(fn_object()->unk28)->fn_vt104()) {
            Struct_8009A2A8 sound(unk40);
            sound += name;
            if (lbl_804E67C8->unk64 != 0) {
                lbl_804E67C8->unk64->fn_80048FD4(sound, false, 0.0f);
            }
        }
    }
}

// The player part of the object a script function was called on (0 if it isn't a player)
static inline Struct_801D2C88* fn_thisPlayer(gmThread* a_thread) {
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    return o->fn_vt44() != 0x62U ? 0 : static_cast<Struct_801D2C88*>(o->unk34);
}

// 0x801D4C58
static int fn_801D4C58(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801D2C88* p = fn_thisPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    if (!on) {
        p->unk3A0 = false;
        p->fn_801D31D8(0);
    } else {
        p->unk3A0 = true;
        p->unk3D8.z = 0.0f;
    }
    return GM_OK;
}

// 0x801D4D6C
static int fn_801D4D6C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801D2C88* p = fn_thisPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk3D4);
    return GM_OK;
}

// 0x801D4E4C
static int fn_801D4E4C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801D2C88* p = fn_thisPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(points, 0);
    p->fn_801D4364(points);
    return GM_OK;
}

// 0x801D4F24
static int fn_801D4F24(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801D2C88* p = fn_thisPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(x, 0);
    p->fn_801D67B0(x);
    return GM_OK;
}

// 0x801D5034
static int fn_801D5034(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801D2C88* p = fn_thisPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    gmVector3_Push(a_thread, &p->unk3D8.x);
    return GM_OK;
}

// 0x801D50EC
static int fn_801D50EC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801D2C88* p = fn_thisPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(friction, 0);
    p->unk440 = friction;
    return GM_OK;
}

// 0x801D51FC
static int fn_801D51FC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801D2C88* p = fn_thisPlayer(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(cutOff, 0);
    p->unk48C = cutOff;
    return GM_OK;
}

// The functions the scripts can call on the player
static gmFunctionEntry lbl_8039E4B0[7] = {
    {"PH_ScriptedStateEnable", fn_801D4C58},
    {"PH_GetScore", fn_801D4D6C},
    {"PH_AddToScore", fn_801D4E4C},
    {"PH_ActivateRamp", fn_801D4F24},
    {"PH_GetVelocity", fn_801D5034},
    {"PH_SetFriction", fn_801D50EC},
    {"PH_SetInputCutOff", fn_801D51FC},
};

// 0x801D530C
void fn_801D530C(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039E4B0, 7);
}

// 0x801D533C
void Struct_801D2C88::fn_801D533C(Struct_80021F3C* o, const Struct_8000A870* hit) {
    // NON-MATCHING: first draft
    if (o != 0 && o->unk24 != 0) {
        Struct_8009A2A8 type(
            static_cast<Struct_8004729C*>(o->unk24)->fn_800476D4("m_ObjectType", ""));
        if (type.fn_length() > 0) {
            if (strcmp(type.fn_80069074(), "Solid") == 0) {
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
                const Struct_80007C74* v = mover->fn_vt100();
                float speed = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
                if (speed < 0.1f) {
                    if (hit->unk0.fn_80009D00() == 2) {
                        if (unk40C == 0) {
                            unk3E4 = 1.0f;
                            unk3E9 = false;
                            fn_801D73F4(fn_object(), "OnCollideSolidSide", o->fn_80061590());
                            Struct_80007C74 impulse(unk454);
                            impulse.x = 0.0f;
                            impulse.z *= hit->unk0.z < 0.0f ? -1.0f : 1.0f;
                            mover->fn_vt128(&impulse);
                            unk485 = false;
                            unk7C0 = -1.0f;
                        }
                    } else {
                        unk488 = -1;
                        float side = unk3D8.z < 0.0f ? -1.0f : 1.0f;
                        unk3D8.x = unk3D8.y = unk3D8.z = 0.0f;
                        unk3E4 = 1.0f;
                        unk3E9 = false;
                        fn_801D73F4(fn_object(), "OnCollideSolid", o->fn_80061590());
                        Struct_80007C74 impulse(unk454);
                        impulse.z *= side;
                        mover->fn_vt128(&impulse);
                        if (unk40C != 0) {
                            mover->fn_vt114(true);
                            unk40C = 0;
                        }
                        unk485 = false;
                        unk7C0 = -1.0f;
                        fn_801D31D8(2);
                    }
                }
            } else if (strcmp(type.fn_80069074(), "CoralTree") == 0) {
                unk3E9 = true;
                unk3E4 = unk44C;
                unk3F8 = unk44C;
                unk3F0 = unk450;
                unk3FC = 1.0f;
                unk3EC = 0.0f;
                unk484 = true;
                unk485 = false;
                Struct_80007C74 pos(o->unk6C->unk10.unk30);
                fn_801D7118(fn_object(), "OnCollideCoralTree", pos, o->unk48);
                Struct_8005DF84* world = fn_object()->unk50;
                Struct_80026CAC h(o);
                if (world->unk100.fn_find(h) == -1) {
                    world->unk100.fn_80009A94(h);
                }
            } else if (strcmp(type.fn_80069074(), "SlowTerrain") == 0) {
                unk430 = o->unk48;
                unk42D = true;
                unk485 = false;
            }
        }
    }
}

// 0x801D5874
// The collision callback: passes it on, then deals with what the player ran into
static void fn_801D5874(Struct_80009DAC* self, Struct_80009DAC* other, int touch,
                        const Struct_8000A870* hit) {
    // NON-MATCHING: first draft
    Struct_80030D80* part = self->unkC;
    if (part != 0 && part->unk19 && (other->unkC == 0 || other->unkC->unk19)) {
        Struct_80021F3C* o = part->unk4;
        if (o != 0 && o->fn_vt44() == 0x62U) {
            Struct_801D2C88* p = static_cast<Struct_801D2C88*>(o->unk34);
            if (p != 0) {
                p->unk480(self, other, touch, hit);
                if (touch == 1) {
                    p->fn_801D533C(other->unkC->unk4, hit);
                }
            }
        }
    }
}

// 0x801D5944
// Casts rays ahead at 16 places across the clear width of the lane, and steers toward the best
int Struct_801D2C88::fn_801D5944(Struct_800059D4* target) {
    // NON-MATCHING: first draft
    Struct_800146B8* world = reinterpret_cast<Struct_800146B8*>(fn_object()->unk50->unk58);
    if (world != 0) {
        Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
        Struct_80007C74 pos(m.unk30);
        bool clear[16];
        float across[16];
        float dist[16];
        int i;
        for (i = 0; i < 16; i++) {
            clear[i] = true;
            across[i] = pos.z;
            dist[i] = unk320;
        }
        Struct_80009DAC* col = fn_object()->unk2C->unk14;
        int mid = 0;
        int saved = col->unk5C;
        col->unk5C = 0;
        Struct_80007C74 from(pos);
        from.y += 0.05f + unk324;
        Struct_80007C74 left(from);
        left.z -= 100.0f;
        Struct_80007C74 right(from);
        right.z += 100.0f;
        Struct_8000A870 hit;
        if (world->fn_80015018(&from, &left, &hit, 6, (unsigned int)fn_object()->unk60[0])) {
            left = hit.unkC;
        }
        if (world->fn_80015018(&from, &right, &hit, 6, (unsigned int)fn_object()->unk60[0])) {
            right = hit.unkC;
        }
        float width;
        for (i = 0; i < 16; i++) {
            from = left;
            width = (right.z - left.z) * 0.0625f;
            from.z = (0.5f + i) * width + left.z;
            across[i] = from.z;
            if (from.z < target->z) {
                mid = i;
            }
            Struct_80007C74 to(from);
            to.x += unk320;
            to.y = 0.01f + unk324;
            if (world->fn_80015144(unk324, &from, &to, &hit, 6,
                                   (unsigned int)fn_object()->unk60[0])) {
                Struct_80030D80* part = hit.unk24->unkC;
                if (part != 0) {
                    Struct_80021F3C* o = part->unk4;
                    Struct_80023F8C* script;
                    if (o != 0 && (script = o->unk24) != 0) {
                        Struct_8009A2A8 type(static_cast<Struct_8004729C*>(script)
                                                 ->fn_800476D4("m_ObjectType", ""));
                        if (type.fn_length() > 0) {
                            if (strcmp(type.fn_80069074(), "Solid") == 0) {
                                clear[i] = false;
                                from -= hit.unkC;
                                dist[i] = lbl_8039E4E8[1] * sqrtf(from.fn_lengthSq());
                            } else if (strcmp(type.fn_80069074(), "CoralTree") == 0) {
                                clear[i] = false;
                                from -= hit.unkC;
                                dist[i] = lbl_8039E4E8[2] * sqrtf(from.fn_lengthSq());
                            } else if (strcmp(type.fn_80069074(), "SlowTerrain") == 0) {
                                clear[i] = false;
                                from -= hit.unkC;
                                dist[i] = lbl_8039E4E8[3] * sqrtf(from.fn_lengthSq());
                            } else if (strcmp(type.fn_80069074(), "Ramp") == 0) {
                                dist[i] = lbl_8039E4E8[0];
                            } else {
                                from -= hit.unkC;
                                dist[i] = sqrtf(from.fn_lengthSq());
                            }
                        } else {
                            from -= hit.unkC;
                            dist[i] = sqrtf(from.fn_lengthSq());
                        }
                    } else {
                        clear[i] = false;
                        from -= hit.unkC;
                        dist[i] = sqrtf(from.fn_lengthSq());
                    }
                } else {
                    clear[i] = false;
                    from -= hit.unkC;
                    dist[i] = sqrtf(from.fn_lengthSq());
                }
            }
            if (clear[i]) {
                dist[i] *= lbl_8039E4E8[4];
            }
        }
        fn_object()->unk2C->unk14->unk5C = saved;
        float bestDist = -1.0f;
        int best = 0;
        for (i = 0; i < 16; i++) {
            if (i == mid && clear[i]) {
                dist[i] *= 2.0f;
            }
            if (dist[i] > bestDist) {
                bestDist = dist[i];
                best = i;
            } else if (bestDist == dist[i]) {
                if (fabsf(across[i] - pos.z) < fabsf(across[best] - pos.z)) {
                    best = i;
                    bestDist = dist[i];
                }
            }
        }
        if (fabsf(across[best] - pos.z) < width / 3.0f) {
            return 0;
        }
        if (across[best] < pos.z) {
            return -1;
        }
        return 1;
    }
    return 0;
}

// 0x801D67B0
void Struct_801D2C88::fn_801D67B0(float x) {
    // NON-MATCHING: first draft
    Struct_801D1ECC* ramps = fn_801D43C4();
    if (ramps == 0) {
        return;
    }
    const RwV3d& p = fn_object()->unk6C->unk10.unk30;
    Struct_800059D4 pos;
    pos.x = p.x;
    pos.y = p.y;
    pos.z = p.z;
    Struct_801D20F8_Hit hit;
    if (ramps->fn_801D20F8(&pos, unk474, &hit)) {
        unk7C0 = x;
        unk7C4 = fn_object()->unk6C->unk10.unk30.x;
        unk410 = hit.unk0;
        if (unk428 <= unk420) {
            fn_801D4364(unk424);
            fn_800DA790(fn_object(), "OnConsecutiveJumps");
        }
        unk3E8 = false;
        unk3E9 = true;
        unk3F4 = unk3E4;
        unk3FC = fn_clamp(unk3D8.x / (unk3E4 * unk438), lbl_804E5DBC, lbl_804E5DC0);
        unk3F8 = hit.unk8;
        unk3F0 = hit.unkC;
        unk3EC = 0.0f;
        unk3A4 = true;
        unk404 = hit.unk4 * (unk3FC * 0.75f + 0.25f);
        unk408 = hit.unk10;
        unk40C = 1;
        unk485 = false;
        fn_800DA790(fn_object(), "OnAutoBoost");
        fn_801D4364(hit.unk14);
    }
}

// 0x801D76F8
Struct_8001C9D4* Struct_801D2C88::fn_vt54(int* count) {
    *count = 17;
    return unk490;
}
