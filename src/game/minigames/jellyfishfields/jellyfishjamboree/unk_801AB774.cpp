// Jellyfish Jamboree: The computer player that works a net catcher: it chases jellyfish and nets
// them, gets away from the ones that would zap it and from whirlpools, takes its catch to the
// extractor (finding a path there if it can't go straight) and slings jellyfish at the other
// catchers. The file name and the names in it are made up.
// NON-MATCHING: 18 functions

#include "game/system/unk_800CB2A0.h"
#include "game/objects/unk_800DC2D4.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801AB774.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018C3A0.h"
#include "game/minigames/goolagoon/weightandsea/unk_801A5D60.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018507C.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8018CA60.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017C9DC.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017B4CC.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BA64.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BBC0.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801935E8.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80190E74.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/math/unk_8009D3A8.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdlib.h>

// The weight-lifting player's functions (unk_801A5D60.cpp)
extern gmFunctionEntry lbl_8039DE3C[];
// The height paths are checked at (unk_8018507C.cpp)
extern const float lbl_804E9318;

// The values the script can change, and the range of its cleverness
static float lbl_804E5C98 = 1.1f;
static float lbl_804E5C9C = 1.0f;
static float lbl_804E5CA0 = 45.0f;
static float lbl_804E5CA4 = 1.0f;
static float lbl_804E5CA8 = 0.4f;
#pragma explicit_zero_data on
static float lbl_804E5CAC = 0.0f;
#pragma explicit_zero_data reset
static float lbl_804E5CB0 = 1.0f;

// Makes it nothing
inline void fn_zero(Struct_80007C74& v) {
    v.x = v.y = v.z = 0.0f;
}
// Makes the vector one long (or nothing if it's no length), and how long it was
inline float fn_normalize(Struct_80007C74& v) {
    float len = fn_length(v);
    if (len == 0.0f) {
        fn_zero(v);
    } else {
        v *= 1.0f / len;
    }
    return len;
}

// The same, for a vector passed by value
static inline Struct_80007C74 fn_normalized(Struct_80007C74 v) {
    fn_normalize(v);
    return v;
}

// The same, by pointer
static inline void fn_normalize(Struct_80007C74* v) {
    float len = sqrtf(v->fn_lengthSq());
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        *v = *v * (1.0f / len);
    }
}

// How far apart the two are, leaving the height out
inline float fn_flatDistance(const Struct_80007C74& a, const Struct_80007C74& b) {
    float z = a.z - b.z;
    float x = a.x - b.x;
    return sqrtf(x * x + z * z);
}
// The object's part if it's a weight-lifting player (0 if not)
inline Struct_801A5D60* fn_getPlayer(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    return o->fn_vt44() == 0x5DU ? static_cast<Struct_801A5D60*>(o->unk34) : 0;
}
// The object h is a handle to (0 if that's been freed)
inline Struct_80021F3C* fn_object(const Struct_80026CAC& handle) {
    Struct_80026CAC h(handle);
    Struct_80021F3C* o = fn_getObject(h);
    return o != 0 ? o : 0;
}
// The node after n
inline Struct_8018507C_Node* fn_next(Struct_8018507C_Node* n) {
    return n != 0 ? n->unk8 : 0;
}
// How many more jellyfish the catcher's net holds
inline unsigned int fn_netRoom(const Struct_80187194* part) {
    return 5 - part->unk5E0.unk4;
}
// Where the path's point is
inline const Struct_80007C74& fn_posOf(const Struct_80062440_Point& point) {
    return reinterpret_cast<const Struct_80007C74&>(point);
}
// Whether the two are the same
inline bool fn_equal(const Struct_80007C74& a, const Struct_80007C74& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
// Sets it to nothing
inline void fn_clear(Struct_80007C74& v) {
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
}

inline Struct_80007C74::Struct_80007C74() {}

// 0x801AB774
// A switch that starts on
Struct_801AB774::Struct_801AB774() : unk0(-100.0f), unk4(-1), unk8(true) {
}

// 0x801AB790
// Starts with nothing to do and no path
Struct_801AB790::Struct_801AB790() {
    unk398 = 0.0f;
    unk39C = 0.0f;
    unk3A0 = 0.0f;
    unk3A4 = 0.0f;
    unk3A8 = 0.0f;
    unk34C = 0.0f;
    unk350 = 0.0f;
    unk4 = 4;
    unk390.unk0 = 0;
    unk36C.unk0 = 0;
    unk358 = 0.0f;
    unk35C = -100.0f;
    fn_clear(unk360);
    unkC = 0.0f;
    unk10 = 0.0f;
    unk18 = 0.0f;
    fn_clear(unk1C);
    fn_clear(unk28);
    unk304 = 0;
    for (unsigned int i = 0; i < 60; i++) {
        fn_clear(unk34[i]);
    }
    unk308 = true;
    unk8 = false;
    unk9 = false;
    unkA = false;
    unk14 = false;
    unk394 = 0.0f;
    unk32C = -1;
    unk30C.x = unk30C.y = unk30C.z = 0.0f;
    unk344 = false;
    unk348.unk0 = 0;
    unk370 = 0.0f;
    unk374 = 0.0f;
    fn_clear(unk378);
    unk354 = 0.0f;
}

// 0x801ABA14
// Gives it its catcher's object
void Struct_801AB790::fn_801ABA14(const Struct_80026CAC* owner) {
    unk390 = *owner;
    fn_801AF080();
}

// 0x801ABA3C
// Steps it on by dt
void Struct_801AB790::fn_801ABA3C(float dt, bool active) {
    // NON-MATCHING: first draft
    if (fn_801B09DC() != 0 && fn_801B09DC()->unk610.fn_8019D1E8()) {
        fn_801AD3FC();
    }
    if (!unk308) {
        Struct_80031DC8* mover = fn_801B0988()->unk28;
        Struct_80007C74 pos = fn_801B1038();
        Struct_80031DC8_Pos last = mover->fn_vt78();
        Struct_80007C74 moved(pos.x - last.x, pos.y - 0.0f, pos.z - last.z);
        if (unk304 == 0) {
            unk1C = unk28;
            unk28.x = unk28.y = unk28.z = 0.0f;
        }
        unk304 = (unk304 + 1) % 60;
        unk1C -= unk34[unk304];
        unk1C += moved;
        unk28 += moved;
        unk34[unk304] = moved;
    }
    unk308 = false;
    unk14 = false;
    unk8 = false;
    unk9 = false;
    unkA = false;
    unkC += dt;
    unk10 += dt;
    if (!active) {
        fn_801B0988()->unk28->fn_vt54(0);
        fn_801B0A34(0);
    } else {
        if (fn_801B09DC()->unk5F0 == 1) {
            fn_801B0A34(2);
        }
        if (unk4 != 2) {
            fn_801AC350(dt);
        }
        switch (unk4) {
        case 0:
            fn_801AF880(dt);
            break;
        case 1:
            fn_801ADF8C(dt);
            break;
        case 2:
            fn_801ABDD8(dt);
            break;
        case 3:
            fn_801AD280(dt);
            break;
        }
        if (unk14) {
            Struct_80031DC8* mover = fn_801B0988()->unk28;
            if (mover != 0 && mover->fn_vt50() == 1) {
                mover->fn_vt54(2);
            }
        }
    }
    if (unk4 != 2) {
        fn_801B1AC0(dt);
        fn_801B148C(static_cast<Struct_800331EC*>(fn_801B0988()->unk28));
    }
}

// 0x801ABDD8
// Takes its catch to where it can sling it at the extractor
void Struct_801AB790::fn_801ABDD8(float dt) {
    // NON-MATCHING: first draft
    Struct_80031DC8* mover = fn_801B0988()->unk28;
    bool aimed = false;
    Struct_80007C74 dir(fn_801B0988()->unk6C->unk10.unk20);
    dir.y = 0.0f;
    fn_normalize(dir);
    Struct_80007C74 aim(0.0f, 0.0f, 0.0f);
    Struct_80007C74 d = dir;
    bool inTime = fn_801ACE58(&d, &aim, 0.0f);
    aim.x += unk354;
    Struct_80007C74 to = aim - fn_801B1038();
    to.y = 0.0f;
    fn_normalize(to);
    bool onTarget = false;
    if (fabsf(fn_8019BAF8(&dir, &to)) <= 0.1f) {
        onTarget = true;
    } else {
        bool none = unk378.x == 0.0f && unk378.y == 0.0f && unk378.z == 0.0f;
        if (!none) {
            float a = fn_8019BAF8(&dir, &unk378);
            float b = fn_8019BAF8(&unk378, &to);
            if (fabsf(a) <= 0.1f && fabsf(b) <= 0.1f) {
                onTarget = true;
            }
        }
    }
    if (inTime) {
        unk378 = to;
    } else {
        unk378.x = unk378.y = unk378.z = 0.0f;
    }
    if (onTarget && inTime) {
        aimed = true;
    } else {
        mover->fn_vt54(2);
        mover->fn_vt64(0x400);
        fn_801AF300(&aim, 3, false);
    }
    float max = fn_801B09DC()->unk6C8;
    if (fn_801B09DC()->unk5F4 > max && unkC >= 1.0f && aimed) {
        fn_801B0A34(0);
        fn_801B0988()->unk28->fn_vt54(0);
    } else {
        unk9 = true;
        fn_stopIfStuck();
    }
}

// 0x801AC350
// Looks out for jellyfish and whirlpools to get away from
void Struct_801AB790::fn_801AC350(float dt) {
    // NON-MATCHING: first draft
    if (!fn_801B11DC(0, 0.5f, 3.4028235e38f, 0.2f)) {
        return;
    }
    Struct_80007C74 pos = fn_posOf(fn_801B0988());
    Struct_80007C74 jellies(0.0f, 0.0f, 0.0f);
    Struct_80007C74 close(0.0f, 0.0f, 0.0f);
    int count = 0;
    Struct_80021F3C* manager = fn_8017BFB4(fn_801B0988())->fn_801895F8();
    Struct_8018507C* jm = fn_8017BBA0(manager);
    Struct_80021F3C* nearest = 0;
    for (unsigned int i = 0; i < jm->unk54.unk4; i++) {
        Struct_80021F3C* j = fn_object(jm->unk54.unk0[i]);
        if (j != 0 && fn_8017BA3C(j)->fn_80183BFC(fn_801B0988())) {
            Struct_80007C74 jp = fn_posOf(j);
            float r = 1.1f * fn_8017BA3C(j)->unk14C;
            Struct_80007C74 d = pos - jp;
            float dist = sqrtf(d.x * d.x + d.z * d.z);
            if (dist < 2.0f * r) {
                jellies += d;
                if (dist < r) {
                    close += d;
                    count++;
                    nearest = j;
                }
            }
        }
    }
    Struct_8018507C* zones = fn_8017BBA0(manager);
    float margin = 2.0f;
    if (unk318 == 2) {
        margin += 1.5f;
    }
    for (Struct_8018507C_Node* n = zones->unk28.unk0; n != 0; n = fn_next(n)) {
        Struct_80021F3C* z = fn_object(n->unk0);
        Struct_80021F3C* me = fn_801B0988();
        float r = fn_whirlpool(z)->fn_80191B78(me);
        Struct_80007C74 d = pos - fn_posOf(z);
        if (sqrtf(d.x * d.x + d.z * d.z) < r + margin) {
            close += d;
            count++;
        }
    }
    bool dodged = false;
    if (fn_801B1120() && count == 1 && nearest != 0 && fn_netRoom(fn_801B09DC()) != 0) {
        float zap = fn_8017BA3C(nearest)->fn_801808C0();
        Struct_80007C74 at(fn_801B0988()->unk6C->unk10.unk20);
        if (zap >= 0.5f && at.x * close.x + at.y * close.y + at.z * close.z < 0.0f) {
            dodged = true;
            if (!(unk36C == nearest->unk58)) {
                fn_801B041C(nearest);
                return;
            }
        }
    }
    if (count > 0 && !dodged) {
        Struct_80007C74 away = close * (1.0f / count);
        if (fn_isZero(away)) {
            away.z = 1.0f;
        }
        fn_normalize(away);
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_801B0988()->unk28);
        mover->fn_vt54(3);
        mover->fn_vt64(0x400);
        fn_normalize(away);
        Struct_80007C74 to = fn_801B1038() + away;
        fn_801AF300(&to, 2, true);
        unk35C = unk10;
        unk360 = away;
        fn_normalize(unk360);
    } else if (count == 0) {
        if (!fn_isZero(jellies)) {
            Struct_800331EC* mover =
                static_cast<Struct_800331EC*>(fn_801B0988()->unk28);
            Struct_80007C74 to;
            if (mover->fn_vt70(1)) {
                to = *mover->fn_vt80();
            } else {
                to = *mover->fn_vt80() - fn_801B1038();
            }
            if (to.x * jellies.x + to.z * jellies.z + 0.0f <= 0.0f) {
                unk14 = true;
            }
        } else if (unk318 == 2) {
            fn_801AD3FC();
        }
    }
}

// 0x801ACE58
// Where to aim for dir, and whether it can be done in time
bool Struct_801AB790::fn_801ACE58(Struct_80007C74* dir, Struct_80007C74* aim, float time) {
    // NON-MATCHING: first draft
    fn_normalize(dir);
    Struct_80187194* part = fn_801B09DC();
    float t = 0.0f;
    Struct_80021F3C* extractor = fn_801B09DC()->fn_8018AFB8();
    if (dir->z < -0.02f) {
        Struct_80021F3C* o = fn_801B0988();
        float d = extractor->unk6C->unk10.unk30.z - o->unk6C->unk10.unk30.z;
        if (d < 0.0f) {
            unsigned int n = part->unk5E0.unk4;
            t = fabsf(d / (dir->z * part->fn_80189704(n != 0 ? n - 1 : 0)));
        }
    }
    *aim = static_cast<Struct_8017C9BC*>(fn_8018C87C(extractor))->fn_8017CCAC(t, true);
    bool ok = false;
    if (aim->x >= part->unk6E4 && aim->x <= part->unk6E8 - time) {
        ok = true;
    }
    return ok;
}

// 0x801AD0EC
// The point dist in front of the extractor
Struct_80007C74 Struct_801AB790::fn_801AD0EC(float dist) {
    Struct_8018C3A0* extractor = static_cast<Struct_8018C3A0*>(fn_801B09DC()->fn_8018AFB8());
    Struct_80007C74 pos = fn_posOf(extractor);
    if (dist != 0.0f) {
        Struct_80007C74 dir = extractor->unk94;
        fn_normalize(dir);
        pos = pos + dir * dist;
    }
    pos.y = 0.0f;
    return pos;
}

// 0x801AD280
// Takes its catch to the extractor
void Struct_801AB790::fn_801AD280(float dt) {
    Struct_80031DC8* mover = fn_801B0988()->unk28;
    if (!fn_801B09DC()->fn_80188AF4()) {
        fn_801B0A34(0);
        return;
    }
    bool ready = fn_801AE67C();
    if (unkC >= 8.0f) {
        ready = true;
    }
    if (ready) {
        unk9 = true;
        fn_stopIfStuck();
    } else {
        unk374 -= dt;
        if (!(unk374 > 0.0f)) {
            unk374 = 0.35f;
            Struct_80007C74 p = fn_801AD0EC(unk398);
            fn_801AD5B0(&p, 3, false, dt, 0.0f);
            mover->fn_vt68(2);
        }
    }
}

// 0x801AD3FC
// Stops moving
void Struct_801AB790::fn_801AD3FC() {
    if (unk318 != 0) {
        Struct_80031DC8* mover = fn_801B0988()->unk28;
        unk318 = 0;
        mover->fn_vt54(0);
        unk18 = 0.0f;
        fn_801B1F1C();
    }
}

// 0x801AD464
// Whether it can go straight to p
bool Struct_801AB790::fn_801AD464(const Struct_80007C74* p, bool checkZones, float radius) {
    // NON-MATCHING: first draft
    if (fn_801B0988()->unk50->unk58 == 0) {
        return false;
    }
    if (fn_801B09DC() != 0 && fn_801B09DC()->fn_801895F8() != 0 &&
        fn_8017BBA0(fn_801B09DC()->fn_801895F8()) != 0) {
        Struct_80007C74 pos = fn_posOf(fn_801B0988());
        Struct_80007C74 from(pos.x, pos.y + lbl_804E9318, pos.z);
        bool hit = false;
        fn_8017BBA0(fn_801B09DC()->fn_801895F8())
            ->fn_80185B14(radius, fn_801B09DC(), from, *p, checkZones, &hit);
        return !hit;
    }
    return false;
}

// 0x801AD5B0
// Goes towards p, stopping stop short of it
void Struct_801AB790::fn_801AD5B0(const Struct_80007C74* target, int mode, bool always, float dt,
                                  float stop) {
    // NON-MATCHING: first draft
    Struct_80031DC8* mover = fn_801B0988()->unk28;
    if (fn_801B0988()->unk50->unk58 != 0) {
        float y = fn_801B0988()->unk6C->unk10.unk30.y + lbl_804E9318;
        Struct_80007C74 p = *target;
        p.y = y;
        Struct_80007C74 me = fn_posOf(fn_801B0988());
        if (stop != 0.0f) {
            Struct_80007C74 d = *target - me;
            if (always || fn_length(d) >= stop) {
                d = fn_normalized(d);
                p -= d * stop;
            }
        }
        if (unk318 != 0 && !fn_801AF154(&p, mode)) {
            if (fn_length(unk1C) < 0.5f || mover->fn_vt50() == 0) {
                if (unk18 > 1.0f) {
                    mover->fn_vt54(0);
                    return;
                }
                unk18 += dt;
            }
        }
        if (!(sqrtf((me - p).fn_lengthSq()) < 0.4f)) {
            mover->fn_vt54(1);
            mover->fn_vt64(0x400);
            if (fn_801B09DC() != 0 && fn_801B09DC()->fn_801895F8() != 0 && mode != 3) {
                Struct_8018507C* jm = fn_8017BBA0(fn_801B09DC()->fn_801895F8());
                if (jm != 0 && jm->fn_801858DC(&p, fn_801B09DC())) {
                    Struct_80007C74 old = p;
                    Struct_80007C74 dir = old;
                    dir -= me;
                    p = jm->fn_80185B14(0.05f, fn_801B09DC(), me, old, true, 0);
                    fn_normalize(dir);
                    p -= dir * 0.3f;
                    if (fn_dot(p - me, old - me) < 0.0f) {
                        return;
                    }
                }
            }
            if (!(sqrtf((me - p).fn_lengthSq()) < 0.4f)) {
                fn_801AF300(&p, mode, true);
            }
        }
    }
}

// 0x801ADF8C
// Goes after the jellyfish it has picked
void Struct_801AB790::fn_801ADF8C(float dt) {
    // NON-MATCHING: first draft
    if (unk318 == 2) {
        unk36C.unk0 = 0;
        return;
    }
    Struct_80021F3C* found = 0;
    unk370 += dt;
    if (unk36C.unk0 == 0 || (unk370 >= 0.4f && fn_801B1120())) {
        unk370 = 0.0f;
        found = fn_801B035C();
    }
    if (found != 0 && !(found->unk58 == unk36C)) {
        fn_801B041C(found);
    } else if (!fn_801B0840(&unk36C, this)) {
        fn_801B0A34(0);
        return;
    }
    unk374 -= dt;
    if (!(unk374 > 0.0f)) {
        unk374 = 0.35f;
        Struct_80021F3C* me = fn_801B0988();
        Struct_80187194* part = fn_801B09DC();
        Struct_80021F3C* jelly = fn_object(unk36C);
        Struct_80031DC8* mover = me->unk28;
        if (jelly != 0) {
            if (fn_801AF6C4(jelly) && fn_801AE67C()) {
                fn_801B0A34(0);
                return;
            }
            Struct_80007C74 jp;
            if (fn_8017BA3C(jelly)->fn_801830EC()) {
                jp = fn_80184E34(0.1f, jelly, static_cast<Struct_800DC534*>(jelly->unk28));
            } else {
                jp = fn_posOf(jelly);
            }
            Struct_80007C74 mp = fn_posOf(me);
            float dist = fn_flatDistance(mp, jp);
            float spread = unk39C * (1.0f - fn_801B1148());
            Struct_80007C74 target = fn_801B1FE4(&jp, &mp, spread, 1.0f);
            if (dist >= 0.3f) {
                float stop = 0.0f;
                if (!fn_8017BA3C(jelly)->fn_801830EC()) {
                    stop = 0.5f * static_cast<Struct_8017BBC0*>(part->fn_801895F0())->unkA8;
                }
                fn_801AD5B0(&target, 1, false, dt, stop);
            } else if (mover->fn_vt50() == 0) {
                mover->fn_vt54(2);
                mover->fn_vt64(0x400);
                fn_801AF300(&target, 1, false);
            }
            bool clear = true;
            if (fn_801B1120()) {
                clear = fn_801AD464(&jp, false, 0.15f);
            }
            float pole = sqrtf(part->fn_801896C0());
            float range = part->fn_8018958C(true);
            float reach = static_cast<Struct_8017BBC0*>(part->fn_801895F0())->unkA8;
            if (clear || dist <= reach) {
                float width = pole + fn_randRange(-spread, spread);
                Struct_80007C74 q(jp.x, 0.0f, jp.z);
                if (fn_801B0C3C(&q, range, width)) {
                    unk8 = true;
                }
            }
        }
    }
}

// 0x801AE67C
// Whether nothing is in the way of slinging
bool Struct_801AB790::fn_801AE67C() {
    // NON-MATCHING: first draft
    Struct_80021F3C* manager = fn_801B09DC()->fn_801895F8();
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(manager->unk50);
    if (fn_8017BFB4(fn_801B0988())->fn_8018AFB8() == 0) {
        return true;
    }
    Struct_80007C74 p = fn_801AD0EC(0.0f);
    Struct_80007C74 me = fn_801B1038();
    Struct_80007C74 d = p - me;
    d.y = 0.0f;
    if (fn_length(d) < 2.0f) {
        return true;
    }
    if (fn_801B10F8()) {
        return !(rand() % 2);
    }
    for (Struct_8018507C_Node* n = fn_8017BBA0(manager)->unk28.unk0; n != 0; n = fn_next(n)) {
        Struct_80021F3C* z = fn_object(n->unk0);
        if (z != 0) {
            float r = fn_whirlpool(z)->fn_80191B70();
            Struct_80007C74 zp = fn_posOf(z);
            zp.y = 0.0f;
            if (fn_8019B82C(&me, &d, &zp, fn_length(d), 0.2f + r)) {
                return false;
            }
        }
    }
    for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
        Struct_80026CAC h = world->unk18C.unk0[i];
        if (h.unk0 != 0) {
            Struct_80021F3C* c = fn_object(h);
            if (c != 0 && !(c->unk58 == unk390)) {
                Struct_80021F3C* e = fn_8017BFB4(c)->fn_8018AFB8();
                if (e != 0) {
                    Struct_80007C74 ep = fn_posOf(e);
                    ep.y = 0.0f;
                    float r = static_cast<Struct_8017C9BC*>(fn_8018C87C(e))->fn_8017E1A4();
                    if (fn_8019B82C(&me, &d, &ep, fn_length(d), 0.2f + r)) {
                        return false;
                    }
                }
            }
        }
    }
    Struct_80187194* part = fn_801B09DC();
    if (part->fn_80188AF4()) {
        Struct_80021F3C* j = fn_object(part->unk5E0.unk0[0]);
        Struct_800146B8* collision = fn_801B0988()->unk50->unk58;
        if (j != 0 && fn_8017BA3C(j) != 0 && collision != 0) {
            Struct_80007C74 from = me;
            Struct_80007C74 to = p;
            from.y = part->fn_8018AF2C().y;
            to.y = fn_8017BA3C(j)->fn_80182E70();
            float r = fn_8019B5D4(j);
            if (collision->fn_80014B50(r, &from, 0x100, (unsigned int)j->unk60[0])) {
                return false;
            }
            Struct_8000A870 hit;
            if (collision->fn_80015144(r, &from, &to, &hit, 0x100, (unsigned int)j->unk60[0])) {
                return false;
            }
        }
    }
    Struct_80007C74 dir(fn_801B0988()->unk6C->unk10.unk20);
    dir.y = 0.0f;
    fn_normalize(dir);
    Struct_80007C74 aim;
    return fn_801ACE58(&dir, &aim, 1.0f);
}

// 0x801AF080
// Reads its values from the catcher's script
void Struct_801AB790::fn_801AF080() {
    unk398 = static_cast<Struct_8004729C*>(fn_801B0988()->unk24)
                 ->fn_8004766C("m_extractorReturnOffset", lbl_804E5C98);
    unk39C = static_cast<Struct_8004729C*>(fn_801B0988()->unk24)
                 ->fn_8004766C("m_maxSwipeTargetingError", lbl_804E5C9C);
    unk3A0 = static_cast<Struct_8004729C*>(fn_801B0988()->unk24)
                 ->fn_8004766C("m_slingReturnPlayerAngle", lbl_804E5CA0);
    unk3A4 = static_cast<Struct_8004729C*>(fn_801B0988()->unk24)
                 ->fn_8004766C("m_maxReturnTargetingError", lbl_804E5CA4);
    unk3A8 = static_cast<Struct_8004729C*>(fn_801B0988()->unk24)
                 ->fn_8004766C("m_minJellyfishPursueTime", lbl_804E5CA8);
}

// 0x801AF154
// Whether going to p in the given way would change where it's going
bool Struct_801AB790::fn_801AF154(const Struct_80007C74* p, int mode) {
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_801B0988()->unk28);
    if (mover != 0) {
        return sqrtf((*mover->fn_vt80() - *p).fn_lengthSq()) > 0.1f || mode != unk318;
    }
    return true;
}

// 0x801AF300
// Starts going to p, along a path if findPath
void Struct_801AB790::fn_801AF300(const Struct_80007C74* p, int mode, bool findPath) {
    // NON-MATCHING: first draft
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_801B0988()->unk28);
    if (fn_801AF154(p, mode)) {
        unk18 = 0.0f;
    }
    unk30C = *p;
    unk318 = mode;
    if (findPath) {
        Struct_80007C74 at(unk30C.x, lbl_804E9318, unk30C.z);
        if (fn_801AD464(&at, true, 0.05f)) {
            unk31C.fn_resize(0);
            unk31C.fn_80009A94(unk30C);
            unk32C = 0;
        } else {
            fn_801B1354(&unk30C);
        }
    } else {
        mover->fn_vt8C(&unk30C);
        fn_801B1F1C();
    }
}

// 0x801AF6C4
// Whether it should take its catch to the extractor rather than catch o
bool Struct_801AB790::fn_801AF6C4(Struct_80021F3C* o) {
    if (unk318 == 2) {
        return false;
    }
    if (fn_netRoom(fn_801B09DC()) == 0) {
        return true;
    }
    bool isNear = o != 0;
    if (isNear) {
        isNear = fn_flatDistance(o->unk6C->unk10.unk30, fn_801B0988()->unk6C->unk10.unk30) < 2.5f;
    }
    if (fn_801B09DC()->unk5E0.unk4 >= 1 && !isNear) {
        return true;
    }
    return false;
}

// 0x801AF880
// Looks for something to do
void Struct_801AB790::fn_801AF880(float dt) {
    fn_801B0988();
    Struct_80187194* part = fn_801B09DC();
    Struct_80021F3C* j = fn_801B035C();
    if (fn_801AF6C4(j) && fn_801AE67C()) {
        if (unk318 != 2) {
            if (part->unk630 == 3) {
                unk9 = true;
                fn_stopIfStuck();
            } else if (fn_801AE67C()) {
                unk9 = true;
                fn_stopIfStuck();
            } else {
                unk374 = 0.0f;
                fn_801B0A34(3);
            }
        }
    } else {
        if (j != 0) {
            fn_801B041C(j);
            return;
        }
        if (unk318 == 4) {
            unk374 -= dt;
            if (unk374 > 0.0f) {
                return;
            }
        }
        unk374 = 0.35f;
        Struct_80021F3C* c = fn_801AFD18();
        if (c != 0) {
            Struct_80007C74 p = fn_801AFDD4(c);
            fn_801AD5B0(&p, 4, false, dt, 0.0f);
            Struct_80031DC8* mover = fn_801B0988()->unk28;
            if (mover != 0) {
                mover->fn_vt68(2);
            }
        } else {
            fn_801AD3FC();
        }
    }
}

// 0x801AFD18
// The catcher worth slinging at (0 if none)
Struct_80021F3C* Struct_801AB790::fn_801AFD18() {
    // NON-MATCHING: first draft
    return fn_object(fn_findBest<Struct_80021F3C*>(
        static_cast<Struct_800CB2A0*>(fn_801B0988()->unk50)->fn_players(), fn_801B0988(),
        fn_801B04B0, fn_801B2214, fn_801B0648, this, 0));
}

// 0x801AFDD4
// Where to sling from to hit o
Struct_80007C74 Struct_801AB790::fn_801AFDD4(Struct_80021F3C* o) {
    return fn_801AFE20(fn_801B0988(), o);
}

// 0x801AFE20
// Where to sling from to hit other
Struct_80007C74 fn_801AFE20(Struct_80021F3C* me, Struct_80021F3C* other) {
    // NON-MATCHING: first draft
    if (other == 0 || me == 0) {
        return lbl_804C0F60;
    }
    if (fn_8017BFB4(other)->fn_80188AF4()) {
        fn_8017BFB4(me)->fn_80188AF4();
    }
    Struct_80007C74 at = fn_posOf(me);
    Struct_80007C74 from = fn_posOf(other);
    Struct_80007C74 extractor = fn_8017BFB4(other)->fn_8018AEB8();
    float dx = extractor.x - from.x;
    float dz = extractor.z - from.z;
    Struct_80007C74 side(-dz, 0.0f, dx);
    fn_normalize(side);
    float t;
    float u;
    if (fn_8018CA60(t, u, from.x, from.z, dx, dz, at.x, at.z, side.x, side.z) != 2 && t >= 0.0f &&
        t <= 1.0f) {
        Struct_80007C74 dir(dx, 0.0f, dz);
        float len = fn_length(dir);
        float d;
        if (len > 4.0f) {
            fn_normalize(dir);
            d = fn_clamp(t * len, 2.0f, len - 2.0f);
        } else {
            d = 0.5f;
        }
        return from + dir * d;
    }
    Struct_80007C74 dir(dx, 0.0f, dz);
    return from + dir * 0.5f;
}

// 0x801B035C
// The nearest jellyfish worth catching (0 if none)
Struct_80021F3C* Struct_801AB790::fn_801B035C() {
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(fn_801B0988()->unk50);
    Struct_80007C74 pos = fn_posOf(fn_801B0988());
    return fn_object(fn_801B222C(world->unk19C, &pos, fn_801B0840, this));
}

// 0x801B041C
// Starts going after o
void Struct_801AB790::fn_801B041C(Struct_80021F3C* o) {
    if (o != 0) {
        fn_801B0A34(1);
        unk36C = o->unk58;
        unk374 = 0.0f;
        fn_801AD3FC();
    }
}

// 0x801B04B0
// How far o is from where it would sling from to hit h's object
float fn_801B04B0(const Struct_80026CAC* h, Struct_80021F3C* me) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object(*h);
    if (o == 0) {
        return 3.4028235e38f;
    }
    Struct_80007C74 pos = fn_posOf(me);
    Struct_80007C74 p = fn_801AFE20(me, o);
    return fn_flatDistance(pos, p);
}

// 0x801B0648
// Whether h's object is another catcher worth slinging at
bool fn_801B0648(const Struct_80026CAC* h, void* arg) {
    Struct_801AB790* bot = static_cast<Struct_801AB790*>(arg);
    Struct_80021F3C* o = fn_object(*h);
    if (o != 0) {
        if (fn_8017BFB4(o)->fn_80188AF4() && bot != 0 && !(o->unk58 == bot->unk390)) {
            Struct_80007C74 pos = fn_posOf(o);
            Struct_80007C74 extractor = fn_8017BFB4(o)->fn_8018AEB8();
            if (fn_flatDistance(pos, extractor) >= 2.0f) {
                return true;
            }
        }
    }
    return false;
}

// 0x801B0840
// Whether h's object is a jellyfish worth catching
bool fn_801B0840(const Struct_80026CAC* h, void* arg) {
    // NON-MATCHING: first draft
    Struct_801AB790* bot = static_cast<Struct_801AB790*>(arg);
    Struct_80021F3C* o = fn_object(*h);
    if (o != 0) {
        Struct_8017F308* j = fn_8017BA3C(o);
        if (j->unk88.fn_8019D1E8() && bot != 0 && bot->fn_801B1120()) {
            return false;
        }
        if (!j->fn_8017F5C4(bot->unk394)) {
            return false;
        }
        if (!j->fn_801800A0()) {
            return false;
        }
        if (j->unk54 == 2 && bot != 0 && bot->fn_801B0988() != 0) {
            Struct_80026CAC target = j->unkB4;
            if (bot->fn_801B0988()->unk58 == target) {
                return false;
            }
        }
        return j->fn_80182AD4();
    }
    return false;
}

// 0x801B0988
// The catcher's object
Struct_80021F3C* Struct_801AB790::fn_801B0988() const {
    return fn_object(unk390);
}

// 0x801B09DC
// The catcher's part
Struct_80187194* Struct_801AB790::fn_801B09DC() const {
    return static_cast<Struct_80187194*>(fn_object(unk390)->unk34);
}

// 0x801B0A34
// Changes what it's doing
void Struct_801AB790::fn_801B0A34(int state) {
    // NON-MATCHING: first draft
    if (unk4 != state) {
        Struct_800331EC* mover =
            static_cast<Struct_800331EC*>(fn_801B0988()->unk28);
        int& current = unk4;
        int old = current;
        current = state;
        unkC = 0.0f;
        switch (old) {
        case 0:
            break;
        case 1:
            unk36C.unk0 = 0;
            break;
        }
        switch (state) {
        case 1:
            break;
        case 2: {
            mover->fn_vt54(2);
            mover->fn_vt64(0x400);
            float error = fn_801B0BC4();
            unk354 = fn_randRange(-error, error);
            fn_801AD0EC(0.0f);
            const Struct_80007C74& p = fn_801AD0EC(0.0f);
            fn_801AF300(&p, 3, false);
            fn_clear(unk378);
            break;
        }
        case 3:
            break;
        }
    }
}

// 0x801B0BC4
// How far off its aim can be
float Struct_801AB790::fn_801B0BC4() {
    float error = unk3A4;
    return error * (1.0f - fn_801B1148());
}

// 0x801B0C04
// Switches it on
void Struct_801AB790::fn_801B0C04() {
    fn_801B0A34(0);
    unk394 = unk3A8;
}

// 0x801B0C3C
// Whether p is in reach of the pole
bool Struct_801AB790::fn_801B0C3C(Struct_80007C74* p, float range, float width) {
    // NON-MATCHING: first draft
    if (fn_801B0988() != 0 && fn_801B0988()->unk34 != 0) {
        Struct_80007C74 dir(fn_801B0988()->unk6C->unk10.unk20);
        dir.y = 0.0f;
        p->y = 0.0f;
        Struct_80007C74 pos = fn_801B1038();
        Struct_80007C74 from = pos;
        float len = sqrtf((*p - pos).fn_lengthSq());
        if (len <= range + sqrtf(fn_801B09DC()->fn_801896C0())) {
            return true;
        }
        return fn_8019B82C(&from, &dir, p, range, width);
    }
    return false;
}

// 0x801B1038
// Where its catcher is, without the height
Struct_80007C74 Struct_801AB790::fn_801B1038() const {
    Struct_80007C74 pos(0.0f, 0.0f, 0.0f);
    if (fn_object(unk390) != 0) {
        pos = fn_posOf(fn_object(unk390));
        pos.y = 0.0f;
    }
    return pos;
}

// 0x801B10F8
// A random yes or no by how clever it is
bool Struct_801AB790::fn_801B10F8() {
    return fn_8019B71C(fn_801B1148(), 0.0f);
}

// 0x801B1120
// A random yes or no, more often yes the cleverer it is
bool Struct_801AB790::fn_801B1120() {
    return fn_8019B74C(fn_801B1148(), 0.0f);
}

// 0x801B1148
// How clever it is, from 0 to 1
float Struct_801AB790::fn_801B1148() {
    return fn_clamp(fn_801B09DC()->fn_8018AAF0(), lbl_804E5CAC, lbl_804E5CB0);
}

// 0x801B11DC
// Whether the i'th switch is on, moving it on
bool Struct_801AB790::fn_801B11DC(int i, float period, float delay, float chance) {
    // NON-MATCHING: first draft
    int phase = fmodf(unk10, 2.0f * period) < period ? 0 : 1;
    if (unk384[i].unk4 != phase) {
        unk384[i].unk4 = phase;
        unk384[i].unk8 = fn_8019B770(true, fn_801B1148(), chance);
    }
    if (unk384[i].unk8) {
        unk384[i].unk0 = unk10;
    } else if (unk10 - unk384[i].unk0 > delay) {
        unk384[i].unk8 = true;
    }
    return unk384[i].unk8;
}

// 0x801B1354
// Asks for a path to goal
void Struct_801AB790::fn_801B1354(const Struct_80007C74* goal) {
    Struct_80062440* paths = fn_getObject(unk390)->unk50->unk5C;
    if (paths != 0 && !unk344) {
        Struct_80007C74 pos = fn_posOf(fn_getObject(unk390));
        unk330.unk8 = paths->fn_800626D4(&pos, 0, -1, true);
        unk330.unkC = paths->fn_800626D4(goal, 0, -1, true);
        paths->fn_80062FC4(&unk330, false);
        unk344 = true;
    }
}

// 0x801B1464
// Whether it's following a path or waiting for one
bool Struct_801AB790::fn_801B1464() {
    return unk32C >= 0 || unk344;
}

// 0x801B148C
// Follows its path
void Struct_801AB790::fn_801B148C(Struct_800331EC* mover) {
    // NON-MATCHING: first draft
    if (mover->fn_vt50() == 2 || unk4 == 2) {
        fn_801B1F1C();
        return;
    }
    if (unk344 && unk330.unk10 != 0) {
        bool following = false;
        Struct_80007C74 a;
        Struct_80007C74 b;
        if (unk32C >= 0 && unk32C + 1 < (int)unk31C.unk4) {
            following = true;
            a = unk31C[unk32C];
            b = unk31C[unk32C + 1];
        }
        unk31C.fn_resize(0);
        unk31C.fn_80009A94(unk30C);
        unk31C[0].y = 0.0f;
        Struct_80062440* paths = fn_getObject(unk390)->unk50->unk5C;
        if (paths != 0) {
            for (int i = unk330.unk10->unk4 - 1; i >= 0; i--) {
                unk31C.fn_80009A94(fn_posOf(paths->unk14[(unsigned short)unk330.unk10->unk0[i]]));
                unk31C[unk31C.unk4 - 1].y = 0.0f;
            }
            paths->fn_8006307C(&unk330);
            if (following && unk31C.unk4 >= 2) {
                if (fn_equal(a, unk31C[unk31C.unk4 - 2]) &&
                    fn_equal(b, unk31C[unk31C.unk4 - 1])) {
                    unk31C.fn_eraseOrdered(unk31C.unk4 - 1);
                }
            }
        }
        unk32C = unk31C.unk4 - 1;
        unk330.unk10 = 0;
        unk344 = false;
    }
    if (unk32C >= 0) {
        Struct_80007C74 pos = fn_posOf(fn_getObject(unk390));
        pos.y = 0.0f;
        if (unk32C > 1) {
            if (fn_dot(unk31C[unk32C] - pos, unk30C - pos) < 0.0f) {
                Struct_80007C74 p = unk31C[unk32C - 1];
                p.y = lbl_804E9318;
                if (fn_801AD464(&p, true, 0.05f)) {
                    unk32C--;
                }
            }
        }
        if (sqrtf((unk31C[unk32C] - pos).fn_lengthSq()) < 0.3f) {
            unk32C--;
        }
        if (unk32C >= 0) {
            mover->fn_vt8C(&unk31C[unk32C]);
            mover->fn_vt54(1);
        }
    } else {
        mover->fn_vt54(0);
    }
}

// 0x801B1AC0
// Gets away from a catcher it keeps bumping into
bool Struct_801AB790::fn_801B1AC0(float dt) {
    if (unk350 > 0.0f) {
        unk350 -= dt;
        return false;
    }
    Struct_80007C74 pos = fn_posOf(fn_getObject(unk390));
    if (unk348.unk0 == 0) {
        Struct_80021F3C* me = fn_getObject(unk390);
        Struct_80009DAC* mine = me->unk2C->unk14;
        if (mine != 0) {
            Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(me->unk50);
            int count = world->unk18C.unk4;
            for (int i = 0; i < count; i++) {
                Struct_80026CAC h = world->unk18C[i];
                if (h.unk0 == 0) {
                    continue;
                }
                Struct_80021F3C* o = fn_object(h);
                if (o != 0 && o != me && fn_8017BFB4(o) != 0) {
                    Struct_801AB790* bot = fn_8017BFB4(o)->unk6F8;
                    if (bot != 0 && bot->unk348 == me->unk58) {
                        continue;
                    }
                    Struct_80009DAC* theirs = o->unk2C->unk14;
                    for (Struct_8000A0B4* c = mine->fn_8000A0B4(); c != 0; c = c->unk2C) {
                        if (c->unk0.unk24 == theirs) {
                            unk348 = o->unk58;
                            break;
                        }
                    }
                }
            }
        }
    }
    Struct_80021F3C* other = fn_object(unk348);
    if (other != 0) {
        unk34C += dt;
        if (unk34C >= 1.2f) {
            unk34C = 0.0f;
            unk350 = 2.4f;
            return false;
        }
        Struct_80007C74 op = fn_posOf(other);
        if (sqrtf((op - pos).fn_lengthSq()) > 1.5f) {
            unk348.unk0 = 0;
        } else {
            Struct_80007C74 away = pos + pos - op;
            unk31C.fn_resize(0);
            unk31C.fn_80009A94(away);
            unk32C = 0;
        }
        return true;
    }
    fn_800FCFA0(&unk34C, 0.0f, dt);
    return false;
}

// 0x801B1F1C
// Forgets its path
void Struct_801AB790::fn_801B1F1C() {
    Struct_80062440* paths = fn_getObject(unk390)->unk50->unk5C;
    if (unk344 && paths != 0) {
        if (unk330.unk10 != 0) {
            paths->fn_8006307C(&unk330);
        } else {
            paths->fn_8006304C(&unk330);
        }
        unk344 = false;
    }
    unk31C.fn_resize(0);
    unk32C = -1;
}

// 0x801B1FE4
// p, or a point beside it at random
Struct_80007C74 fn_801B1FE4(const Struct_80007C74* p, const Struct_80007C74* from, float spread,
                            float unused) {
    // NON-MATCHING: first draft
    if (spread >= 0.000001f) {
        float dx = p->x - from->x;
        float dz = p->z - from->z;
        Struct_80007C74 side(-dz, 0.0f, dx);
        fn_normalize(side);
        float t = fn_randRange(-spread, spread);
        return *p + side * t;
    }
    return *p;
}

// 0x801B2214
// Whether a is the smaller
bool fn_801B2214(const float* a, const float* b) {
    return *a < *b;
}

// 0x801B222C
// The object nearest pos that passes the filter
Struct_80026CAC fn_801B222C(const Struct_80009A94<Struct_80026CAC>& list,
                            const Struct_80007C74* pos,
                            bool (*filter)(const Struct_80026CAC*, void*), void* arg) {
    return fn_findBest<const Struct_80007C74*>(list, pos, fn_8019B4F0, fn_801B2214, filter, arg, 0);
}

// 0x801B2278
// The object with the best score that passes the filter (the copy for objects is at 0x801B2380)
template <class K>
Struct_80026CAC fn_findBest(const Struct_80009A94<Struct_80026CAC>& list, K key,
                            float (*score)(const Struct_80026CAC*, K),
                            bool (*better)(const float*, const float*),
                            bool (*filter)(const Struct_80026CAC*, void*), void* arg,
                            float* best) {
    Struct_80026CAC found;
    float foundScore;
    for (unsigned int i = 0; i < list.unk4; i++) {
        Struct_80026CAC h = list[i];
        if (filter == 0 || filter(&h, arg)) {
            float s = score(&h, key);
            if (found.unk0 == 0 || better(&s, &foundScore)) {
                found = h;
                foundScore = s;
            }
        }
    }
    if (found.unk0 != 0 && best != 0) {
        *best = foundScore;
    }
    return found;
}
