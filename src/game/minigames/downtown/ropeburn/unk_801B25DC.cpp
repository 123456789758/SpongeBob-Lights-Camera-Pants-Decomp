// Rope Burn: The battery carrier's behaviour part: it walks its player about the winch puzzle by
// its pad or by itself, picks up batteries and puts them in the winches' sockets or back on the
// floor, plays its animations, calls its script, and the scripts' functions for it. The file name
// and the names in it are made up.
// NON-MATCHING: 4 functions

#include "game/minigames/downtown/ropeburn/unk_801B25DC.h"
#include "game/minigames/downtown/ropeburn/unk_801B560C.h"
#include "game/players/unk_800BE874.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/downtown/ropeburn/unk_8019023C.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/unk_ids.h"
#include "engine/math/unk_80007C74.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/system/unk_80020014.h"
#include "gmCallScript.h"

// 0x80007C74 (the out-of-line copy)
inline Struct_80007C74::Struct_80007C74() {
    // NON-MATCHING: first draft
}

// Whether the button has just been pressed
static inline bool fn_pressed(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    unsigned char bit = pad->unkC != 0 ? pad->unkC[button] : button;
    unsigned int mask = 1 << bit;
    bool pressed = false;
    if ((pad->unk18 & mask) != 0 && (pad->unk14 & mask) == 0) {
        pressed = true;
    }
    return pressed;
}

// Whether p is on the side of from that d points to
static inline bool fn_isTowards(const Struct_80007C74& d, const Struct_80007C74& p, const Struct_80007C74& from) {
    Struct_80007C74 way(p);
    way -= from;
    return fn_dot(d, way) > 0.0f;
}

inline void Struct_801B2660::fn_setState(int state) {
    // NON-MATCHING: first draft
    if (unk580 != state) {
        switch (unk580) {
            case 1: {
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
                mover->fn_vt64(0x409);
                mover->fn_vt98(0.0f);
                mover->fn_vt54(0);
                break;
            }
        }
        switch (state) {
            case 1: {
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
                mover->fn_vt64(0x400);
                mover->fn_vt98(unk39C[2].unk0 != 0 ? unk39C[2].unk0->unk14 : 0.0f);
                mover->fn_vt54(0);
                break;
            }
            case 2:
                unk584 = 0;
                break;
        }
        unk580 = state;
    }
}

inline void Struct_801B2660::fn_stepAside(Struct_800331EC* mover, const Struct_80007C74& p, float dt) {
    // NON-MATCHING: first draft
    unk310 = *mover->fn_vt80();
    unk31C = true;
    if (unk334 <= 0.0f) {
        unk328 = unk310;
    }
    unk334 = 0.5f;
    float t = 2.0f * dt;
    Struct_80007C74 step = p - unk328;
    step *= t;
    step += unk328;
    mover->fn_vt8C(&step);
    unk328 = step;
}

// 0x801B25DC
Struct_801B2660::~Struct_801B2660() {
}

inline Struct_801B2660::Struct_801B2660() {
    // NON-MATCHING: first draft
    unk524 = (Struct_80021F3C*)0;
    unk574 = -1;
    unk528 = 0;
    unk530.fn_identity();
    unk570 = 0;
    unk584 = 0;
    unk588 = -1;
    unk58C = false;
    unk580 = 0;
}

// 0x801B2660
// The behaviour part of o, set up from its data
Struct_801B2660* fn_801B2660(Struct_80021F3C* o, Struct_801B2660_Data* data) {
    Struct_801B2660* p = (Struct_801B2660*)fn_800959F4(sizeof(Struct_801B2660), 0);
    new (p) Struct_801B2660;
    p->fn_vt10(o);
    p->fn_800BEBE8(data, true);
    p->unk520 = data->unkC4;
    p->unk528 = data->unkC8;
    if (o->unk28 != 0 && o->unk28->fn_vt4C() == 3) {
        o->unk28->fn_vt64(0x409);
    }
    p->unk530 = fn_matrix(o);
    fn_801B5458(lbl_804E6770);
    return p;
}

// 0x801B2880
// Releases it
void Struct_801B2660::fn_vt0C() {
    this->~Struct_801B2660();
    fn_80095A24(this);
}

// 0x801B28C4
// Switches it on, and joins the manager
bool Struct_801B2660::fn_vt14() {
    bool on = Struct_800BE874::fn_vt14();
    Struct_80021F3C* mgr = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk520);
    if (mgr != 0 && mgr->fn_vt44() == 0x5Au) {
        unk524 = mgr;
        static_cast<Struct_801B5690*>(mgr->unk34)->fn_801B5AE8(Struct_80023F8C::unk4);
    }
    return on;
}

// 0x801B2950
void Struct_801B2660::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x801B2970
// Names the animations
void Struct_801B2660::fn_vt58() {
    unk39C[0].unk14 = 2;
    unk39C[0].unk28 = "Idle";
    unk39C[1].unk14 = 2;
    unk39C[1].unk28 = "Walk";
    unk39C[2].unk14 = 2;
    unk39C[2].unk28 = "Run";
    unk39C[3].unk14 = 2;
    unk39C[3].unk28 = "Turn";
    unk39C[4].unk14 = 2;
    unk39C[4].unk28 = "BatteryIdle";
    unk39C[5].unk14 = 2;
    unk39C[5].unk28 = "BatteryMove";
    unk39C[6].unk14 = 2;
    unk39C[6].unk28 = "BatteryTurn";
    unk39C[7].unk14 = 8;
    unk39C[7].unk28 = "Grab";
    unk39C[7].unk1C = 0.25f;
}

// 0x801B2A80
// Steps it on by dt
void Struct_801B2660::fn_vt2C(float dt) {
    switch (unk580) {
        case 0:
        default:
            fn_801B2B08(dt);
            break;
        case 1:
            fn_801B37B8();
            break;
        case 2:
            fn_801B3820();
            break;
    }
    fn_vt70(dt);
}

// 0x801B2B08
// Walks it about: by its pad (the stick relative to its camera, and the button to pick up or put
// down), or by itself, keeping out of the other carrier's way
void Struct_801B2660::fn_801B2B08(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8001DA18* anim = o->unk30;
    fn_800BF8D8(&unk39C[2]);
    Struct_801B5690* mgr = 0;
    Struct_80021F3C* m = fn_getObject(unk524);
    if (m != 0 && m->fn_vt44() == 0x5Au) {
        mgr = static_cast<Struct_801B5690*>(m->unk34);
    }

    if (unk148 >= 0) {
        Struct_8010BFDC* drawer = lbl_804E6A20->fn_get(unk14C);
        Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float x = pad->fn_80029FFC(0) / 127.0f;
            float y = pad->fn_80029FFC(1) / 127.0f;
            if (camera != 0) {
                const RwMatrix* ltm = RwFrameGetLTM(camera->unk6C);
                Struct_80007C74 at(ltm->unk20.x, 0.0f, ltm->unk20.z);
                Struct_80007C74 right(ltm->unk0.x, 0.0f, ltm->unk0.z);
                Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
                fn_normalize(&at);
                dir += at * -y;
                fn_normalize(&right);
                dir += right * -x;
                dir *= unk144;

                float run = unk68.unkD4;
                float speed = run * sqrtf(dir.fn_lengthSq());
                float top = unk144 * run;
                if (speed > top) {
                    speed = top;
                }
                if (speed < unk144 / 10.0f) {
                    speed = 0.0f;
                }
                fn_normalize(&dir);
                mover->fn_vt98(speed);
                if (speed > 0.000001f) {
                    mover->fn_vt8C(&dir);
                    mover->fn_vt54(1);
                } else {
                    mover->fn_vt54(0);
                }

                if (fn_pressed(pad, 0x54) && mgr != 0) {
                    if (unk574 >= 0) {
                        Struct_80021F3C* winch = 0;
                        Struct_80007C74 pos(unk530.unk0.unk30);
                        if (mgr->fn_801B5FE4(o, pos, &winch)) {
                            unk574 = -1;
                        }
                        if (unk574 == -1) {
                            if (winch != 0) {
                                fn_801B4EAC("OnInstallBattery", winch);
                            } else {
                                fn_801B4A24("OnReturnBattery");
                            }
                        }
                    } else if (mgr->fn_801B5CE8(o, -1) != 0) {
                        fn_setState(2);
                    }
                }
            }
        } else {
            mover->fn_vt54(0);
        }
    } else {
        mover->fn_vtB8(360.0f);
        fn_800C0580(mover);
        fn_801B3C08(dt);
        if ((mover->fn_vt50() & 1) && mgr != 0) {
            Struct_80021F3C* other = mgr->fn_801B5B38(o);
            if (other != 0) {
                Struct_80007C74 pos(o->unk6C->unk10.unk30);
                Struct_80007C74 d(other->unk6C->unk10.unk30);
                d -= pos;
                if (sqrtf(d.fn_lengthSq()) < 1.0f && fn_isTowards(d, *mover->fn_vt80(), pos)) {
                    if (static_cast<Struct_801B2660*>(other->unk34)->unk148 < 0) {
                        float z = pos.z;
                        if (mover->fn_vt80()->x - pos.x >= 0.0f) {
                            z += 10.0f;
                        } else {
                            z -= 10.0f;
                        }
                        fn_stepAside(mover, Struct_80007C74(pos.x, pos.y, z), dt);
                    } else {
                        fn_800BFA38(mover,
                                    false, dt);
                    }
                }
            }
        }
    }

    if (mgr != 0 && unk148 >= 0) {
        Struct_80007C74 pos(unk530.unk0.unk30);
        mgr->fn_801B71A4(o, pos);
    }
    unk68.fn_8001CE00(anim);
    fn_801B464C(mover, anim);
    unk68.fn_8001CE54();
}

// 0x801B37B8
// Stands while the script has it
void Struct_801B2660::fn_801B37B8() {
    Struct_8001DA18* anim = Struct_80023F8C::unk4->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
    unk68.fn_8001CE00(anim);
    fn_801B464C(mover, anim);
    unk68.fn_8001CE54();
}

// 0x801B3820
// Picks a battery up: faces it, plays the grab, takes it a quarter of the way through and goes
// back to walking at the end
void Struct_801B2660::fn_801B3820() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    mover->fn_vt54(0);
    mover->fn_vtB0(0.0f);

    Struct_801B5690* mgr = 0;
    Struct_80021F3C* m = fn_getObject(unk524);
    Struct_80021F3C* battery = 0;
    if (m != 0 && m->fn_vt44() == 0x5Au) {
        mgr = static_cast<Struct_801B5690*>(m->unk34);
        if (unk148 >= 0) {
            battery = mgr->fn_801B5CE8(o, -1);
        } else {
            battery = mgr->fn_801B5CE8(o, unk588);
        }
    }
    if (battery != 0 && unk574 == -1) {
        Struct_80007C74 p(battery->unk6C->unk10.unk30);
        if (unk148 >= 0) {
            p -= Struct_80007C74(o->unk6C->unk10.unk30);
        }
        mover->fn_vt8C(&p);
        mover->fn_vt54(2);
    }

    switch (unk584) {
        case 0:
            unk68.fn_8001CE00(anim);
            unk68.fn_8001D09C(0.01f);
            unk39C[7].unkC = 1.0f;
            unk68.fn_8001CE54();
            unk584 = 1;
            break;
        case 1: {
            unk68.fn_8001CE00(anim);
            unk39C[7].unkC = 1.0f;
            unk68.fn_8001CE54();
            Struct_8001E37C* a = unk39C[7].unk4;
            float phase = a != 0 ? a->fn_phase() : 0.0f;
            if (phase > 0.25f) {
                unk584 = 2;
                if (battery != 0) {
                    unk574 = mgr->fn_801B5ED0(o, unk528, battery);
                    unk58C = false;
                    unk588 = -1;
                    fn_801B4EAC("OnGrabBattery", battery);
                }
            }
            break;
        }
        case 2: {
            unk68.fn_8001CE00(anim);
            unk39C[7].unkC = 1.0f;
            Struct_8001E37C* a = unk39C[7].unk4;
            float phase = a != 0 ? a->fn_phase() : 0.0f;
            if (phase > 0.95f) {
                fn_801B4C54("OnGrabAnimFinish", unk574 >= 0 ? 1 : 0);
                unk39C[0].unkC = 1.0f;
                fn_setState(0);
            }
            unk68.fn_8001CE54();
            break;
        }
        default:
            fn_setState(0);
            break;
    }
}

// 0x801B3C08
// With no pad: goes to the nearest battery for the winch it's after, carries it to that winch's
// socket, and takes it back if it's the wrong one
void Struct_801B2660::fn_801B3C08(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    mover->fn_vt64(0x400);
    mover->fn_vt98(unk144);
    Struct_80007C74 home(unk530.unk0.unk30);
    Struct_80007C74 pos(o->unk6C->unk10.unk30);

    Struct_80021F3C* m = fn_getObject(unk524);
    if (m != 0) {
        Struct_801B5690* mgr = static_cast<Struct_801B5690*>(m->unk34);
        if (unk58C) {
            if (unk574 >= 0) {
                Struct_80007C74 p(0.0f, 0.0f, 0.0f);
                if (!mgr->fn_801B77B0(&p, home)) {
                    return;
                }
                mover->fn_vt8C(&p);
                mover->fn_vt54(1);
                p -= pos;
                p.y = 0.0f;
                if (sqrtf(p.fn_lengthSq()) < 0.95f * mgr->unk28.unk5C &&
                    fn_dot(Struct_80007C74(o->unk6C->unk10.unk20), p) > 0.0f) {
                    Struct_80021F3C* installed = 0;
                    Struct_80007C74 home(unk530.unk0.unk30);
                    if (mgr->fn_801B5FE4(o, home, &installed)) {
                        unk574 = -1;
                    }
                    if (unk574 == -1) {
                        fn_801B4A24("OnReturnBattery");
                        unk58C = false;
                    }
                }
                return;
            }
            unk58C = false;
        } else {
            int colours[2] = {0, 0};
            Struct_80021F3C* winches[2];
            winches[0] = 0;
            winches[1] = 0;
            mgr->fn_801B73B4(home, &winches[0], &winches[1], true, &colours[0], &colours[1]);
            if (winches[0] == 0 || winches[1] == 0) {
                return;
            }
            Struct_80021F3C* winch = 0;
            int colour = 0;
            if (winches[unk570]->fn_vt44() == 0x59U &&
                fabsf(static_cast<Struct_8019023C*>(winches[unk570]->unk34)->unk60) < 0.000001f) {
                colour = colours[unk570];
                winch = winches[unk570];
            }
            if (winch == 0 && winches[unk570 ^ 1] != 0 && winches[unk570 ^ 1]->fn_vt44() == 0x59U) {
                unsigned int n = unk570 ^ 1;
                if (fabsf(static_cast<Struct_8019023C*>(winches[n]->unk34)->unk60) < 0.000001f) {
                    colour = colours[n];
                    winch = winches[n];
                    unk570 = n;
                }
            }
            if (winch != 0) {
                if (unk574 >= 0) {
                    Struct_80007C74 p;
                    if (mgr->fn_801B7518(winch, &p)) {
                        mover->fn_vt8C(&p);
                        mover->fn_vt54(1);
                        p -= pos;
                        p.y = 0.0f;
                        if (sqrtf(p.fn_lengthSq()) < mgr->unk28.unk5C) {
                            Struct_80021F3C* installed = 0;
                            if (mgr->fn_801B5FE4(o, home, &installed)) {
                                unk574 = -1;
                            }
                            if (unk574 == -1) {
                                fn_801B4EAC("OnInstallBattery", installed);
                                return;
                            }
                            if (colour == unk574) {
                                return;
                            }
                            bool other = false;
                            if (winches[unk570 ^ 1] != 0 && winches[unk570 ^ 1]->fn_vt44() == 0x59U) {
                                unsigned int n = unk570 ^ 1;
                                if (fabsf(static_cast<Struct_8019023C*>(winches[n]->unk34)->unk60) <
                                        0.000001f &&
                                    unk574 == colours[n]) {
                                    other = true;
                                }
                            }
                            if (other) {
                                unk570 ^= 1;
                                return;
                            }
                            unk58C = true;
                        }
                        return;
                    }
                } else {
                    if (unk588 == -1) {
                        // Now and then it goes for the wrong colour
                        if (fn_randRange(0.0f, 1.0f) > fn_800BF968(0, false, unk150)) {
                            if (fn_randRange(0.0f, 1.0f) > 0.5) {
                                colour++;
                                if (colour > 2) {
                                    colour = 0;
                                }
                            } else {
                                colour--;
                                if (colour < 0) {
                                    colour = 2;
                                }
                            }
                        }
                        unk588 = colour;
                    }
                    Struct_80021F3C* battery = mgr->fn_801B75D0(&pos, unk588);
                    if (battery != 0) {
                        Struct_80007C74 p(battery->unk6C->unk10.unk30);
                        mover->fn_vt8C(&p);
                        mover->fn_vt54(1);
                        p -= pos;
                        p.y = 0.0f;
                        if (sqrtf(p.fn_lengthSq()) < 0.875f * mgr->unk28.unk58 &&
                            fn_dot(Struct_80007C74(o->unk6C->unk10.unk20), p) > 0.0f) {
                            fn_setState(2);
                        }
                        return;
                    }
                    unk588 = -1;
                    unk570 ^= 1;
                }
            }
        }
    }
    mover->fn_vt54(0);
}

// 0x801B464C
// Plays the animations for how it's moving (with or without a battery)
void Struct_801B2660::fn_801B464C(Struct_800331EC* mover, Struct_8001DA18* anim) {
    float speed = sqrtf(mover->fn_vtFC()->fn_lengthSq());
    float push = sqrtf(mover->fn_vt100()->fn_lengthSq());
    if (push > 0.000001f) {
        speed = mover->fn_vtAC();
    }
    if (unk574 == -1) {
        if (mover->fn_vt50() & 4) {
            unk39C[3].unkC = 1.0f;
        } else if (unk68.fn_8001CF74(speed, &unk39C[0], &unk39C[1])) {
            if (speed > 0.001f) {
                unk39C[1].unkC = 1.0f;
                unk39C[0].unkC = -1.0f;
                anim->fn_vt64(speed, 8);
            }
        } else if (!unk68.fn_8001CF74(speed, &unk39C[1], &unk39C[2])) {
            if (unk68.fn_8001CF74(speed, &unk39C[2], 0)) {
                anim->fn_vt64(speed, 0x10);
            }
        }
    } else {
        if (mover->fn_vt50() & 4) {
            unk39C[6].unkC = 1.0f;
        } else if (speed > 0.001f) {
            unk39C[5].unkC = 1.0f;
            anim->fn_vt64(speed, 8);
        } else {
            unk39C[4].unkC = 1.0f;
        }
    }
}

// 0x801B4A24
// Calls its script's function of the name
void Struct_801B2660::fn_801B4A24(const char* name) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            gmCallScript::End();
        }
    }
}

// 0x801B4C54
// Calls its script's function of the name with a flag
void Struct_801B2660::fn_801B4C54(const char* name, int b) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            gmCallScript::AddParamInt(b);
            gmCallScript::End();
        }
    }
}

// 0x801B4EAC
// Calls its script's function of the name with another object
void Struct_801B2660::fn_801B4EAC(const char* name, Struct_80021F3C* other) {
    Struct_8004729C* otherScript = static_cast<Struct_8004729C*>(other->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            if (otherScript != 0) {
                gmCallScript::AddParamUser(otherScript->fn_8004724C());
            } else {
                gmCallScript::AddParamNull();
            }
            gmCallScript::End();
        }
    }
}

// The carrier's behaviour part of the object the script's running on (0 if it isn't one)
static inline Struct_801B2660* fn_getCarrier(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    return o->fn_vt44() != 0x58U ? 0 : static_cast<Struct_801B2660*>(o->unk34);
}

// 0x801B516C
// RB_Wincher_SetScriptedState(b): takes it over, or gives it back
int fn_801B516C(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(b, 0);
    Struct_801B2660* p = fn_getCarrier(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    if (b != 0) {
        p->fn_setState(1);
    } else {
        p->fn_setState(0);
    }
    return GM_OK;
}

// 0x801B5380
// RB_Player_IsClimber(): 0 on a carrier, 1 on any other player
int fn_801B5380(gmThread* a_thread) {
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return GM_OK;
    }
    if (o->fn_vt44() == 0x58U) {
        a_thread->PushInt(0);
    } else {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

gmFunctionEntry lbl_8039DF38[] = {
    {"RB_Wincher_SetScriptedState", fn_801B516C},
    {"RB_Player_IsClimber", fn_801B5380},
};

// 0x801B5458
// Registers the scripts' functions for carriers
void fn_801B5458(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039DF38,
                                   sizeof(lbl_8039DF38) / sizeof(lbl_8039DF38[0]));
}
