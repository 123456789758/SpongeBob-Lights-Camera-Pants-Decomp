// Charge!: The charger's part: a character that carries a charge from the chargers to the
// checkpoints, steered by a pad or by itself. Its states are walking about, held by a script, being
// charged and discharging at a checkpoint. Then the charger's scripts' functions (Charge_*) and
// their registering. The file name and the names in it are made up.
#include "game/minigames/chumbucket/charge/unk_800DF5FC.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/chumbucket/charge/unk_802B6AFC.h"
#include "game/unk_ids.h"
#include "engine/math/unk_80007C74.h"
#include "engine/system/unk_8002096C.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "gmCallScript.h"
#include <math.h>
#include <stdio.h>

// unk_802B603C.cpp: what the part of a type 0x8F object does with the object that charges it
extern "C" void fn_802B634C(Struct_8002CE84* part, Struct_80021F3C* o, float dt);

// The vector's default constructor, inline here (the target never calls it)
inline Struct_80007C74::Struct_80007C74() {}

// Takes p, a place in o's parent's frame, to the world (if it has a parent)
static inline void fn_toWorld(Struct_80021F3C* o, Struct_80007C74& p) {
    if (o->fn_80022E30()->fn_parent() != 0) {
        RwMatrixTag* m = &o->fn_80022E30()->fn_parent()->fn_80023F9C()->unk6C->unk10;
        float x = m->pos.x + (p.z * m->at.x + (p.x * m->right.x + p.y * m->up.x));
        float y = m->pos.y + (p.z * m->at.y + (p.x * m->right.y + p.y * m->up.y));
        float z = m->pos.z + (p.z * m->at.z + (p.x * m->right.z + p.y * m->up.z));
        p.x = x;
        p.y = y;
        p.z = z;
    }
}

// Where o's frame puts it (in its parent's frame, if it has one)
static inline Struct_80007C74 fn_placeOf(Struct_80021F3C* o) {
    Struct_80007C74 p(o->unk6C->unk10.pos);
    return p;
}

// Where o is in the world: its frame's place, taken through its parent's frame if it has one
static inline Struct_80007C74 fn_worldPos(Struct_80021F3C* o) {
    Struct_80007C74 p(o->unk6C->unk10.pos);
    fn_toWorld(o, p);
    return p;
}

// Whether the button (mapped) is held
static inline bool fn_isHeld(const Struct_80029550* pad, int button) {
    int i = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << i)) != 0;
}

// The speed the animation moves at, and how long it is (0 if it isn't there)
static inline float fn_animSpeed(const Struct_8001C9D4& a) {
    return a.unk0 != 0 ? a.unk0->unk14 : 0.0f;
}
static inline float fn_animLength(const Struct_8001C9D4& a) {
    return a.unk0 != 0 ? a.unk0->unk8 : 0.0f;
}

// Scales the axes of m
static inline void fn_scaleAxes(RwMatrixTag& m, const Struct_80007C74& scale) {
    m.right.x *= scale.x;
    m.right.y *= scale.x;
    m.right.z *= scale.x;
    m.up.x *= scale.y;
    m.up.y *= scale.y;
    m.up.z *= scale.y;
    m.at.x *= scale.z;
    m.at.y *= scale.z;
    m.at.z *= scale.z;
}

// The script of o
static inline Struct_8004729C* fn_scriptOf(Struct_80021F3C* o) {
    return o->unk24;
}

// 0x800DF5FC
Struct_800DF6D0::~Struct_800DF6D0() {
}

// 0x800DF6D0
// Makes the charger's part for o from its data
Struct_800DF6D0* fn_800DF6D0(Struct_80021F3C* o, Struct_800DF6D0_Data* data) {
    Struct_800DF6D0* part = (Struct_800DF6D0*)fn_800959F4(sizeof(Struct_800DF6D0), 0);
    new (part) Struct_800DF6D0;
    part->fn_vt10(o);
    part->fn_800BEBE8(data, true);
    part->unk564 = data->unkC8;
    part->unk568 = data->unkC4;
    part->unk574.unk0 = data->unkCC;
    part->unk574.unk4 = data->unkD0;
    part->unk53C = data->unkD4;
    part->unk56C = data->unkD8;
    part->unk560 = data->unkDC;
    if (o->unk28 != 0 && o->unk28->fn_vt4C() == 3) {
        o->unk28->fn_vt64(0x409);
    }
    fn_800E3708(lbl_804E6770);
    return part;
}

// 0x800DF8A4
// Releases it
void Struct_800DF6D0::fn_vt0C() {
    this->~Struct_800DF6D0();
    fn_80095A24(this);
}

// 0x800DF8E8
// Switches it on: finds the checkpoints and the chargers (by name and number), and the object
// that's after it
bool Struct_800DF6D0::fn_vt14() {
    bool result = Struct_800BE874::fn_vt14();
    int i;
    for (i = 1; i <= unk564; i++) {
        char name[0x40];
        if (i < 10) {
            sprintf(name, "%s0%d", unk568, i);
        } else {
            sprintf(name, "%s%d", unk568, i);
        }
        Struct_80021F3C* o = fn_owner()->unk50->fn_8005E4E0(name);
        if (o != 0) {
            unk540.fn_add() = o;
            unk550.fn_80009A94(0.0f);
        }
    }
    for (i = 1; i <= unk574.unk4; i++) {
        char name[0x40];
        if (i < 10) {
            sprintf(name, "%s0%d", unk574.unk0, i);
        } else {
            sprintf(name, "%s%d", unk574.unk0, i);
        }
        Struct_80021F3C* o = fn_owner()->unk50->fn_8005E4E0(name);
        if (o != 0) {
            unk574.unk8.fn_add() = o;
        }
    }
    Struct_80021F3C* chaser = fn_owner()->unk50->fn_8005E4E0(unk56C);
    unk570 = chaser;
    return result;
}

// 0x800DFB08
void Struct_800DF6D0::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x800DFB28
// Does nothing
void fn_800DFB28() {
}

// 0x800DFB2C
// Names its animations
void Struct_800DF6D0::fn_vt58() {
    unk39C[0].unk14 = 2;
    unk39C[0].unk28 = "Idle";
    unk39C[1].unk14 = 2;
    unk39C[1].unk28 = "Walk";
    unk39C[2].unk14 = 2;
    unk39C[2].unk28 = "Run";
    unk39C[3].unk14 = 2;
    unk39C[3].unk28 = "Turn";
    unk39C[4].unk14 = 2;
    unk39C[4].unk28 = "Attack";
    unk39C[5].unk14 = 2;
    unk39C[5].unk28 = "Generate";
    unk39C[6].unk14 = 8;
    unk39C[6].unk28 = "Zapped";
    unk39C[6].unk20 = 1.0f;
    unk39C[7].unk14 = 8;
    unk39C[7].unk28 = "BigZapped";
    unk39C[7].unk20 = 0.5f;
}

// 0x800DFC44
// Switches to a state, undoing what the old one set up and setting up the new one
void Struct_800DF6D0::fn_800DFC44(int state) {
    if (state != unk520) {
        switch (unk520) {
        case 2:
            if (state != 1) {
                unk524.unk0 = 0;
            }
            break;
        case 3: {
            if (state != 1) {
                unk534.unk0 = 0;
            }
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
            mover->fn_vt64(0x409);
            mover->fn_vt98(0.0f);
            mover->fn_vt54(0);
            break;
        }
        case 1: {
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
            mover->fn_vt64(0x409);
            mover->fn_vt98(0.0f);
            mover->fn_vt54(0);
            break;
        }
        }
        switch (state) {
        case 0:
            break;
        case 1: {
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
            mover->fn_vt64(0x400);
            mover->fn_vt98(fn_animSpeed(unk39C[2]));
            mover->fn_vt54(0);
            break;
        }
        case 2:
            unk524.unk4 = 0;
            unk530 = false;
            break;
        case 3: {
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
            mover->fn_vt64(0x400);
            mover->fn_vt98(fn_animSpeed(unk39C[2]));
            mover->fn_vt54(0);
            unk534.unk4 = 0;
            break;
        }
        }
        unk520 = state;
    }
}

// 0x800DFE90
// Steps it on by dt: what its state does, what the object that's after it does about it, and the
// charge going down
void Struct_800DF6D0::fn_vt2C(float dt) {
    switch (unk520) {
    default:
    case 0:
        fn_800DFFE8(dt);
        break;
    case 1:
        fn_800E07D4();
        break;
    case 2:
        fn_800E0AB4(dt);
        break;
    case 3:
        fn_800E13B4();
        break;
    }
    Struct_80021F3C* target = fn_getObject(unk570);
    if (target != 0 && target->fn_vt44() == 0x8F) {
        fn_802B634C(target->unk34, fn_owner(), dt);
    }
    if (unk520 != 2 && unk51C > 0.000001f) {
        unk51C = -((dt * fn_800BF968(2, 0, unk150)) - unk51C);
    }
    fn_800E2BE0();
    fn_vt70(dt);
}

// 0x800DFFE8
// The idle state: steered by its pad along and across where the camera looks (a button uses the
// checkpoint next to it), or by itself
void Struct_800DF6D0::fn_800DFFE8(float dt) {
    Struct_80021F3C* o = fn_owner();
    Struct_8001DA18* anim;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    anim = o->unk30;
    fn_800BF8D8(&unk39C[2]);
    if (unk148 >= 0) {
        Struct_8010BFDC* view = fn_view(unk14C);
        Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float side = pad->fn_80029FFC(0) / 127.0f;
            float forward = pad->fn_80029FFC(1) / 127.0f;
            if (camera != 0) {
                RwMatrixTag* ltm = RwFrameGetLTM(camera->unk6C);
                Struct_80007C74 at(ltm->at);
                Struct_80007C74 right(ltm->right);
                Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
                Struct_80007C74 flat;
                flat = at;
                flat.y = 0.0f;
                fn_normalize(flat);
                flat *= -forward;
                dir += flat;
                flat = right;
                flat.y = 0.0f;
                fn_normalize(flat);
                flat *= -side;
                dir += flat;
                dir *= unk144;
                float scale = unk68.unkD4;
                float speed = scale * sqrtf(dir.fn_lengthSq());
                float top = unk144 * scale;
                if (speed > top) {
                    speed = top;
                }
                if (speed < unk144 / 10.0f) {
                    speed = 0.0f;
                }
                fn_normalize(dir);
                mover->fn_vt98(speed);
                if (speed > 0.000001f) {
                    mover->fn_vt8C(&dir);
                    mover->fn_vt54(1);
                } else {
                    mover->fn_vt54(0);
                }
            }
            if (fn_justPressed(pad, 0x12) && unk520 != 2) {
                fn_800E26EC();
            }
        } else {
            mover->fn_vt54(0);
        }
        unk68.fn_8001CE00(anim);
        fn_800E25B0(mover, anim);
        unk68.fn_8001CE54();
    } else {
        if (unk590) {
            fn_800C0580(mover);
        }
        fn_800E1B34(dt);
        if (unk590) {
            fn_800BFA38(mover, false, dt);
        }
        unk68.fn_8001CE00(anim);
        fn_800E25B0(mover, anim);
        unk68.fn_8001CE54();
    }
}

// 0x800E07D4
// Just steps its walking animations (while a script has it)
void Struct_800DF6D0::fn_800E07D4() {
    Struct_80021F3C* o = fn_owner();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    unk68.fn_8001CE00(anim);
    fn_800E25B0(mover, anim);
    unk68.fn_8001CE54();
}

// 0x800E083C
// Tells the script of o that other has touched it
void Struct_800DF6D0::fn_800E083C(Struct_80021F3C* o, Struct_80021F3C* other) {
    if (o != 0) {
        Struct_8004729C* script = o->unk24;
        Struct_8004729C* otherScript = other->unk24;
        if (script != 0 && otherScript != 0) {
            if (gmCallScript::BeginObject("OnCharge", &script->unk18, script->fn_8004724C(),
                                          true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamUser(otherScript->fn_8004724C());
                gmCallScript::End();
            }
        }
    }
}

// 0x800E0AB4
// The being-charged state: stands on the charger facing its way (until it's pressed the button, or
// by itself once it's run down), then takes its charge until it's full. Once it's charged with the
// button it walks off the charger.
void Struct_800DF6D0::fn_800E0AB4(float dt) {
    Struct_80021F3C* const owner = fn_owner();
    Struct_8001DA18* anim = owner->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(owner->unk28);
    Struct_80021F3C* charger = fn_getObject(unk524.unk0);
    switch (unk524.unk4) {
    case 0:
        if (unk148 >= 0) {
            if (!unk530 || unk51C > 0.999999f) {
                if (unk530) {
                    // Away from it, backwards
                    Struct_80031DC8_Matrix m = charger->unk6C->unk10;
                    Struct_80007C74 dir(m.at);
                    dir *= -1.0f;
                    mover->fn_vt8C(&dir);
                    mover->fn_vt98(unk144);
                    mover->fn_vt54(1);
                } else {
                    fn_800DFFE8(dt);
                }
            } else {
                mover->fn_vtB0(0.0f);
                mover->fn_vt54(0);
                mover->fn_vt12C();
                if (charger != 0) {
                    // Faces the way it does (keeping its own size), and is pushed to where it is
                    Struct_80031DC8_Matrix faced = charger->unk6C->unk10;
                    fn_80094B58((Struct_80007BC8*)&faced, 0);
                    Struct_80031DC8_Matrix mine = owner->unk6C->unk10;
                    Struct_80007C74 pos(mine.pos);
                    Struct_80007C74 push(faced.pos);
                    Struct_80007C74 scale;
                    fn_80094F10(&mine, &scale);
                    faced.pos.x = pos.x;
                    faced.pos.y = pos.y;
                    faced.pos.z = pos.z;
                    fn_scaleAxes(faced, scale);
                    faced.flags &= ~0x20000;
                    RwFrameTransform(owner->unk6C, &faced, 0);
                    push -= pos;
                    mover->fn_vt118(&push, false);
                }
                unk68.fn_8001CE00(anim);
                unk39C[0].unkC = 1.0f;
                unk68.fn_8001CE54();
            }
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0 && fn_isHeld(pad, 0x12) && !unk530) {
                unk530 = true;
                unk524.unk4 = 1;
                unk52C = fn_animLength(unk39C[5]);
                fn_800E083C(charger, owner);
                fn_charge(dt);
            }
        } else if (unk51C <= 0.999999f) {
            unk524.unk4 = 1;
            unk52C = fn_animLength(unk39C[5]);
            fn_800E083C(charger, owner);
            fn_charge(dt);
            unk58C = 0.0f;
        } else {
            fn_800DFFE8(dt);
        }
        break;
    case 1:
        mover->fn_vt54(0);
        mover->fn_vt12C();
        mover->fn_vtB0(0.0f);
        if (charger != 0) {
            // Faces the way it does (keeping its own size), and is pushed to where it is
            Struct_80031DC8_Matrix faced = charger->unk6C->unk10;
            fn_80094B58((Struct_80007BC8*)&faced, 0);
            Struct_80031DC8_Matrix mine = owner->unk6C->unk10;
            Struct_80007C74 pos(mine.pos);
            Struct_80007C74 push(faced.pos);
            Struct_80007C74 scale;
            fn_80094F10(&mine, &scale);
            faced.pos.x = pos.x;
            faced.pos.y = pos.y;
            faced.pos.z = pos.z;
            fn_scaleAxes(faced, scale);
            faced.flags &= ~0x20000;
            RwFrameTransform(owner->unk6C, &faced, 0);
            push -= pos;
            mover->fn_vt118(&push, false);
        }
        unk52C -= dt;
        fn_800E083C(charger, owner);
        unk51C += dt * fn_800BF968(1, false, unk150);
        if (unk51C > 0.999999f) {
            unk51C = 1.0f;
            unk524.unk4 = 0;
        }
        unk68.fn_8001CE00(anim);
        unk39C[5].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    default:
        fn_800DFC44(0);
        break;
    }
}

// 0x800E13B4
// The discharging state: turns to the checkpoint, attacks it (telling its script half way
// through, and taking it), and goes back to idling once the attack's done
void Struct_800DF6D0::fn_800E13B4() {
    Struct_80021F3C* owner = fn_owner();
    Struct_8001DA18* anim = owner->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(owner->unk28);
    Struct_80021F3C* target = fn_findObject(unk534.unk0);
    if (target == 0) {
        unk534.unk4 = -1;
    }
    switch (unk534.unk4) {
    case 0: {
        // Stops, and starts turning
        mover->fn_vt54(0);
        mover->fn_vt12C();
        mover->fn_vtB0(0.0f);
        unk534.unk4 = 1;
        unk68.fn_8001CE00(anim);
        unk39C[3].unkC = 1.0f;
        unk68.fn_8001CE54();
        // (The original stores the offset twice)
        Struct_80007C74 at(target->unk6C->unk10.pos);
        at = target->unk6C->unk10.pos;
        fn_toWorld(target, at);
        mover->fn_vt8C(&at);
        mover->fn_vt54(2);
        break;
    }
    case 1: {
        // Turning
        unk68.fn_8001CE00(anim);
        unk39C[3].unkC = 1.0f;
        unk68.fn_8001CE54();
        if (mover->fn_vt50() == 0) {
            unk534.unk4 = 2;
        } else {
            Struct_80007C74 at(target->unk6C->unk10.pos);
            fn_toWorld(target, at);
            mover->fn_vt8C(&at);
            mover->fn_vt54(2);
        }
        break;
    }
    case 2:
        // Attacking, up to where it's discharged
        unk68.fn_8001CE00(anim);
        unk39C[4].unkC = 1.0f;
        unk68.fn_8001CE54();
        if (unk39C[4].fn_phase() > 0.5f) {
            unk534.unk4 = 3;
            Struct_8004729C* script = fn_scriptOf(target);
            Struct_8004729C* ownerScript = fn_scriptOf(owner);
            if (script != 0 && ownerScript != 0) {
                if (gmCallScript::BeginObject("OnDischarge", &script->unk18, script->fn_8004724C(),
                                              false)) {
                    gmCallScript::Thread()->m_user = (int)target;
                    gmCallScript::AddParamUser(ownerScript->fn_8004724C());
                    gmCallScript::End();
                }
            }
            if (target->fn_vt44() == 0x90) {
                fn_802B70D8(target->unk34, owner);
                // Leaves it alone for a while
                for (unsigned int i = 0; i < unk540.unk4; i++) {
                    if (fn_getObject(unk540.unk0[i]) == target) {
                        float& wait = unk550.unk0[i];
                        wait = unk560 * fn_800BF968(4, false, unk150);
                        break;
                    }
                }
            }
        }
        break;
    case 3:
        // The rest of the attack (it's done once the animation's at its end, or has started again)
        if (unk39C[4].fn_phase() > 0.9f || unk39C[4].fn_phase() <= 0.5f) {
            unk534.unk4 = -1;
            unk68.fn_8001CE00(anim);
            unk39C[0].unkC = 1.0f;
            unk68.fn_8001CE54();
        } else {
            unk68.fn_8001CE00(anim);
            unk39C[4].unkC = 1.0f;
            unk68.fn_8001CE54();
        }
        break;
    default:
        fn_800DFC44(0);
        break;
    }
}

// The name of o
static inline const char* fn_nameOf(const Struct_80021F3C* o) {
    return o->unk48.unk0;
}

// The speed, scaled by what p's charge gives it
static inline float fn_scaled(Struct_800BE874* p, float speed, float charge) {
    return speed * p->fn_800BF968(3, false, charge);
}

// 0x800E1B34
// Where it goes by itself: while it's charged, to the checkpoint that's the best to take (one
// that isn't its own, near the middle of its own ones; taken ones, and even more the ones of a
// player with a pad, are worth less, as are the ones it's just been to), using it once it's there.
// With no charge, to the nearest charger that no other one is going to.
void Struct_800DF6D0::fn_800E1B34(float dt) {
    Struct_80021F3C* owner = fn_owner();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(owner->unk28);
    const char* name = fn_nameOf(owner);
    Struct_80007C74 pos(owner->unk6C->unk10.pos);
    mover->fn_vt64(0x400);
    mover->fn_vt98(fn_scaled(this, fn_animSpeed(unk39C[2]), unk150));
    if (unk51C > 0.000001f) {
        if (unk540.unk4 != 0) {
            // The middle of the checkpoints it has (or where it is)
            Struct_80007C74 middle(0.0f, 0.0f, 0.0f);
            int count = 0;
            for (unsigned int i = 0; i < unk540.unk4; i++) {
                Struct_80021F3C* o = fn_getObject(unk540.unk0[i]);
                if (o != 0 && o->fn_vt44() == 0x90 && strcmp(fn_802B7220(o->unk34), name) == 0) {
                    Struct_80007C74 at = fn_worldPos(o);
                    middle.x += at.x;
                    middle.z += at.z;
                    count++;
                }
            }
            if (count != 0) {
                float scale = 1.0f / (float)count;
                middle.x *= scale;
                middle.z *= scale;
            } else {
                middle.x = owner->unk6C->unk10.pos.x;
                middle.z = owner->unk6C->unk10.pos.z;
            }
            // The best of the others
            Struct_80021F3C* found = 0;
            float best = 1000.0f;
            float dist;
            Struct_80007C74 target;
            for (unsigned int i = 0; i < unk540.unk4; i++) {
                unk550.unk0[i] -= dt;
                Struct_80021F3C* o = fn_findObject(unk540.unk0[i]);
                if (o != 0 && o->fn_vt44() == 0x90) {
                    Struct_8002CE84* checkpoint = o->unk34;
                    if (strcmp(fn_802B7220(checkpoint), name) != 0) {
                        Struct_80007C74 at = fn_worldPos(o);
                        Struct_80007C74 fromMiddle = at - middle;
                        fromMiddle.y = 0.0f;
                        float cost = sqrtf(fromMiddle.fn_lengthSq());
                        if (*fn_802B7220(checkpoint) != 0) {
                            cost += 100.0f * (1.0f - fn_800BF968(4, false, unk150));
                            Struct_8005DF84* world = owner->unk50;
                            Struct_80021F3C* holder =
                                world->fn_8005E4E0(fn_802B7220(checkpoint));
                            if (holder != 0
                                && static_cast<Struct_800BE874*>(holder->unk34)->unk148 >= 0) {
                                cost += 5.0f * (1.0f - fn_800BF968(4, false, unk150));
                            }
                        }
                        if (unk550.unk0[i] > 0.0f) {
                            cost += 100.0f;
                        }
                        if (cost < best) {
                            best = cost;
                            found = o;
                            target = at;
                            Struct_80007C74 d = at - pos;
                            dist = sqrtf(d.fn_lengthSq());
                        }
                    }
                }
            }
            if (found != 0) {
                unk590 = dist > unk53C;
                target.y = pos.y;
                mover->fn_vt8C(&target);
                mover->fn_vt54(1);
                if (!unk590) {
                    fn_800E26EC();
                }
            }
        } else {
            mover->fn_vt54(0);
        }
    } else if (unk540.unk4 != 0) {
        // The nearest charger nobody else is going to
        Struct_80021F3C* found = 0;
        float best = 1000.0f;
        Struct_80007C74 target;
        for (unsigned int i = 0; i < unk574.unk8.unk4; i++) {
            Struct_80021F3C* o = fn_findObject(unk574.unk8.unk0[i]);
            if (o != 0) {
                Struct_80007C74 at(o->unk6C->unk10.pos);
                Struct_80007C74 d = pos - at;
                float dist = sqrtf(d.fn_lengthSq());
                if (dist < best) {
                    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(owner->unk50);
                    int j;
                    unsigned int players = world->fn_players().fn_count();
                    for (j = 0; j < players; j++) {
                        Struct_80026CAC h = world->fn_players()[j];
                        Struct_80021F3C* other = fn_getObject(h);
                        if (other != 0 && other != owner && other->fn_vt44() == 0x30) {
                            Struct_800DF6D0* part = static_cast<Struct_800DF6D0*>(other->unk34);
                            if (part != 0 && fn_getObject(part->unk524.unk0) == o) {
                                break;
                            }
                        }
                    }
                    if (j >= players) {
                        best = dist;
                        found = o;
                        target = at;
                    }
                }
            }
        }
        if (found != 0) {
            unk590 = true;
            target.y = pos.y;
            mover->fn_vt8C(&target);
            mover->fn_vt54(1);
        } else {
            mover->fn_vt54(0);
        }
    } else {
        mover->fn_vt54(0);
    }
}

// 0x800E25B0
// Blends the walking animations as the object speeds up and slows down
void Struct_800DF6D0::fn_800E25B0(Struct_800331EC* mover, Struct_8001DA18* anim) {
    float speed = mover->fn_vtAC();
    if (mover->fn_vt50() & 4) {
        unk39C[3].unkC = 1.0f;
        return;
    }
    if (unk68.fn_8001CF74(speed, &unk39C[0], &unk39C[1])) {
        if (speed > 0.001f) {
            unk39C[1].unkC = 1.0f;
            unk39C[0].unkC = -1.0f;
            anim->fn_vt64(speed, 8);
        }
    } else if (!unk68.fn_8001CF74(speed, &unk39C[1], &unk39C[2])
               && unk68.fn_8001CF74(speed, &unk39C[2], 0)) {
        anim->fn_vt64(speed, 0x10);
    }
}

// 0x800E26EC
// Tells the script of the closest of the checkpoints (if it's close enough) that it's
// charged
void Struct_800DF6D0::fn_800E26EC() {
    if (unk51C > 0.000001f) {
        Struct_80021F3C* found = 0;
        Struct_80007C74 pos = fn_placeOf(fn_owner());
        float nearest = unk53C;
        for (unsigned int i = 0; i < unk540.unk4; i++) {
            Struct_80021F3C* o = fn_findObject(unk540.unk0[i]);
            if (o != 0) {
                Struct_80007C74 at(o->unk6C->unk10.pos);
                fn_toWorld(o, at);
                at -= pos;
                at.y = 0.0f;
                float dist = at.fn_length();
                if (dist < nearest) {
                    nearest = dist;
                    found = o;
                }
            }
        }
        if (found != 0) {
            Struct_8004729C* script = fn_scriptOf(found);
            Struct_8004729C* ownerScript = fn_scriptOf(fn_owner());
            if (script != 0 && ownerScript != 0) {
                if (gmCallScript::BeginObject("OnInteract", &script->unk18, script->fn_8004724C(),
                                              true)) {
                    gmCallScript::Thread()->m_user = (int)found;
                    gmCallScript::AddParamUser(ownerScript->fn_8004724C());
                    gmCallScript::End();
                }
            }
        }
    }
}

// 0x800E2BE0
// Pushes the object away from the first of the checkpoints that it's too close to
void Struct_800DF6D0::fn_800E2BE0() {
    Struct_80021F3C* owner = fn_owner();
    Struct_80031DC8_Matrix m = owner->unk6C->unk10;
    Struct_80007C74 pos(m.pos);
    for (unsigned int i = 0; i < unk540.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(unk540.unk0[i]);
        if (o != 0) {
            Struct_80007C74 at = fn_worldPos(o);
            Struct_80007C74 offset = at - pos;
            offset.y = 0.0f;
            Struct_80007C74 dir = offset;
            float dist = sqrtf(offset.fn_lengthSq());
            if (dist < 0.4f && dist > 0.000001f) {
                float inv = 1.0f / dist;
                dir *= inv;
                Struct_80007C74 push = dir * -(0.4f - dist);
                static_cast<Struct_800331EC*>(owner->unk28)->fn_vt118(&push, false);
                return;
            }
        }
    }
}

// The charger's part for the object a script's function was called on (0 if it isn't a charger)
static inline Struct_800DF6D0* fn_chargerPart(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x30) {
        return 0;
    }
    return static_cast<Struct_800DF6D0*>(o->unk34);
}

// 0x800E2F40
// Sets the object that charges it (by name), or takes it away
int fn_800E2F40(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_800DF6D0* part = fn_chargerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (*name != 0) {
        part->unk524.unk0 = part->fn_owner()->unk50->fn_8005E4E0(name);
        if (fn_getObject(part->unk524.unk0) != 0) {
            part->fn_800DFC44(2);
        } else {
            return GM_EXCEPTION;
        }
    } else {
        part->unk524.unk0 = 0;
        if (part->unk520 == 2) {
            part->fn_800DFC44(0);
        }
    }
    return GM_OK;
}

// 0x800E30AC
// Changes its charge by the given amount (it stays between 0 and 1)
int fn_800E30AC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(amount, 0);
    Struct_800DF6D0* part = fn_chargerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk51C += amount;
    if (part->unk51C > 1.0f) {
        part->unk51C = 1.0f;
    } else if (part->unk51C < 0.0f) {
        part->unk51C = 0.0f;
    }
    return GM_OK;
}

// 0x800E31E8
// Gets how much the charger is charged
int fn_800E31E8(gmThread* a_thread) {
    Struct_800DF6D0* part = fn_chargerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(part->unk51C);
    return GM_OK;
}

// 0x800E32B4
// Has the charger discharge at the checkpoint with the given name
int fn_800E32B4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_800DF6D0* part = fn_chargerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (*name != 0) {
        part->unk534.unk0 = part->fn_owner()->unk50->fn_8005E4E0(name);
        if (fn_getObject(part->unk534.unk0) != 0) {
            part->fn_800DFC44(3);
        } else {
            return GM_EXCEPTION;
        }
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800E3404
// Takes the object with the given name out of the charger's checkpoints
int fn_800E3404(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_800DF6D0* part = fn_chargerPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (*name != 0) {
        Struct_80021F3C* o = part->fn_owner()->unk50->fn_8005E4E0(name);
        if (o != 0) {
            for (unsigned int i = 0; i < part->unk540.unk4; i++) {
                if (fn_getObject(part->unk540.unk0[i]) == o) {
                    if (i < part->unk540.unk4) {
                        part->unk540.fn_erase(i);
                    }
                    break;
                }
            }
        } else {
            return GM_EXCEPTION;
        }
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800E35A4
// Has a script take the charger over (if on), or gives it back: to being charged or discharging
// (if what it was doing that at is still there), or walking about
int fn_800E35A4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800DF6D0* part = fn_chargerPart(o);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (on != 0) {
        part->fn_800DFC44(1);
    } else if (fn_getObject(part->unk524.unk0) != 0) {
        part->fn_800DFC44(2);
    } else if (fn_getObject(part->unk534.unk0) != 0) {
        part->fn_800DFC44(3);
    } else {
        part->fn_800DFC44(0);
    }
    return GM_OK;
}

// What the charger's scripts can call
gmFunctionEntry lbl_8039B370[6] = {
    {"Charge_SetChargerObject", fn_800E2F40},
    {"Charge_ModifyCharge", fn_800E30AC},
    {"Charge_GetCharge", fn_800E31E8},
    {"Charge_StartDischarge", fn_800E32B4},
    {"Charge_RemoveCheckpoint", fn_800E3404},
    {"Charge_SetScriptedState", fn_800E35A4},
};

// 0x800E3708
// Registers them on the objects' type
void fn_800E3708(gmMachine* machine) {
    machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039B370, 6);
}
