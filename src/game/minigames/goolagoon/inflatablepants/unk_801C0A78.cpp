// Inflatable Pants: The player's part: the pumping and the air let out that floats and steers the
// character, its movement and bumping into things, dying off screen and its script functions. The
// file name and the names in it are made up.
// NON-MATCHING: 30 functions
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801C0A78.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801B88D0.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801B8A2C.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/util/unk_801B81FC.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801BCAB8.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/system/unk_800DA9D0.h"
#include "engine/animation/unk_8001BE4C.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/sound/unk_80047788.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_8009D3A8.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/physics/unk_8001EBCC.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"

// NON-MATCHING: first draft
inline Struct_80007C74::Struct_80007C74() {}

extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
int stricmp(const char* a, const char* b);
}

extern gmType GM_VECTOR3;
extern Struct_8006FB30* lbl_804E675C;
extern gmFunctionEntry lbl_8039E158[];
extern const char* lbl_804E5CF8;

int fn_801CCAC8(gmThread* a_thread);
int fn_801CCBBC(gmThread* a_thread);
int fn_801CCCE4(gmThread* a_thread);
int fn_801CCEB8(gmThread* a_thread);
int fn_801CD038(gmThread* a_thread);
int fn_801CD124(gmThread* a_thread);
int fn_801CD2F0(gmThread* a_thread);
int fn_801CD398(gmThread* a_thread);
// Registers the script functions
void fn_801CD4B8(gmMachine* a_machine);

#pragma explicit_zero_data on
int lbl_804E5D58 = 0;
#pragma explicit_zero_data off

// The script calls below are inline, but too big to be expanded: they come out after everything
// else, once each (fn_800DA790's copy is kept in unk_800D5EF0.cpp)

// 0x801CD510
// Calls o's script function name with a flag
inline void fn_801CD510(const Struct_80021F3C* o, const char* name, const bool& b) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(b ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x801CD788
// Calls o's script function name with another object, a vector and a number
inline void fn_801CD788(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other,
                        const Struct_80007C74& v, const float& f) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::AddParamUser(
            gmVector3_Create(gmCallScript::Thread()->GetMachine(), &v.x));
        gmCallScript::AddParamFloat(f);
        gmCallScript::End();
    }
}

// 0x801CDAB4
// Calls o's script function name with another object
inline void fn_801CDAB4(const Struct_80021F3C* o, const char* name, Struct_80021F3C* other) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::End();
    }
}

// The player's part of the script thread's object (0 if it isn't a player)
static inline Struct_801C0A78* fn_playerOf(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x61u) {
        return 0;
    }
    return static_cast<Struct_801C0A78*>(o->unk34);
}

// Makes v zero
static inline void fn_clear(Struct_80007C74& v) {
    // NON-MATCHING: first draft
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
}

// Makes v a unit vector (or zero)
static inline void fn_normalize(Struct_80007C74& v) {
    // NON-MATCHING: first draft
    float len = fn_length(v);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// The same, for a vector passed by value
static inline Struct_80007C74 fn_normalized(Struct_80007C74 v) {
    fn_normalize(v);
    return v;
}

// o's collision object (0 if none)
static inline Struct_80009DAC* fn_collidableOf(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    return o->unk2C != 0 ? o->unk2C->unk14 : 0;
}

// The object collision object c belongs to (0 if none)
static inline Struct_80021F3C* fn_ownerOf(const Struct_80009DAC* c) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = 0;
    if (c->unkC != 0) {
        o = c->unkC->unk4;
    }
    return o;
}

// o's movement part
static inline Struct_800331EC* fn_moverOf(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    return static_cast<Struct_800331EC*>(o->unk28);
}

// Puts o's frame at m
static inline void fn_setFrame(Struct_80021F3C* o, Struct_80031DC8_Matrix* m) {
    // NON-MATCHING: first draft
    m->unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// A matrix's row as one of the game's vectors
static inline Struct_80007C74& fn_vec(RwV3d& v) {
    // NON-MATCHING: first draft
    return reinterpret_cast<Struct_80007C74&>(v);
}

// The pad's button that stands for button i (the pad may remap them)
static inline unsigned char fn_button(const Struct_80029550* pad, int i) {
    // NON-MATCHING: first draft
    return pad->unkC != 0 ? pad->unkC[i] : i;
}

// Whether button i is held, and whether it has just been pressed
static inline bool fn_held(const Struct_80029550* pad, int i) {
    // NON-MATCHING: first draft
    int button = pad->unkC != 0 ? pad->unkC[i] : i;
    return (pad->unk18 & (1 << button)) != 0;
}
static inline bool fn_pressed(const Struct_80029550* pad, int i) {
    // NON-MATCHING: first draft
    int mask = 1 << fn_button(pad, i);
    return (pad->unk18 & mask) != 0 && (pad->unk14 & mask) == 0;
}

// Whether v is zero
static inline bool fn_isZero(float v) {
    // NON-MATCHING: first draft
    return 0.0f == v;
}

// How long animation a lasts (0 if there's none)
static inline float fn_lengthOf(const Struct_8001BDBC* a) {
    // NON-MATCHING: first draft
    return a != 0 ? a->unk8 : 0.0f;
}

// 0x801C0A78
Struct_801C0A78::Struct_801C0A78()
    : unk7E8(Struct_80007C74(1.0f, 0.0f, 0.0f), 0.2f, 6.2831855f),
      unk800(Struct_80007C74(0.0f, 1.0f, 0.0f), 0.1f, 6.2831855f),
      unk818(Struct_80007C74(0.0f, 0.0f, 1.0f), 0.2f, 6.2831855f) {
    // NON-MATCHING: first draft
    unk684 = 15.0f;
    unk898 = false;
    unk60C = 0;
    fn_801C13B0();
    unk640 = 0.0f;
    unk880 = 0;
    unk884 = 0.0f;
    unk88C = 0.0f;
    unk89B = false;
    memset(&unk6D0, 0, sizeof(unk6D0));
    unk66C = false;
    unk85A = false;
    unk85C = 0;
    unk64C = 0.0f;
    unk644 = 0.0f;
    unk648 = false;
    unk670 = 0;
    unk658 = false;
    unk650 = true;
    unk654 = 0.0f;
    unk659 = true;
    unk674 = 0.0f;
    unk678 = 0.0f;
    unk688 = false;
    unk689 = false;
    unk6B2 = false;
    unk6B3 = false;
    unk6B0 = false;
    unk6B1 = false;
    fn_clear(unk694);
    unk6A0 = unk6A4 = 0.0f;
    unk6A8 = unk6AC = 0;
    unk860 = true;
    fn_clear(unk784);
    unk864 = 0.0f;
    fn_clear(unk868);
    unk830 = 0;
    fn_clear(unk6B4);
    fn_clear(unk83C);
    unk888 = false;
    unk890 = false;
    unk894 = 1.0f;
    unk899 = false;
    unk89A = false;
    unk89C = 0;
    unk8A0 = 0.0f;
    unk8A4 = 0.0f;
    unk8A8 = 0.0f;
    unk6C0 = 0;
    unk838 = 0.0f;
}

// 0x801C0CC4
Struct_801C0A78::~Struct_801C0A78() {
    if (unk830 != 0) {
        unk830->~Struct_801B9DD4();
        fn_80095A24(unk830);
    }
}

// 0x801C0D94
Struct_801C0A78* fn_801C0D94(Struct_80021F3C* o, Struct_801C0D94_Data* data) {
    Struct_801C0A78* part = (Struct_801C0A78*)fn_800959F4(sizeof(Struct_801C0A78), 0);
    new (part) Struct_801C0A78;
    part->fn_vt10(o);
    part->fn_800BEBE8(data, true);
    part->unk6D0 = data->unkE8;
    part->unk689 = data->unk1CC != 0;
    part->unk790.unk24 = data->unk194;
    part->unk6C4 = data->unk1C8;
    part->unk6C8 = true;
    part->unk6CC = 0.0f;
    Struct_80031DC8* mover = o->unk28;
    if (mover != 0 && mover->fn_vt4C() == 3) {
        o->unk28->fn_vt64(0x409);
    }
    fn_801CD4B8(lbl_804E6770);
    return part;
}

// 0x801C0FC8
// Releases it
void Struct_801C0A78::fn_vt0C() {
    this->~Struct_801C0A78();
    fn_80095A24(this);
}

// 0x801C100C
bool Struct_801C0A78::fn_vt14() {
    bool r = Struct_800BE874::fn_vt14();
    fn_801C12FC(unk60C, true);
    Struct_80026CAC h = fn_object()->unk58;
    unk790.unk20 = h;
    if (!fn_vt48()) {
        unk830 = static_cast<Struct_801B9DD4*>(fn_800959F4(sizeof(Struct_801B9DD4), 0));
        new (unk830) Struct_801B9DD4;
        Struct_80026CAC self = fn_object()->unk58;
        unk830->fn_801B9EC4(&self);
        unk830->fn_801B9ED0();
    }
    if (fn_object()->unk2C != 0 && fn_object()->unk2C->unk14 != 0) {
        unk85C = fn_object()->unk2C->unk14->unk5C;
    }
    unk85A = false;
    fn_801C24BC(fn_object(), false, 0, 0);
    if (unk689) {
        fn_801C4F1C(true);
        fn_801C3A20(true);
    }
    if (stricmp(fn_object()->unk48.fn_80069074(), "Plankton") == 0) {
        unk89A = true;
    }
    return r;
}

// 0x801C1150
void Struct_801C0A78::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x801C1170
// Names the animations
void Struct_801C0A78::fn_vt58() {
    unk39C[0].unk14 = 2;
    unk39C[0].unk28 = "Idle";
    unk39C[1].unk14 = 2;
    unk39C[1].unk28 = "Walk";
    unk39C[2].unk14 = 2;
    unk39C[2].unk28 = "Run";
    unk39C[3].unk14 = 2;
    unk39C[3].unk28 = "Float";
    unk39C[4].unk14 = 2;
    unk39C[4].unk28 = "FloatForward";
    unk39C[5].unk14 = 2;
    unk39C[5].unk28 = "FloatBackward";
    unk39C[6].unk14 = 2;
    unk39C[6].unk28 = "FloatExploded";
    unk39C[7].unk14 = 8;
    unk39C[7].unk18 = 0.03f;
    unk39C[7].unk1C = 0.1f;
    unk39C[7].unk28 = "FloatInflate";
    unk39C[8].unk14 = 8;
    unk39C[8].unk28 = "FloatBumpUp";
    unk39C[8].unk1C = 0.1f;
    unk39C[9].unk14 = 8;
    unk39C[9].unk28 = "FloatBumpDown";
    unk39C[9].unk1C = 0.1f;
    unk39C[10].unk14 = 8;
    unk39C[10].unk18 = 0.0f;
    unk39C[10].unk1C = 20.0f;
    unk39C[10].unk28 = "Jump";
}

// 0x801C12FC
// Changes between being in control and starting again
void Struct_801C0A78::fn_801C12FC(int state, bool force) {
    if (force || state != unk60C) {
        switch (unk60C) {
            case 1:
                unk85A = true;
                unk28 = 0.0f;
                unk30 = 0.0f;
                fn_800DA790(fn_object(), "OnControlRestored");
                break;
        }
        switch (state) {
            case 1:
                unk85A = false;
                fn_801C24BC(fn_object(), false, 0, 0);
                break;
        }
        unk60C = state;
        unk834 = 0.0f;
    }
}

// 0x801C13B0
// Stops it
void Struct_801C0A78::fn_801C13B0() {
    fn_clear(unk610);
    fn_clear(unk61C);
    fn_clear(unk628);
    fn_clear(unk634);
}

// The level's minigame part
static inline Struct_801BCA70* fn_gameIn(Struct_80021F3C* level) {
    // NON-MATCHING: first draft
    return static_cast<Struct_801B88D0*>(level)->fn_801B8A0C();
}

// 0x801C13E8
// Tells the scripts when it first crosses the finish
void Struct_801C0A78::fn_801C13E8() {
    Struct_80021F3C* level = fn_801CBB4C();
    if (unk888 || level == 0 || fn_gameIn(level) == 0) {
        return;
    }
    Struct_80026CAC line = fn_gameIn(level)->unkDC;
    Struct_80021F3C* finish = fn_getObject(line);
    if (finish != 0 && fn_object()->unk6C->unk10.unk30.x > finish->unk6C->unk10.unk30.x) {
        unk888 = true;
        fn_800DA790(fn_object(), "OnFinishLineCrossed");
    }
}

// The player h stands for
static inline Struct_801B8A2C* fn_playerOf(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return static_cast<Struct_801B8A2C*>(o);
    }
    return 0;
}

// From a to b by t
static inline float fn_blend(float a, float b, float t) {
    // NON-MATCHING: first draft
    return a + t * (b - a);
}

// How far apart a and b are across the ground
static inline float fn_distanceAcross(const Struct_80007C74& a, const Struct_80007C74& b) {
    // NON-MATCHING: first draft
    float x = a.x - b.x;
    float z = a.z - b.z;
    return sqrtf(x * x + z * z);
}

// The smaller of the two
static inline float fn_min(const float& a, const float& b) {
    // NON-MATCHING: first draft
    return b < a ? b : a;
}

// The larger of the two
static inline float fn_max(const float& a, const float& b) {
    // NON-MATCHING: first draft
    return b > a ? b : a;
}

// Keeps v no longer than max
static inline void fn_limitLength(Struct_80007C74& v, float max) {
    // NON-MATCHING: first draft
    if (fn_length(v) > max) {
        fn_normalize(v);
        v *= max;
    }
}

// Gives the mover its gravity and velocity, and pushes it
static inline void fn_setGravity(Struct_800331EC* mover, const Struct_80007C74& g) {
    // NON-MATCHING: first draft
    mover->fn_vtEC(reinterpret_cast<const RwV3d*>(&g));
}
static inline void fn_setVelocity(Struct_800331EC* mover, const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    mover->fn_vtF4(reinterpret_cast<const RwV3d*>(&v));
}
static inline void fn_push(Struct_800331EC* mover, const Struct_80007C74& d) {
    // NON-MATCHING: first draft
    mover->fn_vt118(&d, false);
}

// Switches the pull of gravity on p on or off
static inline void fn_pull(Struct_801C0A78* p, bool on) {
    // NON-MATCHING: first draft
    if (p->unk650 != on) {
        p->unk650 = on;
        p->unk654 = 0.0f;
        p->unk658 = on;
        fn_clear(p->unk628);
        fn_clear(p->unk634);
        if (!on) {
            Struct_800331EC* mover = fn_moverOf(p->fn_object());
            fn_setGravity(mover, Struct_80007C74(0.0f, 0.0f, 0.0f));
            fn_setVelocity(mover, Struct_80007C74(0.0f, 0.0f, 0.0f));
            mover->fn_vt114(false);
            p->unk860 = false;
        }
    }
}

// 0x801C14C4
// Steps it on by dt
void Struct_801C0A78::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    Struct_801B8A2C* part = fn_801CBB44();
    part->unk84 = false;
    if (fn_gameIn(fn_801CBB4C())->unk58) {
        return;
    }
    if (unk6C0 != 0) {
        unk6C0--;
    }
    fn_800FCFA0(&unk684, 15.0f, 15.0f * dt);
    fn_801C13E8();
    unk834 += dt;
    if (!unk689) {
        unk644 += dt;
    }
    unk874.fn_step(dt);
    fn_801CB24C();
    if (unk650) {
        if (unk659) {
            if (!unk860) {
                Struct_800331EC* mover = fn_moverOf(fn_object());
                if (mover != 0) {
                    fn_setGravity(mover, Struct_80007C74(fn_801CBB44()->unkA8));
                    fn_setVelocity(mover, Struct_80007C74(0.0f, 0.0f, 0.0f));
                    mover->fn_vt114(true);
                    unk860 = true;
                }
            }
        } else {
            Struct_80007C74 g = fn_801CBB44()->unkA8;
            if (unk658) {
                unk654 += dt;
                float t = unk654 / 0.2f;
                if (t >= 1.0f) {
                    unk658 = false;
                    t = 1.0f;
                }
                g *= t;
            }
            unk634 = g * dt;
            unk610 += unk634;
            unk628 += unk634;
        }
    }
    unk790.fn_801B9DCC(0.0f);
    fn_801CBB44()->fn_801B9240(dt);
    if (unk640 > 0.0f) {
        unk640 -= dt;
    }
    if (unk60C != 1) {
        fn_801CB418(dt);
        fn_801C3B8C(dt);
    } else {
        fn_801C5D54(dt);
    }
    Struct_80021F3C* o = fn_object();
    if (o != 0) {
        Struct_800331EC* mover = fn_moverOf(o);
        Struct_8001DA18* anim = o->unk30;
        unk68.fn_8001CE00(anim);
        fn_801CC1C4(dt, mover, anim);
        unk68.fn_8001CE54();
    }
    if (unk890) {
        unk88C += dt;
        if (unk88C > 1.5f || unk659) {
            unk6B4 = Struct_80007C74(1.0f, 0.0f, 0.0f);
            fn_801CC6B0(false);
        }
    }
    bool hissing = false;
    if (!unk689 && unk644 > 0.3f && !unk659 && unk790.unk10 < 0.8f) {
        hissing = true;
        if (unk648) {
            unk790.fn_801B9DCC(0.8f);
        }
    }
    unk648 = hissing;
    if (!unk689) {
        unk790.fn_801B9A64(dt);
    }
    float fill = unk790.fn_801B9D94();
    if (fn_801C4998()) {
        Struct_8001C9D4* a = fn_801C496C();
        if (a != 0 && unk6B3) {
            float t = a->unk4 != 0 ? a->unk4->fn_phase() : 0.0f;
            float length = a->unk0 != 0 ? a->unk0->unk8 : 0.0f;
            float v = fn_min(t / length / unk6D0.unk90[1], 1.0f);
            fill = fn_blend(fill, 0.0f, v);
        }
    } else if (!fn_801C31D8()) {
        fill = 0.0f;
    }
    fn_801CBB44()->fn_801B905C(fill);
    fn_801C1C7C(dt);
    fn_801C2474(unk790.unk10 > 0.0f);
    fn_801C1A2C(dt);
    fn_vt70(dt);
    fn_800BEE7C(false, dt);
    Struct_800331EC* mover = fn_moverOf(fn_object());
    if (!fn_invincible()) {
        mover->fn_vt98(unk6D0.unk90[0] * fn_801C6260());
    }
}

// 0x801C1A2C
// Plays the hiss while air is being let out, fading it in and out
void Struct_801C0A78::fn_801C1A2C(float dt) {
    // NON-MATCHING: first draft
    bool on = unk790.fn_801B9DC4() > 0.0f;
    if (unk659 || unk689) {
        on = false;
    }
    if (unk8A4 > 0.0f && !on) {
        float limit = unk8A4 * unk6D0.unk90[5];
        limit = unk6D0.unk90[4] > limit ? unk6D0.unk90[4] : limit;
        unk8A8 += dt;
        if (unk8A4 + unk8A8 < limit) {
            on = true;
        } else {
            unk8A8 = 0.0f;
            unk8A4 = 0.0f;
        }
    } else {
        unk8A8 = 0.0f;
        if (on) {
            unk8A4 += dt;
        } else {
            unk8A4 = 0.0f;
        }
    }
    if (on) {
        if (unk89C == 0 && unk6D0.unkA8 != 0 && unk6D0.unkA8[0] != 0) {
            unk89C = static_cast<Struct_80047DF8*>(fn_object()->fn_80022EF4())
                         ->fn_80047F68(unk6D0.unkA8, false, 0.0f);
            if (unk89C != 0) {
                unk89C->fn_whenDone(fn_80047788, &unk89C);
            }
        }
        unk8A0 += dt;
        if (unk8A0 > 0.25f) {
            unk8A0 = 0.25f;
        }
        if (unk89C != 0) {
            unk89C->fn_80047C7C(fn_min(unk8A0 / 0.05f, 1.0f));
        }
    } else {
        unk8A0 -= dt;
        if (unk8A0 <= 0.0f) {
            unk8A0 = 0.0f;
            if (unk89C != 0) {
                unk89C->fn_whenDone(0, 0);
                unk89C->fn_80047AB4(0.0f, false);
                unk89C = 0;
            }
        } else {
            if (unk89C != 0) {
                unk89C->fn_80047C7C(fn_min(unk8A0 / 0.25f, 1.0f));
            }
        }
    }
}

// Whether two boxes (center and half extents) overlap
static inline bool fn_boxesOverlap(const Struct_80007C74& c0, const Struct_80007C74& e0,
                                   const Struct_80007C74& c1, const Struct_80007C74& e1) {
    // NON-MATCHING: first draft
    if (fabsf(c1.x - c0.x) > e0.x + e1.x) {
        return false;
    }
    if (fabsf(c1.y - c0.y) > e0.y + e1.y) {
        return false;
    }
    if (fabsf(c1.z - c0.z) > e0.z + e1.z) {
        return false;
    }
    return true;
}

// 0x801C1C7C
// Keeps it from going through walls while it's solid again, and standing on other players
void Struct_801C0A78::fn_801C1C7C(float dt) {
    // NON-MATCHING: first draft
    fn_801CBB44()->fn_801B8CE0();
    Struct_800331EC* mover = fn_moverOf(fn_object());
    if (unk85A && !fn_801C2460()) {
        if (fn_801C24BC(fn_object(), true, 4, unk85C)) {
            unk85A = false;
        } else {
            if (unk659) {
                Struct_80007C74 away;
                unsigned int other = 0;
                if (fn_8019CA58(fn_object()->unk58, &away, &other)) {
                    unk899 = true;
                    Struct_80026CAC handle;
                    handle.unk0 = other;
                    Struct_801B8A2C* p = fn_playerOf(handle);
                    if (p != 0) {
                        reinterpret_cast<Struct_801C0A78*>(p->fn_801B9054())->unk899 = true;
                    }
                    away.y = 0.0f;
                    if (fn_isZero(away)) {
                        away.x = 1.0f;
                    }
                    fn_normalize(away);
                    if (mover != 0) {
                        fn_push(mover, fn_801C236C(-away * 0.6f * dt));
                    }
                }
            }
        }
    }
    bool solid = unk85A;
    Struct_80009DAC* c = fn_collidableOf(fn_object());
    if (c != 0 && c->unk5C > 0) {
        solid = true;
    }
    if (solid && !unk899 && unk659 && mover != 0 && fn_object()->unk2C != 0 &&
        fn_object()->unk2C->unk14 != 0) {
        Struct_80009DAC* mine = fn_object()->unk2C->unk14;
        Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
        float pull = 1.0f;
        Struct_80007C74 center = *mine->fn_center();
        Struct_80007C74 extent = *mine->fn_extent();
        if (world != 0) {
            Struct_801B8A2C* me = fn_801CBB44();
            for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
                if (world->unk18C.unk0[i].unk0 == 0) {
                    continue;
                }
                Struct_80026CAC h = world->unk18C.unk0[i];
                Struct_801B8A2C* p = fn_playerOf(h);
                if (p == 0 || static_cast<Struct_80021F3C*>(p) == fn_object()) {
                    continue;
                }
                if (p->unk2C == 0) {
                    continue;
                }
                Struct_80009DAC* theirs = p->unk2C->unk14;
                if (theirs == 0 || theirs->unk5C == 0) {
                    continue;
                }
                if (fn_boxesOverlap(center, extent,
                                    Struct_80007C74(theirs->unk30.x, center.y, theirs->unk30.z),
                                    theirs->unk3C)) {
                    float dy = center.y - theirs->unk30.y;
                    float height = 0.5f * (me->unkE8 + p->unkE8);
                    if (dy > 0.0f && dy < 0.1f + height) {
                        pull = 0.0f;
                        if (dy < height) {
                            fn_push(mover, Struct_80007C74(0.0f, 1.0f, 0.0f) * 0.6f * dt);
                        }
                    }
                }
            }
        }
        if (pull < 1.0f) {
            fn_setVelocity(mover, Struct_80007C74(0.0f, 0.0f, 0.0f));
        }
        Struct_80007C74 g = fn_801CBB44()->unkA8;
        fn_setGravity(mover, g * pull);
        if (pull >= 1.0f && unk894 < 1.0f) {
            fn_object()->unk2C->unk14->fn_8000A0E0(0, -1, 0);
        }
        unk894 = pull;
    }
    unk899 = false;
}

// 0x801C236C
// Cuts a push short at the level's edges
Struct_80007C74 Struct_801C0A78::fn_801C236C(const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    float x = v.x;
    float y = v.y;
    float z = v.z;
    Struct_80007C74 pos = fn_object()->unk6C->unk10.unk30;
    if (pos.z + v.z >= 0.05f) {
        z = 0.0f;
    } else if (pos.z - v.z < -0.05f) {
        z = 0.0f;
    }
    if (fn_801C4DAC(pos) - v.x < 0.0f) {
        x = 0.0f;
    }
    return Struct_80007C74(x, y, z);
}

// 0x801C2460
// Whether it's dying
bool Struct_801C0A78::fn_801C2460() {
    return unk880 != 0;
}

// 0x801C2474
// Tells the scripts when the valve opens or closes
void Struct_801C0A78::fn_801C2474(bool open) {
    if (unk688 != open) {
        unk688 = open;
        fn_801CD510(fn_object(), "OnReleaseValveStateChange", unk688);
    }
}

// Tells the scripts when it's blown up too far (not in the game: nothing calls it, so the linker left
// it out; its string is still there)
void Struct_801C0A78::fn_tellOverInflated() {
    fn_800DA790(fn_object(), "OnOverInflated");
}

// 0x801C24BC
// Makes o's collision object pass through things, or solid again if there's room
bool Struct_801C0A78::fn_801C24BC(Struct_80021F3C* o, bool set, int mask58, unsigned int mask5C) {
    // NON-MATCHING: first draft
    Struct_80009DAC* c;
    if (o->unk2C != 0) {
        c = o->unk2C->unk14;
    } else {
        c = 0;
    }
    if (c == 0) {
        return false;
    }
    if (set) {
        if (mask58 == c->unk58 && mask5C == c->unk5C) {
            return true;
        }
        if (c->unk48 != 1) {
            return false;
        }
        Struct_800146B8* world;
        if (o->unk50 != 0) {
            world = o->unk50->unk58;
        } else {
            world = 0;
        }
        if (world == 0) {
            return false;
        }
        if (!world->fn_80014DC8(&c->unk30, &c->unk3C, -1, 0)) {
            c->unk58 = mask58;
            c->unk5C = mask5C;
            return true;
        }
        return false;
    } else {
        int solid = 0x100;
        if (solid == c->unk58) {
            if (c->unk5C == 0) {
                return true;
            }
        }
        c->unk58 = solid;
        c->unk5C = 0;
        return true;
    }
}

// 0x801C25EC
// Floats it where the stick points
void Struct_801C0A78::fn_801C25EC(float dt, float x, float z) {
    // NON-MATCHING: first draft
    float speed = sqrtf(unk610.fn_lengthSq());
    speed = unk6D0.unk3C[19] > speed ? unk6D0.unk3C[19] : speed;
    float rumble = fn_801CCA9C();
    unk868 = Struct_80007C74(x, z, 0.0f);
    float scale = fn_blend(1.2f, 0.8f, rumble);
    unk610.y += unk6D0.unk3C[18] * (dt * unk868.y) * scale;
    unk864 = x;
    if (unk868.x < 0.0f && unk610.x > 0.0f) {
        unk610.x *= -unk868.x * -0.5f + 1.0f;
    }
    unk610.x += unk6D0.unk3C[17] * (dt * unk868.x) * scale;
    fn_limitLength(unk610, speed);
    if (fn_isZero(unk6B4)) {
        float angle = 0.017453292f * (0.0f + x * (unk6D0.unk3C[15] - 0.0f));
        unk6B4.x = cos(angle);
        unk6B4.y = sin(angle);
        unk6B4.z = 0.0f;
    }
}

// 0x801C2AD8
// Runs it where the stick points, as the camera sees it, while it's on the ground or jumping
void Struct_801C0A78::fn_801C2AD8(float dt, Struct_80021F3C* camera, Struct_80029550* pad,
                                  Struct_800331EC* mover) {
    // NON-MATCHING: first draft
    float x = pad->fn_80029FFC(0) / 127.0f;
    float y = pad->fn_80029FFC(1) / 127.0f;
    if (fn_801C31D8() && !fn_801CA85C()) {
        fn_801C25EC(dt, x, y);
    } else {
        mover->fn_vt68(0x400);
        RwMatrix* m = RwFrameGetLTM(camera->unk6C);
        Struct_80007C74 right(m->unk0.x, 0.0f, m->unk0.z);
        Struct_80007C74 forward(m->unk20.x, 0.0f, m->unk20.z);
        Struct_80007C74 dir(0.0f, 0.0f, 0.0f);
        fn_normalize(forward);
        forward *= -y;
        dir += forward;
        fn_normalize(right);
        right *= -x;
        dir += right;
        dir *= fn_801C6260();
        float max = unk68.unkD4;
        float speed = max * sqrtf(dir.fn_lengthSq());
        if (speed > max * fn_801C6260()) {
            speed = max * fn_801C6260();
        }
        if (speed < fn_801C6260() / 10.0f) {
            speed = 0.0f;
        }
        fn_normalize(dir);
        mover->fn_vt98(speed);
        if (speed > 1.0e-6f) {
            mover->fn_vt8C(&dir);
            mover->fn_vt68(1);
            mover->fn_vt54(1);
        } else {
            mover->fn_vt54(0);
        }
    }
}

// 0x801C31D8
// Whether it moves by itself rather than by the movement part
bool Struct_801C0A78::fn_801C31D8() {
    if (fn_801CA85C()) {
        return true;
    }
    if (unk880 != 0) {
        if (unk880 == 5) {
            return false;
        }
        return true;
    }
    if (!unk659) {
        return true;
    }
    if (unk66C) {
        return false;
    }
    return fn_801CA170() > 0.0f;
}

// 0x801C3274
// Lets air out, pushing it along; while it's dying, moves it the way it died
void Struct_801C0A78::fn_801C3274(float dt) {
    // NON-MATCHING: first draft
    if (unk880 != 0) {
        float v = unk6D0.unk3C[6];
        float step = unk6D0.unk3C[7] * dt;
        switch (unk880) {
        case 1:
            if (unk610.y < v) {
                unk610.y += step;
            }
            break;
        case 2:
            unk610 = Struct_80007C74(0.0f, 0.0f, 0.5f * -v);
            break;
        case 3: {
            Struct_80007C74 at = fn_object()->unk6C->unk10.unk20;
            fn_normalize(at);
            at.z = 0.0f;
            unk610 = at * v;
            break;
        }
        case 4:
            if (unk610.y < v) {
                unk610.y -= step;
            }
            break;
        default:
            fn_clear(unk610);
            break;
        }
        fn_801CBB44()->fn_801B93A8(&Struct_80007C74(0.0f, -unk6D0.unk3C[6], 0.0f),
                                   &Struct_80007C74(0.0f, 0.0f, 1.0f));
    } else {
        Struct_80007C74 dir = -Struct_80007C74(1.0f, 0.0f, 0.0f);
        float rumble = fn_801CCA9C();
        float push = fn_blend(1.2f, 0.8f, rumble) * unk790.fn_801B9DC4();
        if (push * sqrtf(dir.fn_lengthSq()) <= 0.05f) {
            return;
        }
        Struct_80007C74 force = dir * push;
        fn_801CBB44()->fn_801B93A8(&force, &Struct_80007C74(0.0f, 0.0f, 1.0f));
        float speed = sqrtf(unk610.fn_lengthSq());
        speed = unk6D0.unk3C[20] > speed ? unk6D0.unk3C[20] : speed;
        unk610 -= force * dt;
        fn_limitLength(unk610, speed);
    }
}

// 0x801C3A20
// Takes gravity off it, or gives it back
void Struct_801C0A78::fn_801C3A20(bool off) {
    if (!(unk858 == off)) {
        if (off) {
            fn_pull(this, false);
            unk85A = true;
        } else {
            fn_pull(this, true);
        }
        unk858.unk0 = off;
        unk858.unkSet = true;
    }
}

// Whether something stopped p's object (the movement part's ground, or a burst)
static inline bool fn_isStopped(const Struct_801C0A78* p) {
    // NON-MATCHING: first draft
    Struct_800331EC* mover = fn_moverOf(p->fn_object());
    if (mover != 0 && mover->fn_vt104()) {
        return true;
    }
    return p->unk66C;
}

// 0x801C3B8C
// Steps its own movement: floating or standing, turning, slowing down and dying
void Struct_801C0A78::fn_801C3B8C(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* level = fn_801CBB4C();
    if (unk689 || level == 0) {
        return;
    }
    Struct_800331EC* mover = fn_moverOf(fn_object());
    if (fn_801CA170() <= 0.0f) {
        fn_801C3A20(false);
    } else {
        fn_801C3A20(true);
    }
    bool touched = false;
    Struct_80007C74 pos = fn_object()->unk6C->unk10.unk30;
    if (!unk848.unkSet || fn_distanceAcross(unk848.unk0, pos) > 0.2f) {
        float y = fn_gameIn(fn_801CBB4C())->fn_801BF47C(pos.x, pos.z);
        unk848.unk0 = Struct_80007C74(pos.x, y, pos.z);
        unk848.unkSet = true;
    }
    float ground = unk848.unk0.y;
    if ((fn_801C31D8() || fn_801CA170() > 0.0f) && !fn_801C4998()) {
        mover->fn_vt54(0);
        fn_801C3274(dt);
        if (unk880 == 0) {
            float d = fn_801CA170() - (pos.y - ground);
            if (fabsf(d) > 0.02f) {
                float accel = unk6D0.unk3C[1] * fabsf(d);
                if (d > 0.0f) {
                    accel = dt * (accel + unk6D0.unk3C[2]);
                } else {
                    accel = dt * -(accel + unk6D0.unk3C[3]);
                    accel *= fn_gameIn(level)->unk54;
                }
                accel *= fn_blend(1.2f, 0.8f, fn_801CCA9C());
                // don't push it past where it's going
                float ahead = 0.2f * unk610.y;
                if (d > 0.0f && ahead > d) {
                    accel = 0.0f;
                } else if (d < 0.0f && ahead < d) {
                    accel = 0.0f;
                }
                float speed = fn_max(fn_length(unk610), unk6D0.unk3C[19]);
                float t = 1.0f - unk684 / 15.0f;
                if (accel < 0.0f) {
                    float limit = fn_801CA12C();
                    bool rising = t > 0.0f;
                    bool fast = unk790.unk8 > 0.0f;
                    if (!fast) {
                        fast = sqrtf(unk610.x * unk610.x + unk610.z * unk610.z) > limit;
                    }
                    if (fast && !rising && unk6C0 == 0) {
                        accel = 0.0f;
                    }
                }
                if (t > 0.0f) {
                    accel *= 2.5f * (1.0f + t);
                }
                unk838 = accel / dt;
                unk610.y += accel;
                fn_limitLength(unk610, speed);
            }
        }
        if (unk880 != 0 && unk880 != 5) {
            Struct_80007C74 at = fn_object()->unk6C->unk10.unk20;
            if (unk818.unkC > 0.0f || fn_dot(at, Struct_80007C74(0.0f, 1.0f, 0.0f)) >= 0.98f) {
                float a = 0.017453292f * unk6D0.unk3C[5];
                sin(0.017453292f * unk6D0.unk3C[5] * unk7E8.unkC);
                Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
                unk818.fn_801B8234(dt, &m, &a);
                RwMatrixOptimize(&m, 0);
                fn_setFrame(fn_object(), &m);
            }
        }
        if (unk890) {
            Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
            float a = 18.849556f;
            unk800.fn_801B8234(dt, &m, &a);
            RwMatrixOptimize(&m, 0);
            fn_setFrame(fn_object(), &m);
        }
        if (unk880 == 0 && fn_801CBB4C() != 0) {
            Struct_801BCA70* level = fn_gameIn(fn_801CBB4C());
            if (unk610.x <= level->unkA4 * level->unk54) {
                Struct_801BCA70* game = fn_gameIn(fn_801CBB4C());
                unk610.x += dt * (game->unkA8 * game->unk54);
            }
        }
        unk898 = false;
        fn_801C6788(dt);
        Struct_80007C74 zero(0.0f, 0.0f, 0.0f);
        fn_8019BE64(&unk610, &zero, fn_801CA204(dt));
        bool landed = false;
        if (fn_801CA170() <= 0.0f && unk898) {
            landed = true;
        }
        if (fn_isStopped(this) || landed) {
            if (!unk659) {
                touched = true;
            }
        } else {
            fn_801C4F1C(true);
        }
    } else if (fn_isStopped(this) && !unk659) {
        touched = true;
    }
    if (touched) {
        fn_801C49A0();
    }
    fn_801C50B4(dt);
}

// 0x801C496C
// The animation being played over the others (0 if none)
Struct_8001C9D4* Struct_801C0A78::fn_801C496C() {
    return unk68C.unkSet ? &unk39C[unk68C.unk0] : 0;
}

// 0x801C4998
// Whether an animation is being played over the others
bool Struct_801C0A78::fn_801C4998() {
    return unk68C.unkSet;
}

// 0x801C49A0
// Lands it on the ground
void Struct_801C0A78::fn_801C49A0() {
    // NON-MATCHING: first draft
    unk68.fn_8001D09C(0.01f);
    unk68C.unkSet = false;
    fn_8019C114(fn_object(), Struct_80007C74(1.0f, 0.0f, 0.0f), Struct_80007C74(0.0f, 1.0f, 0.0f));
    unk68C.unkSet = false;
    unk790.fn_801B9A3C();
    unk66C = false;
    fn_clear(unk694);
    unk694 = unk610;
    fn_801C4A68();
    fn_800DA790(fn_object(), "OnGroundCollide");
}

// 0x801C4A68
// Stops it and hands it back to the movement part
void Struct_801C0A78::fn_801C4A68() {
    // NON-MATCHING: first draft
    fn_801C13B0();
    fn_pull(this, true);
    Struct_800331EC* mover = fn_moverOf(fn_object());
    if (mover != 0) {
        fn_setVelocity(mover, Struct_80007C74(0.0f, 0.0f, 0.0f));
        Struct_80007C74 gravity(fn_801CBB44()->unkA8);
        fn_setGravity(mover, gravity);
        mover->fn_vt114(true);
        unk860 = true;
    }
    fn_801C4F1C(false);
    unk6B0 = false;
    unk6B1 = false;
    fn_clear(unk6B4);
}

// 0x801C4BB8
// How far across the screen it is (0 to 1)
float Struct_801C0A78::fn_801C4BB8() {
    Struct_8000DCDC left = fn_801C6334();
    Struct_8000DCDC right = fn_801C62F0();
    Struct_80007C74 mid = fn_801CBB44()->fn_801B8DF0();
    float t1;
    float t2;
    if (fn_planeCross(left, mid, Struct_80007C74(-1.0f, 0.0f, 0.0f), &t1) &&
        fn_planeCross(right, mid, Struct_80007C74(1.0f, 0.0f, 0.0f), &t2)) {
        return t1 / (t1 + t2);
    }
    return 0.5f;
}

// 0x801C4D50
// How far its middle is behind the front of the screen
float Struct_801C0A78::fn_801C4D50() {
    Struct_80007C74 mid;
    mid = fn_801CBB44()->fn_801B8DF0();
    return fn_801C4DAC(mid);
}

// 0x801C4DAC
// How far p is behind the furthest it can be in front
float Struct_801C0A78::fn_801C4DAC(const Struct_80007C74& p) {
    float r = unk6D0.unk0 + fn_801C6764();
    Struct_80021F3C* o = fn_801C6378();
    return o->unk6C->unk10.unk30.x + unk6D0.unk34 - p.x - r;
}

// 0x801C4E20
// How far p is below the highest it can be
float Struct_801C0A78::fn_801C4E20(const Struct_80007C74& p) {
    Struct_8000DCDC top = fn_801C62AC();
    float h = unk6D0.unk4 + fn_801C6764();
    float t;
    if (fn_planeCross(top, p, Struct_80007C74(0.0f, 1.0f, 0.0f), &t)) {
        return t - h;
    }
    return 0.0f;
}

// 0x801C4F1C
// Notes whether it has left the ground
void Struct_801C0A78::fn_801C4F1C(bool airborne) {
    bool grounded = !airborne;
    if (unk659 != grounded) {
        unk684 = 15.0f;
        unk659 = grounded;
    }
}

// 0x801C4F48
// Tells the scripts when it has left the screen behind, and if die is set starts it again
void Struct_801C0A78::fn_801C4F48(bool die) {
    Struct_80007C74 mid = fn_801CBB44()->fn_801B8DF0();
    Struct_8000DCDC left = fn_801C6334();
    float t;
    if (fn_planeCross(left, mid, Struct_80007C74(-1.0f, 0.0f, 0.0f), &t) && t < -unk6D0.unk30) {
        if (die) {
            fn_801CD510(fn_object(), "OnPlayerLeftScreen", true);
            fn_801C59FC();
        } else {
            fn_801CD510(fn_object(), "OnPlayerLeftScreen", false);
        }
        fn_801C5BD4();
    }
}

// x kept between lo and hi
static inline float fn_limit(const float& x, const float& lo, const float& hi) {
    // NON-MATCHING: first draft
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// 0x801C50B4
// Keeps it in the plane and on the screen, and turns it while an animation plays over it
void Struct_801C0A78::fn_801C50B4(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* obj = fn_object();
    if (obj->unk60[0] == 0 || (obj->unk60[0]->unk24 & 1) != 1) {
        return;
    }
    Struct_800331EC* mover = fn_moverOf(obj);
    if (mover == 0) {
        return;
    }
    Struct_80007C74 mid = fn_801CBB44()->fn_801B8DF0();
    float dz = fn_object()->unk6C->unk10.unk30.z;
    dz -= fn_801CBB44()->unkB4.z;
    if (unk659) {
        if (dz < -0.05f) {
            dz += 0.05f;
        } else if (dz > 0.05f) {
            dz -= 0.05f;
        } else {
            dz = 0.0f;
        }
    }
    if (fabsf(dz) > 0.01f && unk880 == 0) {
        if (fn_801CA85C()) {
            Struct_8001BDBC* a = unk39C[10].unk0;
            if (fn_lengthOf(a) > 0.0f) {
                float m = 0.05f * dt / fn_lengthOf(a);
                dz = fn_limit(dz, -m, m);
            }
        }
        fn_push(mover, Struct_80007C74(0.0f, 0.0f, -dz));
    }
    if (unk880 == 0) {
        float x = fn_801C4DAC(mid);
        if (x < 0.0f) {
            fn_push(mover, Struct_80007C74(x, 0.0f, 0.0f));
        }
        float y = fn_801C4E20(mid);
        if (y < 0.0f) {
            fn_push(mover, Struct_80007C74(0.0f, y, 0.0f));
        }
        fn_801C4F48(false);
    }
    if (!unk68C.unkSet) {
        return;
    }
    Struct_80007C74 dir(unk694.x, 0.0f, unk694.z);
    if (unk68C == 12) {
        dir.x = -dir.x;
        dir.z = -dir.z;
    }
    if (fn_isZero(dir)) {
        dir.x = 1.0f;
    }
    fn_normalize(dir);
    Struct_80104D88_Matrix m;
    m = fn_matrix(fn_object());
    Struct_80007C74 up(m.unk0.unk10);
    Struct_80007C74 at(m.unk0.unk20);
    if (unk6AC == 0) {
        float angle = acosf(fn_clamp(fn_dot(up, Struct_80007C74(0.0f, 1.0f, 0.0f)), -1.0f, 1.0f));
        Struct_8001C9D4* a = fn_801C496C();
        float len;
        if (a != 0 && fn_lengthOf(a->unk0) > 0.0f) {
            len = unk6D0.unk90[1] * fn_lengthOf(a->unk0);
        } else {
            len = 0.01f;
        }
        unk6A4 = fabsf(angle / (0.2f * len));
        unk6AC = 1;
    } else if (unk6AC == 2 && unk6A8 == 0) {
        float angle = acosf(fn_clamp(fn_dot(at, dir), -1.0f, 1.0f));
        Struct_8001C9D4* a = fn_801C496C();
        float len;
        if (a != 0 && fn_lengthOf(a->unk0) > 0.0f) {
            len = unk6D0.unk90[1] * fn_lengthOf(a->unk0);
        } else {
            len = 0.01f;
        }
        unk6A0 = fabsf(angle / (0.8f * len));
        unk6A8 = 1;
    }
    bool apply = true;
    if (unk6A8 == 1) {
        Struct_80007C74 to = dir;
        if (fn_801B8720(&m.unk0, &to, dt * unk6A0)) {
            unk6A8 = 2;
            at = m.unk0.unk20;
            if (!(fn_near(dir, at, 0.05f) &&
                  fn_near(Struct_80007C74(0.0f, 1.0f, 0.0f), up, 0.05f))) {
                apply = false;
                fn_8019C114(fn_object(), dir, Struct_80007C74(0.0f, 1.0f, 0.0f));
            }
        }
    }
    Struct_80007C74 axis(0.0f, 0.0f, 1.0f);
    if (unk6AC == 1) {
        Struct_80007C74 to(0.0f, 1.0f, 0.0f);
        Struct_80007C74 from = up;
        if (fn_801B82DC(&m.unk0, &from, &to, &axis, dt * unk6A4)) {
            unk6AC = 2;
        }
    }
    if (apply) {
        RwMatrixOptimize(&m.unk0, 0);
        fn_setFrame(fn_object(), &m.unk0);
    }
}

// 0x801C59FC
// Puts it back on the screen's edge, above the ground
void Struct_801C0A78::fn_801C59FC() {
    // NON-MATCHING: first draft
    Struct_8000DCDC left = fn_801C6334();
    Struct_80007C74 pos = fn_object()->unk6C->unk10.unk30;
    pos.z = 0.0f;
    float x = pos.x;
    float t;
    if (fn_planeCross(left, pos, Struct_80007C74(-1.0f, 0.0f, 0.0f), &t)) {
        x -= t;
    }
    x -= 4.0f * fn_801C6764();
    float y = fn_gameIn(fn_801CBB4C())->fn_801BF47C(x, 0.0f);
    y += 2.0f * fn_801C6764();
    Struct_80021F3C* obj = fn_object();
    Struct_8005DF84* world = obj->unk50;
    if (world != 0) {
        Struct_80104D88_Matrix m = fn_matrix(obj);
        m.unk0.unk30.x = x;
        m.unk0.unk30.y = y;
        m.unk0.unk30.z = 0.0f;
        world->fn_8005F8B8(obj, obj->unk60[0], &m.unk0);
    }
}

// 0x801C5BD4
// Starts it again: lets the air out and hands it back to the movement part
void Struct_801C0A78::fn_801C5BD4() {
    unk790.fn_801B9A3C();
    fn_801C3A20(false);
    fn_801C66E0(false);
    fn_801CBB44()->fn_801B9280();
    unk68C.unkSet = false;
    unk790.fn_801B9A3C();
    unk66C = false;
    fn_clear(unk694);
    fn_801CA63C(false);
    fn_801C4A68();
    unk678 = 0.0f;
    unk67C.unkSet = false;
    fn_8019C114(fn_object(), Struct_80007C74(1.0f, 0.0f, 0.0f), Struct_80007C74(0.0f, 1.0f, 0.0f));
    fn_801C13B0();
    unk68.fn_8001D09C(0.01f);
    fn_801C12FC(1, false);
}

// 0x801C5D54
// Steps it while it's on the ground: pumping takes off, and the screen's edge pushes it on
void Struct_801C0A78::fn_801C5D54(float dt) {
    // NON-MATCHING: first draft
    Struct_800331EC* mover = fn_moverOf(fn_object());
    fn_801CBB44()->fn_801B8DF0();
    if (!mover->fn_vt104() && unk834 < 2.0f) {
        return;
    }
    if (fn_801C31D8()) {
        fn_801C4F1C(false);
    }
    bool jump = false;
    float across = fn_801C4BB8();
    if (across >= unk6D0.unk8) {
        jump = true;
    } else if (across >= unk6D0.unkC) {
        if (fn_vt48()) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0 && fn_pressed(pad, 0x51) && fn_801CA374()) {
                jump = true;
            }
        } else if (unk830 != 0 && unk830->fn_801BA270(1.2f) && unk830->fn_801BC8C8() && fn_801CA374()) {
            jump = true;
        }
    } else if (across < -0.25f && unk834 > 2.5f) {
        fn_801C59FC();
        return;
    }
    if (jump) {
        unk28 = 0.0f;
        unk30 = 0.0f;
        mover->fn_vt54(0);
        mover->fn_vtB0(0.0f);
        fn_801C12FC(0, false);
    } else {
        mover->fn_vt98(fn_801C6260());
        mover->fn_vt8C(&Struct_80007C74(1.0f, 0.0f, 0.0f));
        mover->fn_vt54(1);
        mover->fn_vt68(1);
        if (!fn_invincible()) {
            fn_setInvincible(1.0f);
        }
    }
}

// 0x801C6260
// Its running speed at the level's scale
float Struct_801C0A78::fn_801C6260() {
    Struct_80021F3C* level = fn_801CBB4C();
    return level != 0 ? unk144 * fn_gameIn(level)->unk54 : unk144;
}

// 0x801C62AC
// The top of the screen
Struct_8000DCDC Struct_801C0A78::fn_801C62AC() {
    return fn_gameIn(fn_801CBB4C())->fn_801BF344(4);
}

// 0x801C62F0
// The front of the screen
Struct_8000DCDC Struct_801C0A78::fn_801C62F0() {
    return fn_gameIn(fn_801CBB4C())->fn_801BF344(3);
}

// 0x801C6334
// The back of the screen
Struct_8000DCDC Struct_801C0A78::fn_801C6334() {
    return fn_gameIn(fn_801CBB4C())->fn_801BF344(2);
}

// 0x801C6378
// The level's camera object (0 if there's no level)
Struct_80021F3C* Struct_801C0A78::fn_801C6378() {
    Struct_80021F3C* level = fn_801CBB4C();
    return level != 0 ? fn_gameIn(level)->fn_801BCF10() : 0;
}

// 0x801C63B0
// Turns it by angle about one of its axes (0: across, 1: up, 2: forwards)
void Struct_801C0A78::fn_801C63B0(float angle, int axis) {
    // NON-MATCHING: first draft
    Struct_80104D88_Matrix m;
    m = fn_gameMatrix(fn_object()->unk6C->unk10);
    switch (axis) {
    case 0: {
        float s = sin(angle);
        float c = cos(angle);
        float u;
        u = m.unk0.unk10.x;
        m.unk0.unk10.x = u * c + m.unk0.unk20.x * s;
        m.unk0.unk20.x = u * -s + m.unk0.unk20.x * c;
        u = m.unk0.unk10.y;
        m.unk0.unk10.y = u * c + m.unk0.unk20.y * s;
        m.unk0.unk20.y = u * -s + m.unk0.unk20.y * c;
        u = m.unk0.unk10.z;
        m.unk0.unk10.z = u * c + m.unk0.unk20.z * s;
        m.unk0.unk20.z = u * -s + m.unk0.unk20.z * c;
        break;
    }
    case 1: {
        Struct_80007C74 pos = m.unk0.unk30;
        fn_vec(m.unk0.unk30) = lbl_804C0F60;
        float s = sin(angle);
        float c = cos(angle);
        float u;
        u = m.unk0.unk0.x;
        m.unk0.unk0.x = u * c + m.unk0.unk0.z * s;
        m.unk0.unk0.z = u * -s + m.unk0.unk0.z * c;
        u = m.unk0.unk10.x;
        m.unk0.unk10.x = u * c + m.unk0.unk10.z * s;
        m.unk0.unk10.z = u * -s + m.unk0.unk10.z * c;
        u = m.unk0.unk20.x;
        m.unk0.unk20.x = u * c + m.unk0.unk20.z * s;
        m.unk0.unk20.z = u * -s + m.unk0.unk20.z * c;
        u = m.unk0.unk30.x;
        m.unk0.unk30.x = u * c + m.unk0.unk30.z * s;
        m.unk0.unk30.z = u * -s + m.unk0.unk30.z * c;
        fn_vec(m.unk0.unk30) = pos;
        break;
    }
    case 2: {
        float s = sin(angle);
        float c = cos(angle);
        float r;
        r = m.unk0.unk0.x;
        m.unk0.unk0.x = r * c + m.unk0.unk10.x * s;
        m.unk0.unk10.x = r * -s + m.unk0.unk10.x * c;
        r = m.unk0.unk0.y;
        m.unk0.unk0.y = r * c + m.unk0.unk10.y * s;
        m.unk0.unk10.y = r * -s + m.unk0.unk10.y * c;
        r = m.unk0.unk0.z;
        m.unk0.unk0.z = r * c + m.unk0.unk10.z * s;
        m.unk0.unk10.z = r * -s + m.unk0.unk10.z * c;
        break;
    }
    }
    RwMatrixOptimize(&m.unk0, 0);
    fn_setFrame(fn_object(), &m.unk0);
}

// 0x801C66E0
// Starts it dying, or takes it out of dying
void Struct_801C0A78::fn_801C66E0(bool die) {
    if (die) {
        unk818.fn_801B8228();
        unk7E8.fn_801B8228();
    }
    unk880 = die ? 1 : 0;
    unk64C = 0.0f;
    unk85A = false;
    fn_801C24BC(fn_object(), false, 0, 0);
}

// 0x801C6764
// Its radius
float Struct_801C0A78::fn_801C6764() {
    return fn_801CBB44()->fn_801B8D74();
}

// 0x801C6788
// Moves it by its velocity, stopping at the level and the things in the way
void Struct_801C0A78::fn_801C6788(float dt) {
    // NON-MATCHING: first draft
    Struct_80009A94<Struct_80026CAC> list(unk65C);
    unk65C.fn_resize(0);
    Struct_80021F3C* obj = fn_object();
    if (obj->unk50->unk58 == 0 || obj->unk2C == 0 || obj->unk2C->unk14 == 0) {
        return;
    }
    if (obj->unk50 == 0) {
        return;
    }
    Struct_80007C74 change = unk610 - unk61C;
    if (!fn_isZero(unk634)) {
        unk628 += change - unk634;
        fn_clear(unk634);
    }
    unk61C = unk610;
    Struct_80007C74 from = fn_801CBB44()->fn_801B8DF0();
    Struct_80007C74 to = from + unk610 * dt;
    fn_801CBB44()->fn_801B8D74();
    if (fn_isZero(unk610)) {
        return;
    }
    unk784 = to - from;
    Struct_801C7A2C_Hit hit;
    Struct_801C496C_Optional<Struct_801C7A2C_Hit> best;
    float t = 1.0f;
    if ((unk880 == 0 || unk880 == 4) && fn_801C7060(&from, &to, &list, &hit) &&
        (hit.unk2C || hit.unk28 < t)) {
        t = hit.unk28;
        best.unk0 = hit;
        best.unkSet = true;
    }
    Struct_80007C74 p = from + unk784 * t;
    if (best.unkSet) {
        fn_801C93A8(&best.unk0);
        Struct_80007C74 back = -unk784;
        if (back.fn_lengthSq() >= 1.0e-4f) {
            fn_normalize(back);
            p += back * 0.01f;
        }
    }
    Struct_80007C74 delta = p - from;
    if (unk880 == 0) {
        delta.z = 0.0f;
    }
    fn_801C6DC4(&delta);
    if (unk89A) {
        float y = from.y - fn_801CBB44()->unkE8 + 0.25f;
        float ground = fn_gameIn(fn_801CBB4C())->fn_801BF47C(from.x, from.z);
        if (y < ground && !fn_801CA85C()) {
            unk66C = true;
        }
    }
}

// 0x801C6DC4
// Moves it by delta, keeping it on the screen
void Struct_801C0A78::fn_801C6DC4(Struct_80007C74* delta) {
    Struct_800331EC* mover = fn_moverOf(fn_object());
    if (mover == 0) {
        return;
    }
    if (unk880 == 0 && !unk689) {
        Struct_80007C74 mid = fn_801CBB44()->fn_801B8DF0();
        Struct_80007C74 a = mid + *delta + Struct_80007C74(0.1f, 0.2f, 0.0f);
        if (delta->x > 0.0f) {
            float e = fn_801C4DAC(a);
            if (e < 0.0f) {
                delta->x = fn_max(delta->x + e, 0.0f);
            }
            unk6C0 = 2;
        }
        if (delta->y > 0.0f) {
            float e = fn_801C4E20(a);
            if (e < 0.0f) {
                delta->y = fn_max(delta->y + e, 0.0f);
            }
        }
    }
    fn_push(mover, *delta);
}

// 0x801C7060
// What the sphere would hit going from `from` to `to`
bool Struct_801C0A78::fn_801C7060(const Struct_80007C74* from, const Struct_80007C74* to,
                                  const Struct_80009A94<Struct_80026CAC>* list,
                                  Struct_801C7A2C_Hit* result) {
    Struct_8001ED98* world = fn_object()->unk50->unk58;
    if (world == 0) {
        return false;
    }
    float r = fn_801CBB44()->fn_801B8D74();
    Struct_80009DAC* found = 0;
    if (world->fn_80014C88(r, from, 0x300, (unsigned int)fn_object()->unk60[0], &found)) {
        return fn_801C7174(r, from, found, list, result);
    }
    unsigned int skip = (unsigned int)fn_object()->unk60[0];
    Struct_8000A870 hit;
    if (world->fn_80015144(r, from, to, &hit, 0x300, skip)) {
        hit.unk1C = -1;
        hit.unk20 = 0;
        return fn_801C7A2C(from, &hit, list, result, 0);
    }
    return false;
}

// 0x801C7174
// Deals with the sphere already being inside something
bool Struct_801C0A78::fn_801C7174(float radius, const Struct_80007C74* from, Struct_80009DAC* found,
                                  const Struct_80009A94<Struct_80026CAC>* list,
                                  Struct_801C7A2C_Hit* result) {
    if (found == 0) {
        return false;
    }
    Struct_8000A870 hit;
    if (fn_ownerOf(found) != 0) {
        Struct_80007C74 d = fn_normalized(found->unk30 - *from);
        hit.unkC = *from + d * radius;
        hit.unk0 = -d;
    } else {
        hit.unkC = *from;
        hit.unkC.y -= radius;
        hit.unk0 = Struct_80007C74(0.0f, 1.0f, 0.0f);
    }
    hit.unk18 = 0.0f;
    hit.unk1C = -1;
    hit.unk20 = 0;
    hit.unk24 = found;
    bool in = false;
    bool r = fn_801C7A2C(from, &hit, list, result, &in);
    if (in) {
        return r;
    }
    return fn_801C73DC(&hit.unk0, result);
}

// 0x801C73DC
// Takes the part of its velocity into a surface out of it, and slides along it
bool Struct_801C0A78::fn_801C73DC(const Struct_80007C74* normal, Struct_801C7A2C_Hit* result) {
    float d = -fn_dot(unk610, *normal);
    if (d >= 0.0f) {
        float speed = sqrtf(unk610.fn_lengthSq());
        unk610 += *normal * d;
        if (sqrtf(unk610.fn_lengthSq()) > 1.0e-6f) {
            fn_normalize(unk610);
            unk610 *= speed;
        }
    }
    float len = sqrtf(unk784.fn_lengthSq());
    unk784 = *normal;
    fn_normalize(unk784);
    unk784 *= len;
    result->unk28 = 1.0f;
    result->unk2C = true;
    return true;
}

// 0x801C7A2C
// Fills in the result for something hit (sliding along it if it was already being touched)
bool Struct_801C0A78::fn_801C7A2C(const Struct_80007C74* from, const Struct_8000A870* hit,
                                  const Struct_80009A94<Struct_80026CAC>* list,
                                  Struct_801C7A2C_Hit* result, bool* found) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = 0;
    if (hit->unk24 != 0 && hit->unk24->unkC != 0) {
        o = hit->unk24->unkC->unk4;
    }
    float f;
    if (o != 0) {
        bool in = false;
        if (list->fn_find(o->unk58) != -1) {
            in = true;
        }
        if (found != 0) {
            *found = in;
        }
        if (!in) {
            result->unk0 = o;
            result->unk4 = hit->unkC;
            result->unk10 = hit->unk0;
            result->unk1C = *from;
            f = 0.95f * hit->unk18;
        } else {
            return fn_801C73DC(&hit->unk0, result);
        }
    } else {
        f = 0.95f * hit->unk18;
        if (!fn_801CA85C()) {
            unk66C = true;
        }
    }
    result->unk28 = f;
    result->unk2C = false;
    return true;
}

// How much faster a bump sends it off, limited by how much step it has left
static inline float fn_bounce(float speed, float mul, float add, float* left) {
    // NON-MATCHING: first draft
    float s = speed * mul + add;
    float d = s - speed;
    if (d > 0.0f) {
        if (d > *left) {
            d = *left;
        }
        s = speed + d;
        *left -= d;
    }
    return s;
}

// Starts a call of o's script function name, if it has one
static inline bool fn_beginEvent(Struct_80021F3C* o, const char* name) {
    // NON-MATCHING: first draft
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 && gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C())) {
        gmCallScript::Thread()->m_user = (int)o;
        return true;
    }
    return false;
}

// 0x801C7BB0
// Bounces it off an object, unless the object's script says not to
void Struct_801C0A78::fn_801C7BB0(Struct_80021F3C* other, const Struct_80007C74* point,
                                  Struct_80007C74* normal) {
    // NON-MATCHING: first draft
    normal->z = 0.0f;
    fn_normalize(*normal);
    Struct_80007C74 n = *normal;
    Struct_80007C74 before = unk610;
    float lengthSq = n.fn_lengthSq();
    float speedSq = before.fn_lengthSq();
    bool respond = true;
    if (fn_beginEvent(fn_object(), "OnObjectCollide")) {
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->unk24)->fn_8004724C());
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), &point->x));
        gmCallScript::AddParamFloat(sqrtf((before - unk610).fn_lengthSq()));
        int ret;
        gmCallScript::SetReturnInt(ret);
        gmCallScript::End();
        if (ret == 0) {
            respond = false;
        }
    }
    float newSpeed;
    if (respond) {
        newSpeed = fn_bounce(sqrtf(speedSq), unk6D0.unk18, unk6D0.unk14, &unk684);
    } else {
        newSpeed = fn_bounce(sqrtf(speedSq), 1.0f, 0.5f, &unk684);
    }
    float length = sqrtf(lengthSq);
    if (length == 0.0f) {
        n.x = n.y = n.z = 0.0f;
    } else {
        n *= 1.0f / length;
    }
    Struct_80007C74 v = n * newSpeed;
    fn_801C9868(&v, false);
    if (fn_dot(*normal, Struct_80007C74(0.0f, 1.0f, 0.0f)) >= 0.97f && fabsf(unk610.x) < 0.25f) {
        Struct_80007C74 push(0.25f - fabsf(unk610.x), 0.0f, 0.0f);
        if (unk610.x < 0.0f) {
            fn_801C9868(&push, false);
        } else {
            fn_801C9868(&push, false);
        }
    }
    if (respond && other->fn_vt44() == 0x40u) {
        Struct_80021F3C* level = fn_801CBB4C();
        if (level != 0 && fn_gameIn(level) != 0) {
            fn_gameIn(level)->fn_801BEC58(sqrtf(speedSq), other);
        }
    }
}

// 0x801C8740
// Bumps two characters off each other, and tells their scripts
void Struct_801C0A78::fn_801C8740(Struct_80021F3C* other, const Struct_80007C74* point,
                                  const Struct_80007C74* from, const Struct_80007C74* pos) {
    // NON-MATCHING: first draft
    if (other->unk2C == 0) {
        return;
    }
    Struct_801C0A78* p = static_cast<Struct_801C0A78*>(other->unk34);
    if (p == 0) {
        return;
    }
    Struct_80007C74 v = unk610;
    Struct_80007C74 ov = p->unk610;
    Struct_80007C74 dir = unk610;
    Struct_80007C74 odir = ov;
    fn_normalize(dir);
    fn_normalize(odir);
    Struct_80007C74 n = *pos - *from;
    fn_normalize(n);
    float s = sqrtf(unk610.fn_lengthSq());
    float os = sqrtf(p->unk610.fn_lengthSq());
    fn_801C9514(s, &n, &dir, p);
    Struct_80007C74 nn = -n;
    p->fn_801C9514(os, &nn, &odir, this);
    if (unk65C.fn_find(p->fn_object()->unk58) == -1) {
        unk65C.fn_80009A94(p->fn_object()->unk58);
    }
    if (p->unk65C.fn_find(fn_object()->unk58) == -1) {
        p->unk65C.fn_80009A94(fn_object()->unk58);
    }
    fn_801CD788(fn_object(), "OnPlayerCollide", p->fn_object(), *point, sqrtf((v - unk610).fn_lengthSq()));
    fn_801CD788(p->fn_object(), "OnPlayerCollide", fn_object(), *point, sqrtf((ov - p->unk610).fn_lengthSq()));
    if (unk830 != 0) {
        unk830->fn_801BC2DC(p);
    }
    if (p->unk830 != 0) {
        p->unk830->fn_801BC2DC(this);
    }
    if (unk874.fn_goOff()) {
        fn_801CD788(fn_object(), "OnPlayerCollideSoundActivate", p->fn_object(), *point,
                    sqrtf((v - unk610).fn_lengthSq()));
        if (p->unk874.unk8) {
            p->unk874.unk8 = false;
            p->unk874.unk0 = p->unk874.unk4;
        }
    }
}

// 0x801C93A8
// Deals with what it has hit, once a frame for each object
void Struct_801C0A78::fn_801C93A8(const Struct_801C7A2C_Hit* hit) {
    // NON-MATCHING: first draft
    if (hit->unk0 == 0) {
        return;
    }
    Struct_80026CAC h(hit->unk0);
    if (unk65C.fn_find(h) == -1) {
        unk65C.fn_80009A94(h);
    }
    if (hit->unk0->fn_vt44() == 0x61) {
        Struct_801B8A2C* p = static_cast<Struct_801B8A2C*>(hit->unk0);
        Struct_80007C74 mid = p->fn_801B8DF0();
        fn_801C8740(p, &hit->unk4, &hit->unk1C, &mid);
    } else {
        Struct_80007C74 n = hit->unk10;
        fn_801C7BB0(hit->unk0, &hit->unk4, &n);
    }
}

// 0x801C9514
// Shares a bump between it and another character
void Struct_801C0A78::fn_801C9514(float speed, const Struct_80007C74* n, const Struct_80007C74* dir,
                                  Struct_801C0A78* other) {
    // NON-MATCHING: first draft
    float d = fabsf(fn_dot(*n, *dir));
    Struct_80007C74 w = *n * d * speed;
    float len = sqrtf(w.fn_lengthSq());
    float s = len * unk6D0.unk20 + unk6D0.unk1C;
    float e = s - len;
    if (e > 0.0f) {
        if (e > unk684) {
            e = unk684;
        }
        s = len + e;
        unk684 -= e;
    }
    fn_normalize(w);
    w *= s;
    other->fn_801C9868(&w, false);
    Struct_80007C74 m(-w.x, -w.y, -w.z);
    fn_801C9868(&m, false);
}

// 0x801C9868
// Adds a push to its velocity while it's in the air, and shows the bump
void Struct_801C0A78::fn_801C9868(const Struct_80007C74* v, bool limit) {
    // NON-MATCHING: first draft
    if (unk659) {
        return;
    }
    Struct_80007C74 before = unk610;
    unk610 += *v;
    float speed = fn_length(unk610);
    if (limit && speed > fn_length(before) && speed > 1.0e-6f) {
        fn_normalize(unk610);
        unk610 *= fn_length(before);
    }
    if (sqrtf(unk610.fn_lengthSq()) > 15.0f) {
        fn_normalize(unk610);
        unk610 *= 15.0f;
    }
    float change = sqrtf((before - unk610).fn_lengthSq());
    if (fn_dot(*v, fn_object()->unk6C->unk10.unk20) < 0.0f) {
        fn_801CA0CC(change, 8);
    } else {
        fn_801CA0CC(change, 9);
    }
}

// 0x801CA0CC
// Plays a bump animation over the others, as strongly as the bump
void Struct_801C0A78::fn_801CA0CC(float speed, int anim) {
    const Struct_8001C9D4& s = unk39C[anim];
    float len = s.unk0 != 0 ? s.unk0->unk8 : 0.0f;
    if (unk678 > 0.0f) {
        float left = unk674 * (unk678 / len);
        unk674 = speed + left;
    } else {
        unk674 = speed;
    }
    unk678 = len;
    unk67C.unk0 = anim;
    unk67C.unkSet = true;
}

// 0x801CA12C
// The fastest it falls at the level's scale
float Struct_801C0A78::fn_801CA12C() {
    float v = unk6D0.unk3C[4];
    v *= fn_gameIn(fn_801CBB4C())->unk54;
    return v;
}

// 0x801CA170
// How high it floats above the ground with the air it has
float Struct_801C0A78::fn_801CA170() {
    if (unk66C) {
        return 0.0f;
    }
    float v = unk790.fn_801B9D68();
    if (v <= 0.05f) {
        if (!unk659) {
            return 0.05f;
        }
        return 0.0f;
    }
    float radius = fn_801CBB44()->fn_801B8D74();
    return v * (unk6D0.unk10 - radius) + radius;
}

// 0x801CA204
// How much it slows down this frame
float Struct_801C0A78::fn_801CA204(float dt) {
    // NON-MATCHING: first draft
    float a = unk6D0.unk3C[12];
    float s = 1.0f + unk790.fn_801B9D94() * (a - 1.0f);
    float k = unk6D0.unk3C[13];
    float base = unk6D0.unk3C[14];
    return s * (dt * (k * fn_length(unk610) + base));
}

// 0x801CA374
// Pumps the pants, if it's ready to be pumped
bool Struct_801C0A78::fn_801CA374() {
    // NON-MATCHING: first draft
    unk644 = 0.0f;
    if (unk640 > 0.0f) {
        return false;
    }
    if (fn_801CA85C()) {
        return false;
    }
    unk8A4 = 0.0f;
    unk640 = unk6D0.unk28;
    unk790.fn_801B9D44(fn_blend(1.2f, 0.8f, fn_801CCA9C()) * unk6D0.unk2C);
    unk6B0 = true;
    unk6B1 = false;
    if (unk659 && !fn_801CA85C()) {
        fn_801CA63C(true);
        Struct_80007C74 at = fn_object()->unk6C->unk10.unk20;
        fn_normalize(at);
        const Struct_80007C74& v = at * fn_moverOf(fn_object())->fn_vtAC();
        unk610 = v * 0.75f;
    } else if (!unk659 && unk650 && unk610.y < 0.0f) {
        unk610.y -= unk628.y;
        if (unk610.y > 0.0f) {
            unk610.y = 0.0f;
        }
    }
    fn_800DA790(fn_object(), "OnPump");
    return true;
}

// 0x801CA63C
// Takes off, or lands again
void Struct_801C0A78::fn_801CA63C(bool jumping) {
    if (unk6B2 == jumping) {
        return;
    }
    unk66C = false;
    fn_801C13B0();
    if (jumping) {
        unk6B4 = Struct_80007C74(1.0f, 0.0f, 0.0f);
    }
    unk6B2 = jumping;
    Struct_800331EC* mover = fn_moverOf(fn_object());
    Struct_8001DA18* anim = static_cast<Struct_8001DA18*>(fn_object()->unk30);
    if (jumping) {
        unk6B3 = false;
        if (anim != 0 && mover != 0) {
            unk68.fn_8001D09C(0.01f);
            anim->Struct_8001BF64::unk2C = 5;
            mover->fn_vt68(0x10);
        }
        unk610.y = unk6D0.unk3C[0];
    } else {
        if (!fn_801C31D8()) {
            unk790.fn_801B9A3C();
        }
        if (anim != 0 && mover != 0) {
            anim->Struct_8001BF64::unk2C = 0;
            mover->fn_vt6C(0x10);
        }
    }
}

// 0x801CA85C
// Whether it has taken off
bool Struct_801C0A78::fn_801CA85C() {
    return unk6B2;
}

// 0x801CA864
// Turns it towards dir by up to rate radians a second
void Struct_801C0A78::fn_801CA864(float dt, float rate, const Struct_80007C74* dir) {
    float turn = 1.0f;
    float tilt = 1.0f;
    Struct_80007C74 at = fn_object()->unk6C->unk10.unk20;
    float len = sqrtf(dir->x * dir->x + dir->z * dir->z);
    if (len > 0.05f) {
        float a = fn_8018D2C8(at.x, at.z, dir->x, dir->z);
        if (fabsf(a) > 0.15707964f) {
            if (a > 0.05f) {
                turn = -turn;
            }
            a = fn_limit(turn * (-rate * dt), -a, a);
            fn_801C63B0(a, 1);
        }
    }
    float atLen = sqrtf(at.x * at.x + at.z * at.z);
    float dirLen = sqrtf(dir->x * dir->x + dir->z * dir->z);
    float b = fn_8018D2C8(atLen, at.y, dirLen, dir->y);
    if (fabsf(b) > 0.15707964f) {
        if (fn_object()->unk6C->unk10.unk10.y < 0.0f) {
            tilt = -tilt;
        }
        b = fn_limit(tilt * (-rate * dt), -b, b);
        fn_801C63B0(b, 0);
    }
}

// 0x801CACEC
// Steps the flight it dies with: down, away from the screen, back on and round
void Struct_801C0A78::fn_801CACEC(float dt) {
    // NON-MATCHING: first draft
    Struct_80007C74 mid = fn_801CBB44()->fn_801B8DF0();
    unk790.fn_801B9DCC(0.0f);
    switch (unk880) {
    case 1: {
        Struct_8000DCDC top = fn_801C62AC();
        fn_801CA864(dt, 0.017453292f * unk6D0.unk3C[5], &Struct_80007C74(0.0f, 1.0f, 0.0f));
        float t;
        if (fn_planeCross(top, mid, Struct_80007C74(0.0f, 1.0f, 0.0f), &t) &&
            t < -fn_801CBB44()->fn_801B8D74()) {
            unk880++;
        }
        break;
    }
    case 2: {
        fn_801CA864(dt, 0.017453292f * unk6D0.unk3C[5], &Struct_80007C74(0.0f, 0.0f, -1.0f));
        float edge = -fabsf(unk6D0.unk3C[8]);
        if (fn_object()->unk6C->unk10.unk30.z < edge) {
            unk880++;
            unk884 = 0.0f;
            Struct_80007C74 pos(fn_object()->unk6C->unk10.unk30.x,
                                fn_object()->unk6C->unk10.unk30.y, edge);
            Struct_8000DCDC left = fn_801C6334();
            float t;
            if (fn_planeCross(left, pos, Struct_80007C74(-1.0f, 0.0f, 0.0f), &t)) {
                pos.x -= t;
                pos.x += unk6D0.unk3C[9];
                Struct_80021F3C* obj = fn_object();
                if (obj->unk50 != 0) {
                    Struct_80031DC8_Matrix m = obj->unk6C->unk10;
                    fn_vec(m.unk30) = pos;
                    obj->unk50->fn_8005F8B8(obj, obj->unk60[0], &m);
                }
            }
            unk790.fn_801B9A3C();
        }
        break;
    }
    case 3: {
        if (unk884 > 0.0f || fn_801C4E20(fn_801CBB44()->fn_801B8DF0()) > 1.2f) {
            unk884 += dt;
        }
        float f = unk884 * unk6D0.unk3C[10];
        if (f > 1.0f) {
            unk880++;
        } else {
            float a = 3.1415927f * (2.0f * f) + 4.712389f;
            float s = sin(a);
            float c = cos(a);
            fn_8019C114(fn_object(), Struct_80007C74(c, s, 0.0f), Struct_80007C74(-s, c, 0.0f));
        }
        break;
    }
    case 4:
        fn_801CA864(dt, 0.017453292f * unk6D0.unk3C[5], &Struct_80007C74(0.0f, -1.0f, 0.0f));
        if (unk66C) {
            unk880++;
        }
        break;
    case 5:
        fn_801C4F48(true);
        break;
    }
}

// 0x801CB24C
// Tells the scripts when it touches something of the level's
void Struct_801C0A78::fn_801CB24C() {
    // NON-MATCHING: first draft
    Struct_80021F3C* level = fn_801CBB4C();
    Struct_8005DF84* world = lbl_804E67C8;
    if (level == 0 || world == 0) {
        return;
    }
    bool touching = false;
    if (!fn_invincible()) {
        Struct_801BCA70* game = fn_gameIn(level);
        Struct_80007C74 mid = fn_801CBB44()->fn_801B8DF0();
        float r = fn_801CBB44()->fn_801B8D74();
        bool onGround = unk659;
        float half = 0.5f * r;
        for (unsigned int i = 0; i < game->unk3C.unk4; i++) {
            Struct_80021F3C* o = fn_getObject(game->unk3C.unk0[i]);
            if (o != 0 && o->unk2C != 0) {
                Struct_80009DAC* c = o->unk2C->unk14;
                if (o->unk38->unk30 == world->unk8) {
                    float radius = r;
                    if (onGround && c->unk48 == 1) {
                        radius = half;
                    }
                    if (c->fn_8000A5A4(&mid.x, 0, radius)) {
                        if (!unk89B) {
                            fn_801CDAB4(fn_object(), "OnEntityCollide", o);
                        }
                        touching = true;
                    }
                }
            }
        }
    }
    unk89B = touching;
}

// 0x801CB418
// Steers it, by its pad, by itself or by the scripts
void Struct_801C0A78::fn_801CB418(float dt) {
    // NON-MATCHING: first draft
    Struct_800331EC* mover = fn_moverOf(fn_object());
    if (mover == 0) {
        return;
    }
    if (unk880 != 0) {
        fn_801CACEC(dt);
    } else if (unk689) {
        if (unk888 && unk83C.x <= 0.1f) {
            unk83C.x = 0.1f;
        }
        if (fn_801C31D8()) {
            Struct_80007C74 d = unk83C * dt;
            fn_801C6DC4(&d);
        } else if (!fn_isZero(unk83C)) {
            mover->fn_vt98(fn_801C6260());
            mover->fn_vt8C(&Struct_80007C74(1.0f, 0.0f, 0.0f));
            mover->fn_vt54(1);
            mover->fn_vt68(1);
        }
    } else if (!unk68C.unkSet && !unk890) {
        if (!fn_isZero(unk6B4) && fn_801C31D8()) {
            Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
            float step = 0.017453292f * unk6D0.unk3C[16] * dt;
            Struct_80007C74 up(0.0f, 1.0f, 0.0f);
            Struct_80007C74 to = unk6B4;
            Struct_80007C74 at = m.unk20;
            if (fn_801B82DC(&m, &at, &to, &up, step)) {
                Struct_80007C74 side(-unk6B4.y, unk6B4.x, 0.0f);
                Struct_80007C74 top = m.unk10;
                if (fn_801B82DC(&m, &top, &side, &unk6B4, step)) {
                    fn_clear(unk6B4);
                }
            }
            RwMatrixOptimize(&m, 0);
            fn_setFrame(fn_object(), &m);
        }
        if (unk148 >= 0) {
            Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
            Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            if (pad != 0) {
                if (camera != 0) {
                    fn_801C2AD8(dt, camera, pad, mover);
                    if (fn_pressed(pad, 0x51)) {
                        fn_801CA374();
                    }
                    if (fn_held(pad, 0x52) || fn_held(pad, 0x53)) {
                        unk790.fn_801B9DCC(1.0f);
                    }
                }
            } else {
                mover->fn_vt54(0);
            }
        } else if (unk6CC <= 0.0f) {
            if (unk830 != 0) {
                if (unk6C8) {
                    fn_800C0580(mover);
                }
                fn_801CBBF0(dt);
                if (unk6C8) {
                    fn_800BFA38(mover, false, -1.0f);
                }
            }
        } else {
            unk6CC -= dt;
        }
    }
}

// 0x801CBB44
// The object as the player's object
Struct_801B8A2C* Struct_801C0A78::fn_801CBB44() {
    return static_cast<Struct_801B8A2C*>(Struct_80023F8C::unk4);
}

// 0x801CBB4C
// The level's object (looked up by name the first time)
Struct_80021F3C* Struct_801C0A78::fn_801CBB4C() {
    if (unk8AC.unk0 != 0) {
        Struct_80026CAC h = unk8AC;
        Struct_80021F3C* level = fn_getObject(h);
        if (level != 0) {
            return level;
        }
        return 0;
    } else if (unk6D0.unk38 != 0) {
        Struct_80021F3C* o = fn_object()->unk50->fn_8005E4E0(unk6D0.unk38);
        unk8AC = o->unk58;
        return o;
    }
    return 0;
}

// 0x801CBBF0
// Steers it when no pad does
void Struct_801C0A78::fn_801CBBF0(float dt) {
    if (unk830 != 0 && !unk689) {
        unk830->fn_801B9F40(dt);
        unk838 = 0.0f;
        if (unk830->unk54 && fn_801CA374()) {
            unk830->fn_801BA334();
        }
        if (fn_801C31D8() && !unk6B2) {
            fn_801C25EC(dt, unk830->unk60, -unk830->unk64);
            if (unk830->unk55) {
                unk790.fn_801B9DCC(1.0f);
            }
        }
        Struct_800331EC* mover = fn_moverOf(fn_object());
        if (mover != 0) {
            if (!fn_isZero(unk830->unk6C)) {
                mover->fn_vt98(unk6C4 * fn_801C6260());
                mover->fn_vt8C(&unk830->unk6C);
                mover->fn_vt68(1);
                mover->fn_vt54(1);
            } else if (unk830->unk78) {
                mover->fn_vt54(0);
            }
        }
    }
}

// 0x801CBF14
// Sets the animations' weights while it floats
void Struct_801C0A78::fn_801CBF14(float dt) {
    if (unk39C[3].unk0 != 0 && (unk39C[3].unk0 != 0 ? unk39C[3].unk0->unk28 : 0) != 0) {
        unk670 = &unk39C[3];
    }
    unk39C[3].fn_setWeight(1.0f);
    if (unk68C.unkSet) {
        Struct_8001C9D4* a = fn_801C496C();
        if (a != 0) {
            unk39C[3].fn_setWeight(-1.0f);
            float phase = 0.0f;
            if (fn_8019B028(a, &unk6B3, &phase)) {
                unk68C.unkSet = false;
                unk790.fn_801B9A3C();
                unk66C = false;
                fn_clear(unk694);
            } else if (phase < unk6D0.unk90[1]) {
                Struct_800331EC* mover = fn_moverOf(fn_object());
                if (mover != 0 && (a->unk0 != 0 ? a->unk0->unk8 : 0.0f) > 0.0f) {
                    float v = fn_clamp(unk694.x * unk6D0.unk90[3], -unk6D0.unk90[2], unk6D0.unk90[2]);
                    fn_push(mover, Struct_80007C74(v * dt, 0.0f, 0.0f));
                }
            }
        }
    } else {
        if (unk880 != 0) {
            if (unk659) {
                unk39C[0].fn_setWeight(-1.0f);
            } else {
                unk39C[3].fn_setWeight(-1.0f);
                unk39C[6].fn_setWeight(1.0f);
            }
        } else if (unk6B0) {
            unk39C[3].fn_setWeight(-1.0f);
            if (fn_8019B028(&unk39C[7], &unk6B1, 0)) {
                unk39C[7].fn_setWeight(1.0f);
                unk6B0 = false;
            }
        } else {
            if (unk864 > 0.2f) {
                unk39C[3].fn_setWeight(-1.0f);
                unk39C[4].fn_setWeight(unk864);
            } else if (unk864 < -0.2f) {
                unk39C[3].fn_setWeight(-1.0f);
                unk39C[5].fn_setWeight(-unk864);
            }
            unk864 = 0.0f;
        }
        if (unk678 > 0.0f && unk67C.unkSet) {
            unk39C[unk67C.unk0].fn_setWeight(fn_min(unk674 / unk6D0.unk24, 1.0f));
        }
    }
}

// 0x801CC1C4
// Plays the animations: floating, flying, or walking by how fast it goes
void Struct_801C0A78::fn_801CC1C4(float dt, Struct_800331EC* mover, Struct_8001DA18* anim) {
    // NON-MATCHING: first draft
    if (unk678 > 0.0f && (unk678 -= dt) <= 0.0f) {
        unk67C.unkSet = false;
    }
    if ((fn_801C31D8() && !unk6B2) || unk68C.unkSet) {
        fn_801CBF14(dt);
        return;
    }
    if (unk670 != 0) {
        unk68.fn_8001D71C(1.0f);
        unk670 = 0;
    }
    float speed = sqrtf(fn_801CBB44()->fn_801B9264().fn_lengthSq());
    float rate = 0.0f;
    if (0.0f < dt) {
        rate = speed / dt;
    }
    if (unk6B2) {
        if (fn_8019B028(&unk39C[10], &unk6B3, 0)) {
            unk39C[0].fn_setWeight(1.0f);
            fn_801CA63C(false);
        }
    } else if (unk68.fn_8001CF74(rate, &unk39C[0], &unk39C[1])) {
        if (rate > 0.01f) {
            unk39C[1].fn_setWeight(1.0f);
            unk39C[0].fn_setWeight(-1.0f);
            anim->fn_vt64(rate, 8);
        }
    } else if (!unk68.fn_8001CF74(rate, &unk39C[1], &unk39C[2])) {
        if (unk68.fn_8001CF74(rate, &unk39C[2], 0)) {
            anim->fn_vt64(rate, 0x10);
        }
    }
}

// 0x801CC6B0
// Knocks it spinning, or stops the spin
void Struct_801C0A78::fn_801CC6B0(bool on) {
    if (on == unk890) {
        return;
    }
    float speed = sqrtf(unk610.fn_lengthSq());
    if (speed > 1.0e-6f) {
        float len = 1.5f + sqrtf(unk610.fn_lengthSq());
        fn_normalize(unk610);
        const Struct_80007C74& w = -unk610 * len;
        fn_801C9868(&w, true);
    }
    unk890 = on;
    unk88C = 0.0f;
}

// 0x801CCA9C
// How hard the game is for it
float Struct_801C0A78::fn_801CCA9C() {
    return fn_800BF968(0, true, unk150);
}

// 0x801CCAC8
// Scripts: sets the velocity it moves at while they move it
int fn_801CCAC8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801C0A78* part = fn_playerOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, v, 0);
    part->unk83C = *v;
    return GM_OK;
}

// 0x801CCBBC
// Scripts: sets how full of air it is (0 to 1)
int fn_801CCBBC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_801C0A78* part = fn_playerOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    float f;
    switch (a_thread->ParamType(0)) {
    case GM_FLOAT:
        f = a_thread->Param(0).m_value.m_float;
        break;
    case GM_INT:
        f = a_thread->Param(0).m_value.m_int;
        break;
    default:
        return GM_EXCEPTION;
    }
    part->unk790.fn_801B9DAC(f);
    Struct_801B8A2C* o = part->fn_801CBB44();
    o->fn_801B905C(part->unk790.fn_801B9D94());
    return GM_OK;
}

// 0x801CCCE4
// Scripts: its velocity
int fn_801CCCE4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801C0A78* part = fn_playerOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->fn_801C31D8()) {
        gmVector3_Push(a_thread, &part->unk610.x);
    } else {
        Struct_80007C74 v = *fn_moverOf(part->fn_object())->fn_vtFC();
        gmVector3_Push(a_thread, &v.x);
    }
    return GM_OK;
}

// 0x801CCEB8
// Scripts: takes over its movement, or hands it back
int fn_801CCEB8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(value, 0);
    Struct_801C0A78* part = fn_playerOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk689 = value != 0;
    Struct_800331EC* mover = fn_moverOf(part->fn_object());
    if (mover != 0) {
        mover->fn_vt54(0);
    }
    fn_gameIn(part->fn_801CBB4C())->fn_801BF0A8();
    return GM_OK;
}

// 0x801CD038
// Scripts: whether it's on the ground
int fn_801CD038(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801C0A78* part = fn_playerOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->unk659 != 0);
    return GM_OK;
}

// 0x801CD124
// Scripts: the points a trigger's zone is worth
int fn_801CD124(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_801C0A78* part = fn_playerOf(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, trigger, 0);
    if (trigger == 0) {
        return GM_EXCEPTION;
    }
    Struct_8005DF84* world = part->fn_object()->unk50;
    if (world == 0) {
        return GM_EXCEPTION;
    }
    const char* s = static_cast<Struct_8004729C*>(trigger->unk24)
                        ->fn_800476D4(fn_801BE394(0).fn_80069074(), "");
    if (s == 0 || strlen(s) == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* o = world->fn_8005E4E0(s);
    if (o == 0) {
        return GM_EXCEPTION;
    }
    int n = static_cast<Struct_8004729C*>(o->unk24)->fn_80047610(lbl_804E5CF8, lbl_804E5D58);
    if (n <= 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(n);
    return GM_OK;
}

// The script functions
gmFunctionEntry lbl_8039E1E8[] = {
    {"IP_SetPantInflationAsProportion", fn_801CCBBC},
    {"IP_SetScriptedVelocity", fn_801CCAC8},
    {"IP_SetScriptedState", fn_801CCEB8},
    {"IP_GetPointZoneFromTrigger", fn_801CD124},
    {"IP_IsPlayerOnGround", fn_801CD038},
    {"IP_GetVelocity", fn_801CCCE4},
    {"IP_OnDebrisCollision", fn_801CD2F0},
    {"IP_IsInRunInSequence", fn_801CD398},
};

// 0x801CD2F0
// Script function: switches the part on
int fn_801CD2F0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801C0A78* p = fn_playerOf(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->fn_801CC6B0(true);
    return GM_OK;
}

// 0x801CD398
// Script function: whether the part's state is 1
int fn_801CD398(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_801C0A78* p = fn_playerOf(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    if (p->unk60C == 1) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801CD4B8
void fn_801CD4B8(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039E1E8, 8);
}

// 0x801CD4E8
// The part has no properties to set from text
bool Struct_801C0A78::fn_vt38(const char* name, const char* value) {
    return false;
}

// 0x801CDD34
Struct_8001C9D4* Struct_801C0A78::fn_vt54(int* count) {
    *count = 13;
    return unk39C;
}
