// The Tide Piper: The jellyfish catcher's part: a character that either plays the flute (calming
// the jellyfish around it) or swings a net (catching them), walking to a target or steered by a
// pad, with a cooldown for the flute; and the catcher's scripts' functions. The file name and the
// names in it are made up.
// NON-MATCHING: 16 functions
#include "game/minigames/jellyfishfields/thetidepiper/unk_800E3B00.h"
#include "game/system/unk_800DA9D0.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_800DB18C.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"
#include "engine/math/unk_80007C74.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/objects/parts/unk_8002EAFC.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80031170.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/unk_80021BB0.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>
#include <math.h>

// The catcher's scripts' functions (the table is at the end of the file)
extern gmFunctionEntry lbl_8039B4E0[];

// The vector's default constructor, inline here (the target never calls it)
inline Struct_80007C74::Struct_80007C74() {}

// v scaled down by its length, len (nothing if it has no length)
static inline Struct_80007C74 fn_scaled(const Struct_80007C74& v, float len) {
    if (len == 0.0f) {
        return Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    return v * (1.0f / len);
}

// The vector made one long (nothing if it has no length)
static inline Struct_80007C74 fn_unit(const Struct_80007C74& v) {
    return fn_scaled(v, sqrtf(v.fn_lengthSq()));
}

// Whether the button (mapped) has just been pressed
static inline bool fn_isPressed(const Struct_80029550* pad, unsigned char button) {
    unsigned int bit = 1 << fn_mapped(pad, button);
    bool pressed = false;
    if ((pad->unk18 & bit) && !(pad->unk14 & bit)) {
        pressed = true;
    }
    return pressed;
}

// The number name of the object's script (def if it has none)
static inline int fn_scriptInt(Struct_80021F3C* o, const char* name, const int& def) {
    return static_cast<Struct_8004729C*>(o->unk24)->fn_80047610(name, def);
}

// The catcher's part for the object a script's function was called on (0 if it isn't a catcher)
static inline Struct_800E3B9C* fn_catcherPart(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && o->fn_vt44() == 0x33) {
        return static_cast<Struct_800E3B9C*>(o->unk34);
    }
    return 0;
}

// 0x800E3B00
Struct_800E3B9C::~Struct_800E3B9C() {
}

// 0x800E3B9C
// Makes the catcher's part for o from its data: the flute's values if it plays the flute, or the
// net's if not
Struct_800E3B9C* fn_800E3B9C(Struct_80021F3C* o, Struct_800E3B9C_Data* data) {
    Struct_800E3B9C* part = (Struct_800E3B9C*)fn_800959F4(sizeof(Struct_800E3B9C), 0);
    new (part) Struct_800E3B9C;
    part->fn_vt10(o);
    part->fn_800BEBE8(data, true);
    part->unk600 = data->unkC4;
    if (part->unk600 != 0) {
        part->unk618 = data->unkC8;
        part->unk61C = 0.017453292f * data->unkCC;
        part->unk620 = data->unkD0;
        part->unk56C = data->unkE4;
        part->unk570 = data->unkE8;
        part->unk574 = data->unkEC;
        part->unk578 = data->unkF0;
        part->unk57C = data->unkF4;
        part->unk580 = data->unkF8;
        part->unk584 = data->unkFC;
        part->unk588 = data->unk100;
        part->unk58C = data->unk104;
        part->unk590 = data->unk108;
        part->unk594 = data->unk10C;
        part->unk598 = data->unk110;
        part->unk59C = data->unk114;
        part->unk5A0 = data->unk118;
        part->unk5A4 = data->unk11C;
        part->unk5A8 = data->unk120;
        part->unk5AC = data->unk124;
        part->unk5B0 = data->unk128;
        part->unk5B4 = data->unk12C;
        part->unk5B8 = data->unk130;
    } else {
        part->unk608 = data->unkD4;
        part->unk60C = data->unkD8;
        part->unk610 = data->unkDC;
        part->unk614 = data->unkE0;
        part->unk5BC = data->unk134;
        part->unk5C0 = data->unk138;
        part->unk5C4 = data->unk13C;
        part->unk5C8 = data->unk140;
        part->unk5CC = data->unk144;
        part->unk5D0 = data->unk148;
        part->unk5D4 = data->unk14C;
        part->unk5D8 = data->unk150;
        part->unk5DC = data->unk154;
        part->unk5E0 = data->unk158;
        part->unk5E4 = data->unk15C;
        part->unk5E8 = data->unk160;
        part->unk5EC = data->unk164;
    }
    part->unk634 = data->unk168;
    fn_800E9260(lbl_804E6770);
    return part;
}

// 0x800E3E8C
// Steps it on by dt: what the net or the flute does (or just walking, if a script has it), and
// where the king jellyfish is every so often
void Struct_800E3B9C::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    fn_800BF8D8(&unk3BC[5]);
    if (unk653) {
        fn_800E88D4();
        return;
    }
    Struct_80031DC8* mover = fn_owner()->unk28;
    if (mover != 0 && mover->fn_vt4C() == 3) {
        mover->fn_vt64(0x408);
        if (unk148 < 0) {
            static_cast<Struct_800331EC*>(mover)->fn_vtB8(540.0f);
        }
    }
    if (unk600 != 0) {
        fn_800E4444(dt);
    } else {
        fn_800E4BC4(dt);
    }
    unk638 -= dt;
    if (unk638 < 0.0f) {
        unk638 = 1.0f;
        Struct_80021F3C* king = fn_owner()->unk50->fn_8005E4E0("OBJ_kingJelly");
        if (king != 0) {
            unk63C = king->unk6C->unk10.unk30.x;
            unk640 = king->unk6C->unk10.unk30.y;
            unk644 = king->unk6C->unk10.unk30.z;
        } else {
            unk63C = 0.0f;
            unk640 = 0.0f;
            unk644 = 1000.0f;
        }
    }
    fn_vt70(dt);
}

// 0x800E4014
// Makes the flute's player (without a pad) readier to play the flute for what's near it: the other
// team's (a net catcher by how many jellyfish it's caught) and the jellyfish in states 1 and 2
void Struct_800E3B9C::fn_800E4014(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* owner = fn_owner();
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(owner->unk50);
    if (unk651 || unk652) {
        return;
    }
    float ownerX = owner->unk6C->unk10.unk30.x;
    float ownerZ = owner->unk6C->unk10.unk30.z;
    for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
        Struct_80026CAC h = world->unk18C.unk0[i];
        Struct_80021F3C* o = fn_getObject(h);
        if (o != 0) {
            Struct_800E3B9C* other = static_cast<Struct_800E3B9C*>(o->unk34);
            if (other != 0 && !other->unk651 && !fn_80031170(owner->unk2C, o->unk2C)) {
                Struct_80007C74 d(o->unk6C->unk10.unk30.x - ownerX, 0.0f, o->unk6C->unk10.unk30.z - ownerZ);
                float dist = sqrtf(d.fn_lengthSq());
                if (dist < unk620) {
                    float amount = 1.0f;
                    if (other->unk600 == 0) {
                        amount *= other->unk648;
                    }
                    unk62C = dt * (amount * fn_800BF968(2, 0, unk150)) + unk62C;
                }
            }
        }
    }
    for (unsigned int i = 0; i < world->unk19C.unk4; i++) {
        Struct_80026CAC h = world->unk19C.unk0[i];
        Struct_80021F3C* o = fn_getObject(h);
        if (o != 0) {
            Struct_800DB18C* jelly = static_cast<Struct_800DB18C*>(o->unk34);
            if (jelly != 0 && (jelly->unk50 == 1 || jelly->unk50 == 2)) {
                Struct_80007C74 d(o->unk6C->unk10.unk30.x - ownerX, 0.0f, o->unk6C->unk10.unk30.z - ownerZ);
                float dist = sqrtf(d.fn_lengthSq());
                if (dist < unk620) {
                    unk62C = dt * fn_800BF968(1, 0, unk150) + unk62C;
                }
            }
        }
    }
}

// 0x800E4444
// What it does with the flute: steered by its pad (or walking to where it's going by itself),
// getting up again after being knocked down or zapped, and playing the flute when asked (once it's
// cooled down), which knocks down the catchers of the other team in front of it
void Struct_800E3B9C::fn_800E4444(float dt) {
    // NON-MATCHING: first draft
    bool play = false;
    Struct_80021F3C* const owner = fn_owner();
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(owner->unk50);
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(owner->unk28);
    Struct_8001DA18* anim = owner->unk30;
    if (!unk651 && !unk652) {
        if (unk148 >= 0) {
            fn_800E5934();
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0 && world->unk38.unk4 == 0 && fn_isPressed(pad, 0x1C)) {
                play = true;
            }
        } else {
            unk628 += dt;
            if (unk628 > fn_800BF968(0, false, unk150)) {
                unk628 = 0.0f;
                fn_800E6280(dt);
                if (fn_randRange(0.0f, 1.0f) < unk56C) {
                    play = true;
                }
            } else {
                Struct_80021F3C* target = fn_getObject(unk64C);
                if (target != 0) {
                    unk5F0 = Struct_80007C74(RwFrameGetLTM(target->unk6C)->unk30);
                    unk654 = true;
                }
            }
            fn_800E8558(mover);
        }
    } else {
        mover->fn_vt54(0);
    }
    unk68.fn_8001CE00(anim);
    if (unk3BC[6].unk10 > 0.0f && unk3BC[6].unk4 != 0) {
        if (unk3BC[6].fn_phase() < 0.99f) {
            unk3BC[6].unkC = 1.0f;
        } else {
            unk3BC[6].unkC = -1.0f;
            unk651 = false;
            fn_800DA790(owner, "OnRecover");
        }
    }
    if (unk3BC[7].unk10 > 0.0f) {
        if (unk3BC[7].fn_phase() < 0.99f) {
            unk3BC[7].unkC = 1.0f;
        } else {
            unk3BC[7].unkC = -1.0f;
            unk652 = false;
            fn_800DA790(owner, "OnRecover");
        }
    }
    if (!unk651 && !unk652) {
        fn_800E6044(mover, anim);
    }
    unk68.fn_8001CE54();
    if (unk624 > 0.0f) {
        unk624 -= dt;
    } else {
        if (unk148 < 0) {
            fn_800E4014(dt);
            if (unk62C > 1.0f) {
                play = true;
                unk62C = 0.0f;
            }
        }
        if (play) {
            bool heard = false;
            Struct_80007C74 facing(owner->unk6C->unk10.unk20);
            Struct_80007C74 pos(owner->unk6C->unk10.unk30);
            fn_normalize(facing);
            int count = world->unk18C.unk4;
            for (int i = 0; i < count; i++) {
                Struct_80026CAC h = world->unk18C[i];
                Struct_80021F3C* o = fn_getObject(h);
                if (o != 0 && o != owner) {
                    Struct_80007C74 d(o->unk6C->unk10.unk30.x - pos.x, 0.0f,
                                      o->unk6C->unk10.unk30.z - pos.z);
                    float dist = sqrtf(d.fn_lengthSq());
                    Struct_80007C74 toward = fn_scaled(d, dist);
                    if (dist <= unk620) {
                        heard = true;
                        float angle = acos(fn_clamp(fn_dot(facing, toward), -1.0f, 1.0f));
                        if (angle <= unk61C) {
                            Struct_800E3B9C* other = static_cast<Struct_800E3B9C*>(o->unk34);
                            int team = fn_scriptInt(owner, "m_teamIndex", 0);
                            int otherTeam = fn_scriptInt(o, "m_teamIndex", 0);
                            if (other != 0 && !other->unk651 && !other->unk652
                                && team != otherTeam) {
                                other->fn_800E581C();
                                fn_800E92A0(o, "OnKnocked", owner);
                            }
                        }
                    }
                }
            }
            if (heard || unk148 >= 0) {
                unk624 = unk618;
                fn_800DA790(owner, "OnKnock");
            }
        }
    }
}

// 0x800E4BC4
// What it does with the net: steered by its pad (or by itself: away from a catcher it's bumped
// into, or after what it's looking for), swinging the net when asked, and catching the jellyfish
// that are in the net part way through the swing (or being zapped, if they're the other team's)
void Struct_800E3B9C::fn_800E4BC4(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* owner = fn_owner();
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(owner->unk50);
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(owner->unk28);
    Struct_8001DA18* anim = owner->unk30;
    static_cast<Struct_8002EB70*>(owner->unk40)->fn_8002EE3C();
    bool swing = false;
    if (!unk651 && !unk652) {
        if (unk148 >= 0) {
            fn_800E5934();
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0 && world->unk38.unk4 == 0 && fn_isPressed(pad, 0x1F)) {
                swing = true;
            }
        } else {
            Struct_80007C74 pos(fn_owner()->unk6C->unk10.unk30);
            if (unk3A8 == 0) {
                // The first catcher it's touching that isn't keeping away from it already
                Struct_80009DAC* shape = owner->unk2C->unk14;
                if (shape != 0) {
                    Struct_800CB2A0* players = static_cast<Struct_800CB2A0*>(owner->unk50);
                    int count = players->unk18C.unk4;
                    for (int i = 0; i < count; i++) {
                        Struct_80026CAC h = players->unk18C[i];
                        Struct_80021F3C* o = fn_getObject(h);
                        if (o != 0 && o != owner) {
                            Struct_800E3B9C* other = static_cast<Struct_800E3B9C*>(o->unk34);
                            if (other != 0 && other->unk3A8 != owner) {
                                Struct_80009DAC* otherShape = o->unk2C->unk14;
                                for (Struct_8000A0B4* c = shape->fn_8000A0B4(); c != 0;
                                     c = c->unk2C) {
                                    if (c->unk0.unk24 == otherShape) {
                                        unk3A8 = o;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (unk3A8 != 0) {
                // Straight away from it, until it's far enough
                Struct_80007C74 at(unk3A8->unk6C->unk10.unk30);
                if (sqrtf((at - pos).fn_lengthSq()) > unk5EC) {
                    unk3A8 = 0;
                } else {
                    unk5F0 = pos + pos - at;
                    unk654 = true;
                }
            } else {
                unk628 += dt;
                if (unk628 > fn_800BF968(0, false, unk150)) {
                    unk628 = 0.0f;
                    fn_800E74F8(dt);
                    Struct_8002FBB4* seen = static_cast<Struct_8002EB70*>(owner->unk40)->unk24;
                    if (seen != 0 && seen->unk0.unk4 != 0
                        && fn_randRange(0.0f, 1.0f) < fn_800BF968(3, false, unk150)) {
                        swing = true;
                    }
                } else {
                    Struct_80021F3C* target = fn_getObject(unk64C);
                    if (target != 0) {
                        Struct_80007C74 to(RwFrameGetLTM(target->unk6C)->unk30);
                        if (target->fn_vt44() == 0x33u) {
                            // Away from a catcher
                            Struct_80007C74 from(owner->unk6C->unk10.unk30);
                            to = from + (from - to);
                        }
                        unk5F0 = to;
                        unk654 = true;
                    }
                    Struct_8002FBB4* seen = static_cast<Struct_8002EB70*>(owner->unk40)->unk24;
                    if (seen != 0 && seen->unk0.unk4 != 0 && fn_randRange(0.0f, 1.0f) < unk630) {
                        swing = true;
                    }
                }
            }
            fn_800E8558(mover);
        }
    } else {
        mover->fn_vt54(0);
    }
    unk68.fn_8001CE00(anim);
    bool swinging = false;
    if (unk3BC[8].unk10 > 0.0f && unk3BC[8].unk4 != 0) {
        if (unk3BC[8].fn_phase() < 0.99f) {
            unk3BC[8].unkC = 1.0f;
            swinging = true;
        }
    }
    if (!swinging && unk3BC[8].unk4 != 0) {
        unk3BC[8].unkC = -1.0f;
        int caught = unk648;
        fn_800E9520(owner, "OnNetSwipeEnd", &caught);
    }
    if (swing) {
        int most =
            static_cast<Struct_8004729C*>(owner->unk24)->fn_80047610("m_maxNetterJellyfish", 0);
        if (unk648 >= most) {
            int caught = unk648;
            fn_800E9520(owner, "OnNetSwipeFail", &caught);
        } else if (unk3BC[8].unk10 < 0.0f && unk3BC[8].unk0 != 0) {
            unk68.fn_8001D09C(0.1f);
            unk3BC[8].unkC = 1.0f;
            unk650 = false;
            swinging = true;
            int caught = unk648;
            fn_800E9520(owner, "OnNetSwipeBegin", &caught);
        }
    }
    if (unk3BC[6].unk10 > 0.0f && unk3BC[6].unk4 != 0) {
        if (unk3BC[6].fn_phase() < 0.99f) {
            unk3BC[6].unkC = 1.0f;
        } else {
            unk3BC[6].unkC = -1.0f;
            unk651 = false;
            fn_800DA790(owner, "OnRecover");
        }
    }
    if (unk3BC[7].unk10 > 0.0f) {
        if (unk3BC[7].fn_phase() < 0.99f) {
            unk3BC[7].unkC = 1.0f;
        } else {
            unk3BC[7].unkC = -1.0f;
            unk652 = false;
            fn_800DA790(owner, "OnRecover");
        }
    }
    if (!unk651 && !unk652 && !swinging) {
        fn_800E6044(mover, anim);
    }
    unk68.fn_8001CE54();
    if (swinging && !unk652) {
        float phase = unk3BC[8].fn_phase();
        if (phase > unk610 && phase < unk614) {
            Struct_8002FBB4* seen = static_cast<Struct_8002EB70*>(owner->unk40)->unk24;
            if (seen != 0 && seen->unk0.unk4 != 0) {
                // Where the net is, in front of it
                RwMatrix* ltm = RwFrameGetLTM(owner->unk6C);
                Struct_80007C74 facing(ltm->unk20);
                Struct_80007C74 net(ltm->unk30);
                fn_normalize(facing);
                net += facing * unk608;
                bool zap = false;
                Struct_80021F3C* zapper = 0;
                unk3AC.fn_clear();
                for (unsigned int i = 0; i < seen->unk0.unk4; i++) {
                    int caught = unk648;
                    if (caught >= static_cast<Struct_8004729C*>(owner->unk24)
                                      ->fn_80047610("m_maxNetterJellyfish", 0)) {
                        break;
                    }
                    Struct_80021F3C* o = fn_getObject(seen->unk0[i].unk0);
                    RwMatrix* m = RwFrameGetLTM(o->unk6C);
                    Struct_80007C74 d(m->unk30.x - net.x, 0.0f, m->unk30.z - net.z);
                    if (sqrtf(d.fn_lengthSq()) < unk60C) {
                        int team =
                            static_cast<Struct_8004729C*>(o->unk24)->fn_80047610("m_teamIndex", 0);
                        if (team == fn_scriptInt(owner, "m_teamIndex", 0)) {
                            unk650 = true;
                            fn_800E92A0(owner, "OnCatch", o);
                        } else if (!unk650 && !unk652) {
                            zap = true;
                            zapper = o;
                        }
                    }
                }
                if (!unk650 && zap && zapper != 0) {
                    fn_800E5894();
                    fn_800DA790(owner, "OnZapped");
                    fn_800E92A0(zapper, "OnZap", owner);
                }
            }
        }
    }
}

// 0x800E57B0
// Releases it
void Struct_800E3B9C::fn_vt0C() {
    // NON-MATCHING: first draft
    if (unk3AC.unk0 != 0) {
        operator delete[](unk3AC.unk0);
        unk3AC.unk0 = 0;
    }
    unk3AC.unk4 = 0;
    unk3AC.unk8 = 0;
    this->~Struct_800E3B9C();
    fn_80095A24(this);
}

// 0x800E581C
// Once the animation of being zapped has faded out, plays it, and stops it waiting
void Struct_800E3B9C::fn_800E581C() {
    if (unk3BC[6].unk10 < 0.0f && unk3BC[6].unk0 != 0) {
        unk68.fn_8001CE00(fn_owner()->unk30);
        unk68.fn_8001D09C(0.1f);
        unk3BC[6].unkC = 1.0f;
        unk651 = true;
        unk68.fn_8001CE54();
    }
}

// 0x800E5894
// Once the animation of being swiped has faded out, plays it from the start
void Struct_800E3B9C::fn_800E5894() {
    if (unk3BC[7].unk10 < 0.0f && unk3BC[7].unk0 != 0) {
        unk68.fn_8001CE00(fn_owner()->unk30);
        unk68.fn_8001D09C(0.1f);
        unk3BC[7].unkC = 1.0f;
        unk652 = true;
        if (unk3BC[7].unk4 != 0) {
            unk3BC[7].unk4->fn_setPhase(0.0f);
        }
        unk68.fn_8001CE54();
    }
}

// 0x800E5934
// Steers it by its pad: its stick along and across where the camera looks, up to its top speed
void Struct_800E3B9C::fn_800E5934() {
    // NON-MATCHING: first draft
    Struct_80021F3C* owner = fn_owner();
    Struct_8005DF84* world = owner->unk50;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(owner->unk28);
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
    Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
    Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
    if (pad != 0 && camera != 0 && world->unk38.unk4 == 0) {
        mover->fn_vt68(1);
        float side = pad->fn_80029FFC(0) / 127.0f;
        float forward = pad->fn_80029FFC(1) / 127.0f;
        RwMatrix* ltm = RwFrameGetLTM(camera->unk6C);
        Struct_80007C74 at(ltm->unk20.x, 0.0f, ltm->unk20.z);
        Struct_80007C74 right(ltm->unk0.x, 0.0f, ltm->unk0.z);
        Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
        Struct_80007C74 ahead = fn_unit(at);
        dir += ahead * -forward;
        Struct_80007C74 across = fn_unit(right);
        dir += across * -side;
        dir *= unk144;
        float scale = unk68.unkD4;
        float speed = scale * sqrtf(dir.fn_lengthSq());
        float top = unk144 * scale;
        if (speed > top) {
            speed = top;
        }
        if (speed < 0.1f * unk144) {
            speed = 0.0f;
        }
        fn_normalize(dir);
        mover->fn_vt98(speed);
        if (speed > 0.000001f) {
            mover->fn_vt8C(&dir);
            mover->fn_vt54(1);
            return;
        }
        mover->fn_vt54(0);
        return;
    }
    mover->fn_vt54(0);
}

// 0x800E6044
// Blends the walking animations as the object speeds up and slows down
void Struct_800E3B9C::fn_800E6044(Struct_800331EC* mover, Struct_8001DA18* anim) {
    // NON-MATCHING: first draft
    Struct_80007C74 velocity(*mover->fn_vtFC());
    float speed = sqrtf(velocity.fn_lengthSq());
    Struct_8001C9D4* idle;
    Struct_8001C9D4* walk;
    Struct_8001C9D4* run;
    if (unk600 != 0) {
        idle = &unk3BC[0];
        walk = &unk3BC[1];
        run = &unk3BC[2];
    } else {
        walk = &unk3BC[5];
        idle = &unk3BC[4];
        run = walk;
    }
    if (!(mover->fn_vt50() & 4)) {
        if (unk68.fn_8001CF74(speed, idle, walk)) {
            if (speed > 0.001f) {
                walk->unkC = 1.0f;
                idle->unkC = -1.0f;
                anim->fn_vt64(speed, 8);
            }
        } else if (!unk68.fn_8001CF74(speed, walk, run) && unk68.fn_8001CF74(speed, run, 0)) {
            anim->fn_vt64(speed, 0x10);
        }
    }
}

// 0x800E6280
// Picks who the flute's player follows: scores each of the other team's net catchers (by how
// many jellyfish it's got, how far it and the middle of the jellyfish in state 3 are, and which
// ways everyone's facing) and each jellyfish that's about, keeping away from the king jellyfish,
// and goes to the best one
void Struct_800E3B9C::fn_800E6280(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* owner = fn_owner();
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(owner->unk50);
    Struct_80007C74 middle = fn_800E876C();
    RwMatrix* ltm = RwFrameGetLTM(owner->unk6C);
    Struct_80007C74 facing(ltm->unk20);
    Struct_80007C74 pos(ltm->unk30);
    pos.y = 0.0f;
    fn_normalize(facing);
    Struct_80026CAC best;
    float bestScore = -100000.0f;
    for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
        Struct_80026CAC h = world->unk18C.unk0[i];
        Struct_80021F3C* o = fn_getObject(h);
        if (o != 0) {
            Struct_800E3B9C* other = static_cast<Struct_800E3B9C*>(o->unk34);
            if (other != 0 && other->unk600 == 0 && !other->unk651
                && !fn_80031170(owner->unk2C, o->unk2C)) {
                float score = 0.0f;
                if (h == unk39C) {
                    score += unk574;
                }
                if (other->unk648 > 0) {
                    score += unk578 + unk57C * (float)other->unk648;
                }
                RwMatrix* m = RwFrameGetLTM(o->unk6C);
                Struct_80007C74 itsFacing(m->unk20);
                Struct_80007C74 at(m->unk30);
                at.y = 0.0f;
                fn_normalize(itsFacing);
                Struct_80007C74 toMiddle(middle.x - at.x, 0.0f, middle.z - at.z);
                Struct_80007C74 toUs(pos.x - at.x, 0.0f, pos.z - at.z);
                float dist = sqrtf(toMiddle.fn_lengthSq());
                Struct_80007C74 dir = fn_scaled(toMiddle, dist);
                score -= unk580 * dist;
                score += unk584 * fn_dot(dir, itsFacing);
                float distToUs = sqrtf(toUs.fn_lengthSq());
                Struct_80007C74 dirToUs = fn_scaled(toUs, distToUs);
                score -= unk588 * distToUs;
                score += unk58C * fn_dot(dirToUs, itsFacing);
                score -= unk590 * fn_dot(dirToUs, facing);
                Struct_80007C74 fromKing(o->unk6C->unk10.unk30.x - unk63C, 0.0f,
                                         o->unk6C->unk10.unk30.z - unk644);
                float kingDist = sqrtf(fromKing.fn_lengthSq());
                if (kingDist < unk634 * fn_800BF968(4, false, unk150)) {
                    score -= 1000.0f;
                }
                if (score > bestScore) {
                    bestScore = score;
                    best = h;
                }
            }
        }
    }
    int team = fn_scriptInt(owner, "m_teamIndex", 0);
    for (unsigned int i = 0; i < world->unk19C.unk4; i++) {
        Struct_80026CAC h = world->unk19C.unk0[i];
        Struct_80021F3C* o = fn_getObject(h);
        if (o != 0) {
            Struct_800DB18C* jelly = static_cast<Struct_800DB18C*>(o->unk34);
            if (jelly != 0 && (jelly->unk50 == 1 || jelly->unk50 == 2)) {
                float score = 0.0f;
                if (h == unk39C) {
                    score += unk594;
                }
                RwMatrix* m = RwFrameGetLTM(o->unk6C);
                Struct_80007C74 itsFacing(m->unk20);
                Struct_80007C74 at(m->unk30);
                at.y = 0.0f;
                fn_normalize(itsFacing);
                Struct_80007C74 toMiddle(middle.x - at.x, 0.0f, middle.z - at.z);
                Struct_80007C74 toUs(pos.x - at.x, 0.0f, pos.z - at.z);
                float dist = sqrtf(toMiddle.fn_lengthSq());
                Struct_80007C74 dir = fn_scaled(toMiddle, dist);
                score += unk598 * dist;
                score -= unk59C * fn_dot(dir, itsFacing);
                float distToUs = sqrtf(toUs.fn_lengthSq());
                Struct_80007C74 dirToUs = fn_scaled(toUs, distToUs);
                score += unk5A0 * distToUs;
                score -= unk5A4 * fn_dot(dirToUs, itsFacing);
                score += unk5A8 * fn_dot(dirToUs, facing);
                if (static_cast<Struct_8004729C*>(o->unk24)->fn_80047610("m_teamIndex", 0)
                    == team) {
                    score -= 1000.0f;
                }
                // Not if the king jellyfish is near it, or near the way there
                Struct_80007C74 fromKing(at.x - unk63C, 0.0f, at.z - unk644);
                float kingDist = sqrtf(fromKing.fn_lengthSq());
                if (kingDist < unk634 * fn_800BF968(4, false, unk150)) {
                    score -= 1000.0f;
                } else {
                    Struct_80007C74 toKing(unk63C - pos.x, 0.0f, unk644 - pos.z);
                    float toKingDist = sqrtf(toKing.fn_lengthSq());
                    if (toKingDist < 0.000001f) {
                        toKingDist = 0.000001f;
                    }
                    toKing *= 1.0f / toKingDist;
                    Struct_80007C74 way(at.x - pos.x, 0.0f, at.z - pos.z);
                    float wayDist = sqrtf(way.fn_lengthSq());
                    if (wayDist < 0.000001f) {
                        wayDist = 0.000001f;
                    }
                    way *= 1.0f / wayDist;
                    if (wayDist > toKingDist - unk634 * fn_800BF968(4, false, unk150)) {
                        float along = fn_dot(toKing, way);
                        if (along > 0.0f) {
                            way *= along * toKingDist;
                            way += pos;
                            Struct_80007C74 off(way.x - unk63C, 0.0f, way.z - unk644);
                            float offDist = sqrtf(off.fn_lengthSq());
                            if (offDist < unk634 * fn_800BF968(4, false, unk150)
                                && toKingDist > unk634 * fn_800BF968(4, false, unk150)) {
                                score -= 1000.0f;
                            }
                        }
                    }
                }
                if (score > bestScore) {
                    bestScore = score;
                    best = h;
                }
            }
        }
    }
    unk39C = best;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
    Struct_80021F3C* target = fn_getObject(unk39C);
    unk64C = target;
    if (target != 0) {
        unk5F0 = Struct_80007C74(RwFrameGetLTM(target->unk6C)->unk30);
        unk654 = true;
    } else {
        mover->fn_vt54(0);
    }
}

// 0x800E74F8
// Picks what the net catcher goes to: the depot (by how many jellyfish it's got), the other
// team's flute player (that it gets away from while it's got any), or the best of its team's
// jellyfish and the ones that aren't anyone's, keeping away from the king jellyfish
void Struct_800E3B9C::fn_800E74F8(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* owner = fn_owner();
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(owner->unk50);
    RwMatrix* ltm = RwFrameGetLTM(owner->unk6C);
    Struct_80007C74 facing(ltm->unk20);
    Struct_80007C74 pos(ltm->unk30);
    pos.y = 0.0f;
    fn_normalize(facing);
    Struct_80026CAC best;
    float bestScore = -100000.0f;
    if (unk3A4 != 0 && unk648 > 0) {
        if (unk648 < 3) {
            float score = (float)unk648 * unk5DC;
            Struct_80007C74 at(RwFrameGetLTM(unk3A4->unk6C)->unk30);
            float dist = sqrtf((at - pos).fn_lengthSq());
            if (dist < unk5E0) {
                score += unk5E4;
            }
            score -= unk5E8 * dist;
            bestScore = score;
        } else {
            bestScore = 10000.0f;
        }
        best = unk3A4;
    }
    if (unk648 > 0) {
        for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
            Struct_80026CAC h = world->unk18C.unk0[i];
            Struct_80021F3C* o = fn_getObject(h);
            if (o != 0) {
                Struct_800E3B9C* other = static_cast<Struct_800E3B9C*>(o->unk34);
                if (other != 0 && other->unk600 != 0) {
                    float score = 0.0f;
                    if (h == unk39C) {
                        score += unk5BC;
                    }
                    RwMatrix* m = RwFrameGetLTM(o->unk6C);
                    Struct_80007C74 itsFacing(m->unk20);
                    Struct_80007C74 at(m->unk30);
                    at.y = 0.0f;
                    fn_normalize(itsFacing);
                    Struct_80007C74 toUs(pos.x - at.x, 0.0f, pos.z - at.z);
                    float dist = sqrtf(toUs.fn_lengthSq());
                    Struct_80007C74 dir = fn_scaled(toUs, dist);
                    score -= unk5C0 * dist;
                    score += unk5C4 * fn_dot(dir, itsFacing);
                    score -= unk5C8 * fn_dot(dir, facing);
                    if (score > bestScore) {
                        bestScore = score;
                        best = h;
                    }
                    break;
                }
            }
        }
    }
    unk630 = 0.0f;
    int team = fn_scriptInt(owner, "m_teamIndex", 0);
    for (unsigned int i = 0; i < world->unk19C.unk4; i++) {
        Struct_80026CAC h = world->unk19C.unk0[i];
        Struct_80021F3C* o = fn_getObject(h);
        int itsTeam = static_cast<Struct_8004729C*>(o->unk24)->fn_80047610("m_teamIndex", 0);
        if (o != 0 && (itsTeam == team || itsTeam == -1)) {
            float score = 0.0f;
            if (h == unk39C) {
                score += unk5CC;
            }
            RwMatrix* m = RwFrameGetLTM(o->unk6C);
            Struct_80007C74 itsFacing(m->unk20);
            Struct_80007C74 at(m->unk30);
            at.y = 0.0f;
            fn_normalize(itsFacing);
            Struct_80007C74 toUs(pos.x - at.x, 0.0f, pos.z - at.z);
            float dist = sqrtf(toUs.fn_lengthSq());
            Struct_80007C74 dir = fn_scaled(toUs, dist);
            float near = dist;
            if (near < unk5D0) {
                near = unk5D0;
            }
            // How likely it is to swing its net goes with how many are in reach
            if (itsTeam == team) {
                score += unk5D0;
                score += unk5D0 / near;
                if (dist < unk60C) {
                    unk630 += 1.0f;
                }
            } else {
                score -= unk5D0;
                score -= unk5D0 / near;
                if (dist < unk60C) {
                    unk630 -= 0.5f;
                }
            }
            score += unk5D4 * fn_dot(dir, itsFacing);
            score -= unk5D8 * fn_dot(dir, facing);
            // Not if the king jellyfish is near it, or near the way there
            Struct_80007C74 fromKing(at.x - unk63C, 0.0f, at.z - unk644);
            float kingDist = sqrtf(fromKing.fn_lengthSq());
            if (kingDist < unk634 * fn_800BF968(4, false, unk150)) {
                score -= 1000.0f;
            } else {
                Struct_80007C74 toKing(unk63C - pos.x, 0.0f, unk644 - pos.z);
                float toKingDist = sqrtf(toKing.fn_lengthSq());
                if (toKingDist < 0.000001f) {
                    toKingDist = 0.000001f;
                }
                toKing *= 1.0f / toKingDist;
                Struct_80007C74 way(at.x - pos.x, 0.0f, at.z - pos.z);
                float wayDist = sqrtf(way.fn_lengthSq());
                if (wayDist < 0.000001f) {
                    wayDist = 0.000001f;
                }
                way *= 1.0f / wayDist;
                if (wayDist > toKingDist - unk634 * fn_800BF968(4, false, unk150)) {
                    float along = fn_dot(toKing, way);
                    if (along > 0.0f) {
                        way *= along * toKingDist;
                        way += pos;
                        Struct_80007C74 off(way.x - unk63C, 0.0f, way.z - unk644);
                        float offDist = sqrtf(off.fn_lengthSq());
                        if (offDist < unk634 * fn_800BF968(4, false, unk150)
                            && toKingDist > unk634 * fn_800BF968(4, false, unk150)) {
                            score -= 1000.0f;
                        }
                    }
                }
            }
            if (score > bestScore) {
                bestScore = score;
                best = h;
            }
        }
    }
    unk39C = best;
    Struct_80021F3C* target = fn_getObject(unk39C);
    unk64C = target;
    if (target != 0) {
        Struct_80007C74 to(RwFrameGetLTM(target->unk6C)->unk30);
        if (target->fn_vt44() == 0x33u) {
            // Away from a catcher
            to = pos + (pos - to);
        }
        unk5F0 = to;
        unk654 = true;
    }
}

// 0x800E8558
// Walks it towards its target (if it has one), and steps its walking animations
void Struct_800E3B9C::fn_800E8558(Struct_800331EC* mover) {
    fn_800C0580(mover);
    if (unk654) {
        RwFrame* frame = fn_owner()->unk6C;
        Struct_80007C74 pos(frame->unk10.unk30.x, 0.0f, frame->unk10.unk30.z);
        if (sqrtf((unk5F0 - pos).fn_lengthSq()) < 0.3f) {
            unk654 = false;
        }
        if (unk654) {
            mover->fn_vt8C(&unk5F0);
            mover->fn_vt54(1);
        }
    } else {
        mover->fn_vt54(0);
    }
    mover->fn_vt6C(8);
    mover->fn_vt98(unk144);
    fn_800BFA38(mover, false, -1.0f);
}

// 0x800E876C
// Where the middle of the jellyfish in the second list that are in state 3 is
Struct_80007C74 Struct_800E3B9C::fn_800E876C() {
    // NON-MATCHING: first draft
    Struct_80007C74 sum(0.0f, 0.0f, 0.0f);
    int count = 0;
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(fn_owner()->unk50);
    for (int i = 0; i < world->unk19C.unk4; i++) {
        Struct_80026CAC h = world->unk19C[i];
        Struct_80021F3C* o = fn_getObject(h);
        if (o != 0) {
            Struct_800DB18C* jelly = static_cast<Struct_800DB18C*>(o->unk34);
            if (jelly != 0 && jelly->unk50 == 3) {
                count++;
                RwMatrix* m = RwFrameGetLTM(o->unk6C);
                sum.x += m->unk30.x;
                sum.y += m->unk30.y;
                sum.z += m->unk30.z;
            }
        }
    }
    if (count > 0) {
        float scale = 1.0f / (float)count;
        return Struct_80007C74(sum.x * scale, sum.y * scale, sum.z * scale);
    }
    return sum;
}

// 0x800E88D4
// Plays its walking animations while a script has it
void Struct_800E3B9C::fn_800E88D4() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_owner();
    Struct_8001DA18* anim = o->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    unk68.fn_8001CE00(anim);
    fn_800E6044(mover, anim);
    unk68.fn_8001CE54();
}

// 0x800E8B28
// Names its animations: the flute's idle, walk, run and jump, and the net's idle, run, fall, zap
// and swipe
void Struct_800E3B9C::fn_vt58() {
    unk3BC[0].unk14 = 2;
    unk3BC[0].unk28 = "FluteIdle";
    unk3BC[1].unk14 = 2;
    unk3BC[1].unk28 = "FluteWalk";
    unk3BC[2].unk14 = 2;
    unk3BC[2].unk28 = "FluteRun";
    unk3BC[3].unk14 = 8;
    unk3BC[3].unk18 = 0.0f;
    unk3BC[3].unk1C = 20.0f;
    unk3BC[3].unk28 = "FluteJump";
    unk3BC[4].unk14 = 2;
    unk3BC[4].unk28 = "NetIdle";
    unk3BC[5].unk14 = 2;
    unk3BC[5].unk28 = "NetRun";
    unk3BC[6].unk18 = 0.0f;
    unk3BC[6].unk14 = 8;
    unk3BC[6].unk1C = 0.4f;
    unk3BC[6].unk28 = "NetFall";
    unk3BC[7].unk18 = 0.0f;
    unk3BC[7].unk14 = 8;
    unk3BC[7].unk1C = 0.4f;
    unk3BC[7].unk28 = "NetZap";
    unk3BC[8].unk18 = 0.2f;
    unk3BC[8].unk14 = 8;
    unk3BC[8].unk1C = 0.4f;
    unk3BC[8].unk28 = "NetSwipe";
}

// 0x800E8C8C
// Gets how many jellyfish the catcher has caught
int fn_800E8C8C(gmThread* a_thread) {
    Struct_800E3B9C* part = fn_catcherPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->unk648);
    return GM_OK;
}

// 0x800E8D50
// Adds to how many jellyfish the catcher has caught
int fn_800E8D50(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(count, 0);
    Struct_800E3B9C* part = fn_catcherPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk648 += count;
    return GM_OK;
}

// 0x800E8E1C
// Has a script take the catcher over (it stops what it's doing, standing still), or give it back
int fn_800E8E1C(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_800E3B9C* part = fn_catcherPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if ((on != 0) != part->unk653) {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(part->fn_owner()->unk28);
        if (on != 0) {
            part->unk5FC = mover->fn_vt60();
            mover->fn_vt64(0x400);
            mover->fn_vt98(part->unk144);
        } else {
            mover->fn_vt64(part->unk5FC);
            mover->fn_vt98(0.0f);
        }
        mover->fn_vt54(0);
        part->unk653 = on != 0;
    }
    return GM_OK;
}

// 0x800E8FB0
// Gets whether the catcher plays the flute
int fn_800E8FB0(gmThread* a_thread) {
    Struct_800E3B9C* part = fn_catcherPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->unk600 != 0);
    return GM_OK;
}

// 0x800E9080
// Gets how cooled down the flute is (0 to 1)
int fn_800E9080(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_800E3B9C* part = fn_catcherPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    float cooling = 0.0f;
    if (part->unk624 > 0.0f) {
        cooling = part->unk624 / part->unk618;
    }
    a_thread->PushFloat(cooling);
    return GM_OK;
}

// Starts the script function name of o (with a call to the object's script), pushing the script
// user object of other as its parameter (null if it has no script)
static inline bool fn_beginScript(Struct_80021F3C* o, const char* name, bool delay) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 && gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), delay)) {
        gmCallScript::Thread()->m_user = (int)o;
        return true;
    }
    return false;
}

// 0x800E9158
// Sets the property of the object a script function is called on, from the first parameter
int fn_800E9158(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_800E3B9C* part = fn_catcherPart(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    Struct_8009A2A8 s(name);
    if (s.fn_length() > 0) {
        part->unk3A4 = static_cast<Struct_80021F3C*>(part->Struct_80023F8C::unk4)->unk50->fn_8005E4E0(s.unk0);
    } else {
        part->unk3A4 = 0;
    }
    return GM_OK;
}

// 0x800E9260
// Registers the scripts' functions of the catcher's objects
void fn_800E9260(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039B4E0, 6);
}

// 0x800E92A0
// Calls o's script function name with other
void fn_800E92A0(Struct_80021F3C* o, const char* name, Struct_80021F3C* other) {
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name, false)) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::End();
    }
}

// 0x800E9520
// Calls o's script function name with an int
void fn_800E9520(Struct_80021F3C* o, const char* name, int* value) {
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name, false)) {
        gmCallScript::AddParamInt(*value);
        gmCallScript::End();
    }
}

// What the catcher's scripts can call
gmFunctionEntry lbl_8039B4E0[6] = {
    {"TP_PlayerGetJellyfish", fn_800E8C8C},
    {"TP_PlayerModJellyfish", fn_800E8D50},
    {"TP_PlayerSetScriptedState", fn_800E8E1C},
    {"TP_PlayerIsPiper", fn_800E8FB0},
    {"TP_PlayerGetPiperCooling", fn_800E9080},
    {"TP_PlayerSetDepot", fn_800E9158},
};
