// Surf Resc-Goo: The fisher part: it walks to a spot, casts a line, reels items in from the
// whirlpool and keeps score, by the pad or by the computer, with its script functions. The file
// name and the names in it are made up.
// NON-MATCHING: 10 functions

#include "game/minigames/goolagoon/surfrescgoo/unk_802138F8.h"
#include "game/minigames/goolagoon/surfrescgoo/unk_80218D18.h"
#include "game/players/unk_800BE874.h"
#include "game/ui/widgets/unk_80212DD4.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800DA9D0.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/system/unk_80020014.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"

// The fishing line's object, between the rod and the hook (only what's used of it)
class Struct_802137A4_Line : public Struct_80021F3C {
public:
    /* 0x70 */ Struct_80026CAC unk70;  // the rod
    /* 0x74 */ Struct_80026CAC unk74;  // the hook
};

inline Struct_80007C74::Struct_80007C74() {}

#pragma explicit_zero_data on
// The range of the player's cast power
float lbl_804E5ED8 = 0.0f;
float lbl_804E5EDC = 1.0f;
// The default offsets of the point on an item the hook goes for
float lbl_804E5EE0 = 0.0f;
float lbl_804E5EE4 = 0.0f;
float lbl_804E5EE8 = 0.0f;
// The range of how far the hook's got
float lbl_804E5EEC = 0.0f;
float lbl_804E5EF0 = 1.0f;
// The default offsets of a caught item from the hook
float lbl_804E5EF4 = 0.0f;
float lbl_804E5EF8 = 0.0f;
float lbl_804E5EFC = 0.0f;
// The range of the computer's cast power
float lbl_804E5F00 = 0.0f;
float lbl_804E5F04 = 1.0f;
// The shortest time reeling takes
float lbl_804E5F08 = 0.01f;
// The range of the cast power a script's given
float lbl_804E5F0C = 0.0f;
float lbl_804E5F10 = 1.0f;
#pragma explicit_zero_data reset

// Adds an object to the call (null if it's gone)
static inline void fn_addObject(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    Struct_80021F3C* who = fn_getObject(h);
    if (who != 0) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(who->fn_80022D64())->fn_8004724C());
    } else {
        gmCallScript::AddParamNull();
    }
}

// The four script calls below are inline (but too big to be expanded), so they come out after
// everything else.

// 0x80217B28
// Calls o's script function name with an object
inline void fn_80217B28(const Struct_80021F3C* o, const char* name, const Struct_80026CAC& h) {
    if (fn_beginScript(o, name)) {
        fn_addObject(h);
        gmCallScript::End();
    }
}

// 0x80217E2C
// Calls o's script function name with two objects
inline void fn_80217E2C(const Struct_80021F3C* o, const char* name, const Struct_80026CAC& h,
                 const Struct_80026CAC& h2) {
    if (fn_beginScript(o, name)) {
        fn_addObject(h);
        fn_addObject(h2);
        gmCallScript::End();
    }
}

// 0x8021820C
// Calls o's script function name(f)
inline void fn_8021820C(const Struct_80021F3C* o, const char* name, const float& f) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(f);
        gmCallScript::End();
    }
}

// 0x80218478
// Calls o's script function name(a, b, c)
inline void fn_80218478(const Struct_80021F3C* o, const char* name, const int& a, const int& b, const int& c) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::AddParamInt(b);
        gmCallScript::AddParamInt(c);
        gmCallScript::End();
    }
}

// A matrix's vector as the game's
static inline const Struct_80007C74& fn_vec(const RwV3d& v) {
    // NON-MATCHING: first draft
    return reinterpret_cast<const Struct_80007C74&>(v);
}

// Whether a button's held (through the pad's button map)
static inline bool fn_down(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    int b = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << b)) != 0;
}

// Whether a button's been let go this frame
static inline bool fn_letGo(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    unsigned char b = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << b)) == 0 && (pad->unk14 & (1 << b)) != 0;
}

// Whether the fisher lets the line go
static inline bool fn_released(Struct_8021397C* p) {
    // NON-MATCHING: first draft
    if (p->unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(p->unk148, 4);
        if (pad != 0 && fn_letGo(pad, 0x66)) {
            return true;
        }
    } else {
        Struct_80218D9C* pool = p->fn_80217344();
        if (pool != 0) {
            float phase = pool->fn_8021A158(p->unk3B4);
            if (p->unk3BC) {
                if (phase < 0.25f) {
                    phase += 0.25f;
                } else {
                    phase -= 0.25f;
                }
            }
            if (p->unk3CC >= phase) {
                return true;
            }
        }
    }
    return false;
}

// 0x802138F8
// Destroys the fisher
Struct_8021397C::~Struct_8021397C() {
}

// 0x8021397C
// Makes a fisher for o from the data
Struct_8021397C* fn_8021397C(Struct_80021F3C* o, Struct_8021397C_Data* data) {
    Struct_8021397C* p = (Struct_8021397C*)fn_800959F4(sizeof(Struct_8021397C), 0);
    new (p) Struct_8021397C;
    p->fn_vt10(o);
    p->fn_800BEBE8(data, true);
    p->unk418 = data->unkC4;
    p->unk420 = data->unkE0;
    p->unk424 = data->unkD4;
    p->unk42C = data->unkD0;
    p->unk430 = data->unkC8;
    p->unk434 = data->unkCC;
    p->unk44C = data->unkD8;
    p->unk450 = data->unkDC;
    p->unk3C4 = data->unkE4;
    p->unk43C = data->unkE8;
    p->unk410 = data->unkEC;
    p->unk40C = data->unkF0;
    p->fn_80213D64(1);
    fn_80217AE0(lbl_804E6770);
    return p;
}

// 0x80213B18
// Releases it
void Struct_8021397C::fn_vt0C() {
    if (unk454 != 0) {
        delete unk454;
    }
    this->~Struct_8021397C();
    fn_80095A24(this);
}

// 0x80213B70
// Finds the whirlpool, hook, rod and line, puts the rod in its hand, and starts
bool Struct_8021397C::fn_vt14() {
    // NON-MATCHING: first draft
    bool r = Struct_800BE874::fn_vt14();
    Struct_80021F3C* o = fn_object();
    Struct_8005DF84* world = o->unk50;
    unk3A8 = fn_vec(o->unk6C->unk10.unk30);
    Struct_80021F3C* pool = world->fn_8005E4E0(unk418);
    if (pool != 0) {
        unk41C = pool->unk58;
    }
    const char* room = o->unk60[0]->unk2C->unk8;
    Struct_80021F3C* hook = world->fn_vt48(unk424, 0, room, false);
    if (hook != 0) {
        unk428 = hook->unk58;
    }
    Struct_80021F3C* rod = world->fn_vt48(unk434, 0, room, false);
    if (rod != 0) {
        unk438 = rod->unk58;
        Struct_80007BC8 m;
        m.fn_identity();
        m.unkC &= ~0x20000;
        RwFrameTransform(rod->unk6C, reinterpret_cast<const RwMatrix*>(&m), 0);
        o->fn_80022E30()->fn_8002D240(rod->fn_80022E30(), unk430);
    }
    Struct_802137A4_Line* line =
        static_cast<Struct_802137A4_Line*>(world->fn_vt48(unk42C, 0, room, false));
    if (line != 0) {
        line->unk70 = rod;
        line->unk74 = hook;
    }
    float s = fn_800BF968(0, false, unk150);
    if (unk148 < 0) {
        s *= -1.0f;
    }
    unk450 -= unk450 * s;
    return r;
}

// 0x80213D64
// Changes what it's doing
void Struct_8021397C::fn_80213D64(int state) {
    if (state == 1) {
        if (unk39C == 2) {
            fn_800DA790(fn_object(), "OnCastInterruptedByScriptedState");
        }
        if (unk39C == 4 && !unk3A4) {
            unk3A4 = true;
            return;
        }
        unk3A4 = false;
    }
    if (state != unk39C) {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
        mover->fn_vt64(0);
        mover->fn_vt98(0.0f);
        mover->fn_vt54(0);
        switch (state) {
        case 0:
            mover->fn_vt64(0x40B);
            unk440.x = unk440.y = unk440.z = 0.0f;
            unk3B8 = 0.0f;
            break;
        case 1:
            mover->fn_vt64(0x400);
            mover->fn_vt98(unk144);
            break;
        case 2:
            mover->fn_vt12C();
            mover->fn_vtB0(0.0f);
            mover->fn_vt64(0x403);
            unk68.fn_8001D09C(0.01f);
            unk3C0 = 0.0f;
            unk3C8 = unk45C[2].unk0 != 0 ? unk45C[2].unk0->unk8 : 0.0f;
            break;
        case 3:
            break;
        case 5:
            mover->fn_vt12C();
            mover->fn_vtB0(0.0f);
            mover->fn_vt64(0x403);
            unk68.fn_8001D09C(0.01f);
            unk3C0 = 0.0f;
            break;
        }
        unk39C = state;
        unk3A0 = 0;
    }
}

// 0x80213FB8
// Steps it on
void Struct_8021397C::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    switch (unk39C) {
    case 0:
        fn_802140C4(dt);
        break;
    case 1:
        fn_80214060(dt);
        break;
    case 2:
        fn_80214C28(dt);
        break;
    case 4:
        fn_80215EA0(dt);
        break;
    case 5:
        fn_80215954(dt);
        break;
    }
    fn_vt70(dt);
}

// 0x80214060
// In a scripted state: just swings the hook and plays the walking
void Struct_8021397C::fn_80214060(float dt) {
    Struct_8001DA18* anim = fn_object()->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    fn_80216240(dt);
    fn_800BF8D8(&unk45C[1]);
    fn_80217390(mover, anim);
}

// 0x802140C4
// Walking: by the computer, or by the pad's stick (relative to the camera), casting on a button
void Struct_8021397C::fn_802140C4(float dt) {
    // NON-MATCHING: first draft
    fn_80216240(dt);
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    Struct_8001DA18* anim = fn_object()->unk30;
    fn_800BF8D8(&unk45C[1]);
    if (unk148 >= 0) {
        Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
        Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            float x = pad->fn_80029FFC(0) / 127.0f;
            float y = pad->fn_80029FFC(1) / 127.0f;
            if (camera != 0) {
                const RwMatrix* ltm = RwFrameGetLTM(camera->unk6C);
                Struct_80007C74 right(ltm->unk0);
                Struct_80007C74 at(ltm->unk20);
                Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
                at.y = 0.0f;
                fn_normalize(at);
                at *= -y;
                dir += at;
                right.y = 0.0f;
                fn_normalize(right);
                right *= -x;
                dir += right;
                dir *= unk144;
                float speed = sqrtf(dir.fn_lengthSq()) * unk68.unkD4;
                if (speed > unk144 * unk68.unkD4) {
                    speed = unk144 * unk68.unkD4;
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
                if (fn_down(pad, 0x66)) {
                    if (fn_8021675C()) {
                        fn_80213D64(2);
                    } else {
                        fn_80213D64(5);
                    }
                }
            }
        } else {
            mover->fn_vt54(0);
        }
    } else {
        fn_80214840(dt);
    }
    fn_80217390(mover, anim);
}

// 0x80214840
// The computer walking: to where an item's coming, and casting when it gets there
void Struct_8021397C::fn_80214840(float dt) {
    // NON-MATCHING: first draft
    unk3B8 += dt;
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    mover->fn_vt64(0x400);
    mover->fn_vt98(unk144);
    mover->fn_vtB8(540.0f);
    fn_800C0580(static_cast<Struct_800331EC*>(o->unk28));
    Struct_80218D9C* pool = fn_80217344();
    if (pool != 0) {
        if (!pool->fn_802198D0(unk3B4)) {
            unk3B4 = pool->fn_8021A028(Struct_80026CAC());
        }
    }
    Struct_80021F3C* item = fn_getObject(unk3B4);
    if (item == 0) {
        unk3B4 = pool->fn_8021A028(Struct_80026CAC());
        item = fn_getObject(unk3B4);
    }
    if (item != 0) {
        unk3A8 = Struct_80007C74(item->unk6C->unk10.unk30);
        mover->fn_vt8C(&unk3A8);
        mover->fn_vt54(1);
        if (sqrtf((unk3A8 - Struct_80007C74(o->unk6C->unk10.unk30)).fn_lengthSq()) < 0.5f) {
            if (fn_8021675C()) {
                float r = fn_randRange(0.0f, 1.0f);
                unk3BC = fn_800BF968(1, true, unk150) < r;
                fn_80213D64(2);
            } else {
                fn_80213D64(5);
            }
        } else if (unk3B8 >= 5.0f) {
            unk3B4 = pool->fn_8021A028(unk3B4);
            unk3B8 = 0.0f;
        }
    }
    fn_80216888(dt, mover);
}

// 0x80214C28
// Casting: pulls back (the power rising) until let go, swings the line out and then flies the hook
// to the item (or into the water)
void Struct_8021397C::fn_80214C28(float dt) {
    // NON-MATCHING: first draft
    Struct_8001DA18* anim = fn_object()->unk30;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
    mover->fn_vt54(2);
    Struct_80007C74 forward(0.0f, 0.0f, 1.0f);
    mover->fn_vt8C(&forward);
    switch (unk3A0) {
    case 0: {
        unk3C0 += dt;
        unk3CC = fn_clamp(unk3C0 / unk3C4, lbl_804E5ED8, lbl_804E5EDC);
        if (fn_released(this)) {
            unk3A0 = 2;
            unk3C0 = 0.0f;
            fn_8021820C(fn_object(), "OnCastReleased", unk3CC);
        }
        if (unk3C0 >= unk3C4) {
            fn_800DA790(fn_object(), "OnCastFullPower");
            unk3A0 = 1;
            unk3CC = 1.0f;
        }
        fn_80216240(dt);
        unk68.fn_8001CE00(anim);
        if (unk45C[2].unk4 != 0) {
            unk45C[2].unk4->fn_setPhase(unk3CC);
        }
        unk45C[2].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    }
    case 1:
        if (fn_released(this)) {
            fn_8021820C(fn_object(), "OnCastReleased", unk3CC);
            unk3A0 = 2;
            unk3C0 = 0.0f;
        }
        fn_80216240(dt);
        unk68.fn_8001CE00(anim);
        unk45C[3].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    case 2: {
        unk3C0 += dt;
        float t = unk3C0 / unk3C8;
        unk68.fn_8001CE00(anim);
        unk45C[3].unkC = -1.0f;
        unk45C[2].unkC = -1.0f;
        unk45C[4].unkC = 1.0f;
        float start = 1.0f - unk3CC;
        if (unk45C[4].unk4 != 0) {
            unk45C[4].unk4->fn_setPhase(t * (1.0f - start) + start);
        }
        unk45C[4].unkC = 1.0f;
        unk68.fn_8001CE54();
        Struct_80021F3C* hook = fn_getObject(unk428);
        Struct_80021F3C* rod = fn_getObject(unk438);
        if (hook != 0 && rod != 0) {
            Struct_80007C74 pos(RwFrameGetLTM(rod->unk6C)->unk30);
            float angle = 3.1415927f * t;
            Struct_80031DC8_Matrix m = hook->unk6C->unk10;
            float power = unk420 * unk3CC;
            float radius = t * (power - unk420) + unk420;
            float y = -radius * (float)cos(angle) + pos.y;
            float z = -radius * (float)sin(angle) + pos.z;
            m.unk30.x = pos.x;
            m.unk30.y = y;
            m.unk30.z = z;
            m.unkC &= ~0x20000;
            RwFrameTransform(hook->unk6C, &m, 0);
        }
        if (t >= 1.0f) {
            unk3A0 = 3;
            if (hook != 0) {
                unk3E0 = fn_vec(hook->unk6C->unk10.unk30);
                Struct_80218D9C* pool = fn_80217344();
                if (pool != 0) {
                    unk3D0 = pool->fn_80219A70(unk3CC, unk450, unk3E0, unk3D4);
                }
                unk3C0 = 0.0f;
            }
        }
        break;
    }
    case 3: {
        unk3C0 += dt;
        Struct_80021F3C* hook = fn_getObject(unk428);
        if (hook != 0) {
            Struct_80031DC8_Matrix m = hook->unk6C->unk10;
            Struct_80007C74 pos(m.unk30);
            Struct_80218D9C* pool = fn_80217344();
            Struct_80021F3C* item = fn_getObject(unk3D0);
            if (item == 0 || !pool->fn_802198D0(unk3D0)) {
                unk3D0 = pool->fn_80219AE4(unk450, unk3D4, pos);
                item = fn_getObject(unk3D0);
            } else {
                unk3D4 = fn_vec(item->unk6C->unk10.unk30);
            }
            Struct_80007C74 goal = unk3D4;
            if (item != 0 && item->unk24 != 0) {
                goal.x +=
                    static_cast<Struct_8004729C*>(item->unk24)
                        ->fn_8004766C("m_hookOffsetX", lbl_804E5EE0);
                goal.y +=
                    static_cast<Struct_8004729C*>(item->unk24)
                        ->fn_8004766C("m_hookOffsetY", lbl_804E5EE4);
                goal.z +=
                    static_cast<Struct_8004729C*>(item->unk24)
                        ->fn_8004766C("m_hookOffsetZ", lbl_804E5EE8);
            }
            float dy = unk3E0.y - goal.y;
            float time = sqrtf(2.0f * -dy / unk44C);
            float k = fn_clamp(unk3C0 / time, lbl_804E5EEC, lbl_804E5EF0);
            pos.x = k * (goal.x - unk3E0.x) + unk3E0.x;
            pos.z = k * (goal.z - unk3E0.z) + unk3E0.z;
            pos.y = dy * (float)cos(1.5707964f * k) + goal.y;
            m.unk30.x = pos.x;
            m.unk30.y = pos.y;
            m.unk30.z = pos.z;
            m.unkC &= ~0x20000;
            RwFrameTransform(hook->unk6C, &m, 0);
            const Struct_80007C74& d = pos - goal;
            if (sqrtf(d.fn_lengthSq()) < 0.1f) {
                unk458 = 0.15f;
                unk454 = pool->fn_80219DE4(unk450, pos);
                if (unk454 != 0) {
                    Struct_80021F3C* caught = fn_getObject(unk454->unk0);
                    if (caught != 0) {
                        Struct_80007BC8 offset;
                        offset.fn_identity();
                        if (caught->unk24 != 0) {
                            float ox =
                                static_cast<Struct_8004729C*>(caught->unk24)
                                    ->fn_8004766C("m_hookOffsetX", lbl_804E5EF4);
                            float oy =
                                static_cast<Struct_8004729C*>(caught->unk24)
                                    ->fn_8004766C("m_hookOffsetY", lbl_804E5EF8);
                            float oz =
                                static_cast<Struct_8004729C*>(caught->unk24)
                                    ->fn_8004766C("m_hookOffsetZ", lbl_804E5EFC);
                            unk458 = oy;
                            RwMatrix* mm = reinterpret_cast<RwMatrix*>(&offset);
                            mm->unk30.x = -1.0f * ox;
                            mm->unk30.y = -1.0f * oy;
                            mm->unk30.z = -1.0f * oz;
                        }
                        RwMatrix* mm = reinterpret_cast<RwMatrix*>(&offset);
                        mm->unkC &= ~0x20000;
                        RwFrameTransform(caught->unk6C, mm, 0);
                        hook->fn_80022E30()->fn_8002D240(caught->fn_80022E30(), "");
                        fn_80217E2C(fn_object(), "OnHookedItem", hook->unk58, unk454->unk0);
                    }
                } else {
                    fn_80217B28(fn_object(), "OnHookSplash", hook->unk58);
                }
                fn_80215B48();
            }
        }
        unk68.fn_8001CE00(anim);
        unk45C[8].unkC = 1.0f;
        unk68.fn_8001CE54();
        break;
    }
    }
}

// 0x80215954
// A failed cast: still charges for the computer, and goes back to walking when let go
void Struct_8021397C::fn_80215954(float dt) {
    Struct_8001DA18* anim = fn_object()->unk30;
    bool computer = unk148 < 0;
    if (computer) {
        unk3C0 += dt;
        unk3CC = fn_clamp(unk3C0 / unk3C4, lbl_804E5F00, lbl_804E5F04);
    }
    if (fn_released(this)) {
        if (computer) {
            Struct_80218D9C* pool = fn_80217344();
            if (pool != 0) {
                unk3B4 = pool->fn_8021A028(unk3B4);
            }
        }
        fn_80213D64(0);
    }
    fn_80216240(dt);
    unk68.fn_8001CE00(anim);
    unk45C[9].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80215B48
// Starts reeling the hook in: puts it on the water and works out how long it takes
void Struct_8021397C::fn_80215B48() {
    Struct_80021F3C* hook = fn_getObject(unk428);
    Struct_80021F3C* rod = fn_getObject(unk438);
    if (hook != 0 && rod != 0) {
        Struct_80031DC8_Matrix m = hook->unk6C->unk10;
        float x = m.unk30.x;
        float z = m.unk30.z;
        Struct_80218D9C* pool = fn_80217344();
        float y = pool != 0 ? unk458 + pool->fn_8021A28C(z) : unk458;
        m.unk30.x = x;
        m.unk30.y = y;
        m.unk30.z = z;
        m.unkC &= ~0x20000;
        RwFrameTransform(hook->unk6C, &m, 0);
        unk3EC = Struct_80007C74(x, y, z);
        unk3F8 = Struct_80007C74(RwFrameGetLTM(rod->unk6C)->unk30);
        unk3F8.y = y;
    }
    const Struct_80007C74& delta = unk3F8 - unk3EC;
    unk408 = sqrtf(delta.fn_lengthSq()) / unk410;
    unk408 = lbl_804E5F08 > unk408 ? lbl_804E5F08 : unk408;
    unk404 = 0.0f;
    fn_80213D64(4);
    fn_800DA790(fn_object(), "OnHookRecoilStart");
}

// 0x80215EA0
// Reeling: swings the hook (and the catch) back to the rod, then scores it
void Struct_8021397C::fn_80215EA0(float dt) {
    // NON-MATCHING: first draft
    Struct_8001DA18* anim = fn_object()->unk30;
    unk404 += dt;
    if (unk404 < unk408) {
        Struct_80021F3C* hook = fn_getObject(unk428);
        Struct_80031DC8_Matrix m = hook->unk6C->unk10;
        float t = unk404 / unk408;
        Struct_80007C74 pos = unk3EC + (unk3F8 - unk3EC) * t;
        pos.y += unk40C * (float)sin(3.1415927f * t);
        m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
        m.unkC &= ~0x20000;
        RwFrameTransform(hook->unk6C, &m, 0);
    } else {
        fn_800DA790(fn_object(), "OnHookRecoilFinish");
        if (unk454 != 0) {
            fn_802161CC(unk454->unk8, unk454->unk1C);
            Struct_80021F3C* o = fn_getObject(unk454->unk0);
            if (o != 0) {
                o->fn_vt20();
            }
            delete unk454;
            unk454 = 0;
        }
        if (unk3A4) {
            fn_80213D64(1);
        } else {
            fn_80213D64(0);
        }
    }
    unk68.fn_8001CE00(anim);
    if (unk3A0 == 0) {
        int i = 6;
        if (unk454 != 0) {
            i = 5;
        }
        unk45C[i].unkC = 1.0f;
        float phase = unk45C[i].unk4 != 0 ? unk45C[i].unk4->fn_phase() : 0.0f;
        if (phase > 0.95f) {
            unk3A0++;
        }
    } else {
        unk45C[7].unkC = 1.0f;
    }
    unk68.fn_8001CE54();
}

// 0x802161CC
// Adds to the score and tells the script
void Struct_8021397C::fn_802161CC(int points, bool good) {
    unk414 += points;
    if (unk414 < 0) {
        unk414 = 0;
    }
    fn_80218478(fn_object(), "OnScore", unk414, points, good != 0);
}

// 0x80216240
// Swings the hook on the end of the line
void Struct_8021397C::fn_80216240(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* hook = fn_getObject(unk428);
    Struct_80021F3C* rod = fn_getObject(unk438);
    if (rod != 0 && hook != 0) {
        const RwMatrix* ltm = RwFrameGetLTM(rod->unk6C);
        Struct_80007C74 top(ltm->unk30);
        Struct_80031DC8_Matrix m = hook->unk6C->unk10;
        Struct_80007C74 pos(m.unk30);
        Struct_80007C74 dir = fn_normalized(pos - top);
        unk440.y += unk44C * dt;
        float drag = (-1.0f * unk440.fn_lengthSq()) / unk420;
        Struct_80007C74 pull(dir.x * drag, dir.y * drag, dir.z * drag);
        unk440 += pull * dt;
        unk440 -= dir * fn_dot(unk440, dir);
        unk440 *= 0.95f;
        pos += unk440 * dt;
        dir = fn_normalized(pos - top);
        pos = top + dir * unk420;
        m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
        m.unkC &= ~0x20000;
        RwFrameTransform(hook->unk6C, &m, 0);
    }
}

// 0x8021675C
// Whether no one ahead is in its lane, casting
bool Struct_8021397C::fn_8021675C() {
    // NON-MATCHING: first draft
    Struct_80021F3C* self = fn_object();
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(self->unk50);
    float x = self->unk6C->unk10.unk30.x;
    float z = self->unk6C->unk10.unk30.z;
    for (unsigned int i = 0; i < level->unk18C.unk4; i++) {
        Struct_80026CAC h = level->unk18C.unk0[i];
        if (!(h == self->unk58)) {
            Struct_80021F3C* o = fn_getObject(h);
            if (o != 0) {
                Struct_80007C74 pos(o->unk6C->unk10.unk30);
                if (fabsf(pos.x - x) < unk43C) {
                    Struct_8021397C* other = static_cast<Struct_8021397C*>(o->unk34);
                    if (pos.z > z || !other->fn_free()) {
                        fn_800DA790(fn_object(), "OnNoCast");
                        return false;
                    }
                }
            }
        }
    }
    fn_800DA790(fn_object(), "OnCast");
    return true;
}

// 0x80216888
// Looks round for walls with the probes and walks the clearest way towards where it was going
void Struct_8021397C::fn_80216888(float dt, Struct_800331EC* mover) {
    // NON-MATCHING: first draft
    if (!(mover->fn_vt50() & 1)) {
        return;
    }
    if (dt >= 0.0f && unk334 >= 0.0f) {
        unk334 -= dt;
    }
    Struct_800146B8* world = fn_object()->unk50->unk58;
    if (world == 0) {
        return;
    }
    Struct_8000A870 hit;
    Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
    Struct_80007C74 pos(m.unk30);
    float room = unk320 - unk324;
    Struct_80007C74 dir = *mover->fn_vt80();
    dir -= pos;
    float length = sqrtf(dir.fn_lengthSq());
    if (length - unk324 < room) {
        room = length - unk324;
    }
    if (room <= 0.0f) {
        return;
    }
    fn_normalize(dir);
    int i;
    for (i = 0; i < 16; i++) {
        unk190[i].unk14 = true;
        Struct_80007C74 way;
        unk190[i].fn_way(&way);
        unk190[i].unkC = fn_dot(way, dir);
        unk190[i].unk10 = room;
    }

    // Its own collision object is left out while the probes are cast
    Struct_80009DAC* body = fn_object()->unk2C->unk14;
    int mask = body->unk5C;
    body->unk5C = 0;
    bool allClear = true;
    bool allBlocked = true;
    for (i = 0; i < 16; i++) {
        Struct_80007C74 from(pos);
        from.y += 0.3f;
        Struct_80007C74 to;
        unk190[i].fn_way(&to);
        to *= room;
        to += from;
        from.y += unk324;
        to.y += unk324;
        if (world->fn_80015144(unk324, &from, &to, &hit, 6,
                               (unsigned int)fn_object()->unk60[0]) &&
            fabsf(hit.unk0.y) < 0.5f) {
            unk190[i].unk14 = false;
            from -= hit.unkC;
            unk190[i].unk10 = sqrtf(from.fn_lengthSq());
        }
        allClear &= unk190[i].unk14;
        allBlocked &= !unk190[i].unk14;
    }
    fn_object()->unk2C->unk14->unk5C = mask;

    if (allClear) {
        // It heads back to where it was going
        if (dt >= 0.0f && unk334 > 0.0f) {
            Struct_80007C74 target = *mover->fn_vt80();
            unk310 = target;
            unk31C = true;
            Struct_80007C74 step = target - unk328;
            step *= 2.0f * dt;
            step += unk328;
            mover->fn_vt8C(&step);
            unk328 = step;
        }
        return;
    }

    int best = -1;
    if (allBlocked) {
        float bestDist = -1.0f;
        for (i = 0; i < 16; i++) {
            if (unk190[i].unk10 > bestDist) {
                best = i;
                bestDist = unk190[i].unk10;
            }
        }
    } else {
        float bestDot = -1.5f;
        for (i = 0; i < 16; i++) {
            if (unk190[i].unk14 && unk190[i].unkC > bestDot) {
                best = i;
                bestDot = unk190[i].unkC;
            }
        }
    }
    if (best >= 0) {
        Struct_80007C74 way;
        unk190[best].fn_way(&way);
        way *= 2.0f * unk320;
        way += pos;
        unk310 = *mover->fn_vt80();
        unk31C = true;
        if (dt >= 0.0f) {
            if (unk334 <= 0.0f) {
                unk328 = unk310;
            }
            unk334 = 0.5f;
            Struct_80007C74 step = way - unk328;
            step *= 2.0f * dt;
            step += unk328;
            mover->fn_vt8C(&step);
            unk328 = step;
        } else {
            mover->fn_vt8C(&way);
        }
    }
}

// 0x80217344
// The whirlpool's part (0 if it's gone)
Struct_80218D9C* Struct_8021397C::fn_80217344() {
    Struct_80021F3C* o = fn_getObject(unk41C);
    return o != 0 ? static_cast<Struct_80218D9C*>(o->unk34) : 0;
}

// 0x80217390
// Plays standing, walking or turning for how fast it's going
void Struct_8021397C::fn_80217390(Struct_800331EC* mover, Struct_8001DA18* anim) {
    unk68.fn_8001CE00(anim);
    float speed = sqrtf(mover->fn_vtFC()->fn_lengthSq());
    if (mover->fn_vt50() & 4) {
        unk45C[0].unkC = 1.0f;
    } else if (unk68.fn_8001CF74(speed, &unk45C[0], &unk45C[1])) {
        if (speed > 0.001f) {
            unk45C[1].unkC = 1.0f;
            unk45C[0].unkC = -1.0f;
            anim->fn_vt64(speed, 0x10);
        }
    } else if (unk68.fn_8001CF74(speed, &unk45C[1], 0)) {
        anim->fn_vt64(speed, 0x10);
    }
    unk68.fn_8001CE54();
}

// 0x802175B8
// Sets up its animations
void Struct_8021397C::fn_vt58() {
    unk45C[0].unk14 = 2;
    unk45C[0].unk28 = "Idle";
    unk45C[1].unk14 = 2;
    unk45C[1].unk28 = "Run";
    unk45C[2].unk14 = 8;
    unk45C[2].unk28 = "PullBack";
    unk45C[2].unk1C = 0.1f;
    unk45C[3].unk14 = 2;
    unk45C[3].unk28 = "FullPower";
    unk45C[4].unk14 = 8;
    unk45C[4].unk28 = "Release";
    unk45C[4].unk1C = 0.1f;
    unk45C[5].unk14 = 8;
    unk45C[5].unk28 = "WindItem";
    unk45C[5].unk1C = 0.1f;
    unk45C[6].unk14 = 8;
    unk45C[6].unk28 = "WindStart";
    unk45C[6].unk1C = 0.1f;
    unk45C[7].unk14 = 2;
    unk45C[7].unk28 = "WindLoop";
    unk45C[8].unk14 = 2;
    unk45C[8].unk28 = "CastIdle";
    unk45C[9].unk14 = 2;
    unk45C[9].unk28 = "FailCast";
}

// The fisher of the script's object (0 if it isn't one)
static inline Struct_8021397C* fn_fisher(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x6Cu) {
        return 0;
    }
    return static_cast<Struct_8021397C*>(o->unk34);
}

// 0x80217718
// Handles an animation's event
void Struct_8021397C::fn_vt5C(Struct_8001C9D4* s, const char* event) {
    Struct_800BE874::fn_vt5C(s, event);
}

// 0x80217738
// SR_AddToScore(points)
static int fn_80217738(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(points, 0);
    Struct_8021397C* p = fn_fisher(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->fn_802161CC(points, false);
    return GM_OK;
}

// 0x8021780C
// SR_GetScore()
static int fn_8021780C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8021397C* p = fn_fisher(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk414);
    return GM_OK;
}

// 0x802178EC
// SR_GetCastPower()
static int fn_802178EC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8021397C* p = fn_fisher(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(fn_clamp(p->unk3CC, lbl_804E5F0C, lbl_804E5F10));
    return GM_OK;
}

// 0x802179F0
// SR_ScriptedStateEnable(on)
static int fn_802179F0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_8021397C* p = fn_fisher(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    if (!on) {
        p->fn_80213D64(0);
    } else {
        p->fn_80213D64(1);
    }
    return GM_OK;
}

static gmFunctionEntry lbl_8039F990[] = {
    {"SR_AddToScore", fn_80217738},
    {"SR_GetScore", fn_8021780C},
    {"SR_GetCastPower", fn_802178EC},
    {"SR_ScriptedStateEnable", fn_802179F0},
};

// 0x80217AE0
// Registers the fisher's script functions
void fn_80217AE0(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_8039F990, 4);
}

// 0x8021876C
// The fisher's animations
Struct_8001C9D4* Struct_8021397C::fn_vt54(int* count) {
    *count = 10;
    return unk45C;
}
