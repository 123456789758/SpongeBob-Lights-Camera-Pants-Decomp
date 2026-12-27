// Inflatable Pants: The air's last accessors, and what steers the inflating character when no pad
// does: it looks ahead to the level's next gate, picks a hole through it (getting it wrong now and
// then, depending on its skill), and works the pump, the valve and the stick to get there without
// hitting the ground or anything else. The file name and the names in it are made up.
#include "game/minigames/goolagoon/inflatablepants/unk_801B9DD4.h"
#include "game/players/unk_800BE874.h"
#include "game/util/unk_8019B028.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801B88D0.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801B8A2C.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801BCAB8.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801C0A78.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include <math.h>
#include <stdlib.h>

// 0x80007C74 (the out-of-line copy)
inline Struct_80007C74::Struct_80007C74() {
}

// The larger of the two
static inline float fn_max(const float& a, const float& b) {
    return a > b ? a : b;
}

// Makes v a unit vector (zero if it has no length)
static inline void fn_normalize(Struct_80007C74* v) {
    float len = sqrtf(v->fn_lengthSq());
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        *v *= 1.0f / len;
    }
}

// Adds dt to *t: true (starting again) once it's over wait
static inline bool fn_elapsed(float& t, float dt, float wait) {
    bool elapsed = false;
    t += dt;
    if (t > wait) {
        t = 0.0f;
        elapsed = true;
    }
    return elapsed;
}

// A number from o's script (def if it has none)
static inline float fn_scriptNumber(Struct_80021F3C* o, const char* key, const float& def) {
    return o->unk24->fn_8004766C(key, def);
}

// 0x801B9DD4
Struct_801B9DD4::Struct_801B9DD4() : unk20(false) {
    unk44 = 100.0f;
    unk48 = 100.0f;
    unk94 = 0.0f;
    unk4 = 0;
    unk24 = 0.0f;
    unk4C = 0.0f;
    unk3C = 0.0f;
    unk28 = 0.0f;
    unk2C = false;
    unk30 = 3.4028235e38f;
    unk79 = false;
    unk7C = 100.0f;
    unk68 = 0.0f;
    fn_801B9F24();
    unk60 = 0.0f;
    unk64 = 0.0f;
    fn_801BA358();
    unkA4.unk0 = 0;
    unk50.unk0 = 0;
    unk9C = 0.0f;
    unk78 = false;
    unk80 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk34 = 0.0f;
    unk38 = 0.0f;
    unkA0 = 0;
    unk40 = true;
}

// 0x801B9EC4
void Struct_801B9DD4::fn_801B9EC4(const Struct_80026CAC* h) {
    unkA4 = *h;
}

// 0x801B9ED0
void Struct_801B9DD4::fn_801B9ED0() {
    fn_801B9EF4(1);
}

// 0x801B9EF4
inline void Struct_801B9DD4::fn_801B9EF4(int state) {
    if (unk4 != state) {
        switch (unk4) {
        case 2:
            unk50.unk0 = 0;
            break;
        }
        unk4 = state;
        unk24 = 0.0f;
    }
}

// 0x801B9F24
inline void Struct_801B9DD4::fn_801B9F24() {
    unk54 = false;
    unk55 = false;
    unk58 = 0.0f;
    unk5C = 0.0f;
}

// 0x801B9F40
void Struct_801B9DD4::fn_801B9F40(float dt) {
    if (fn_8019B74C(fn_801BC8F0(), 0.2f)) {
        fn_801B9F24();
    }
    unk78 = true;
    unk6C = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk24 += dt;
    unk34 += dt;
    unk38 += dt;
    unk28 += dt;
    unk7C += dt;
    fn_800FCFA0(&unk68, fn_801BC9CC()->unk838, 1.0f);
    unk44 += dt;
    unk48 += dt;
    fn_801BA370(dt);

    if (fn_801BC9CC()->fn_801C31D8()) {
        if (unk4 == 1) {
            if (fn_elapsed(unk9C, dt, fn_lerp(2.0f, 0.2f, fn_801BC8F0()))) {
                if (!fn_801BC1D0()) {
                    if (fn_8019B74C(fn_max(0.5f, fn_801BC8F0()), 0.0f)) {
                        fn_801BBD98();
                    }
                } else {
                    fn_801BBD98();
                }
            }
        }
        fn_801BC1CC();
        fn_801BA7E8(dt);
    } else if (fn_801BA270(1.2f)) {
        fn_801BA3B4(2, 3);
    } else {
        unk78 = false;
        unk3C += dt;
        Struct_801B8A2C* o = fn_801BC978();
        if (o->unk28 != 0 && (unk3C > 1.0f || o->unk28->fn_vt50() == 0)) {
            unk3C = 0.0f;
            if (fn_801BC9CC()->fn_801C4D50() >= 1.5f) {
                unk6C = Struct_80007C74(1.0f, 0.0f, 0.0f);
            } else {
                unk6C = Struct_80007C74(-1.0f, 0.0f, 0.0f);
            }
        }
    }

    if (fn_801BC9CC()->unk678 > 0.0f && fn_801BC8A0()) {
        unk58 = unk5C = 0.0f;
        unk54 = unk55 = false;
    }
    if (unk94 > 0.0f) {
        unk58 = -1.0f;
        unk94 -= dt;
    }
    float step = 10.0f * dt;
    fn_800FCFA0(&unk60, unk58, step);
    fn_800FCFA0(&unk64, unk5C, step);
    if (unk78) {
        unk3C = 0.0f;
    }
}

// 0x801BA270
bool Struct_801B9DD4::fn_801BA270(float f) {
    Struct_80007C74 p = fn_801BC2A0();
    float lo = p.x - f;
    float hi = p.x + f;
    Struct_801BCA70* level = fn_801BC950();
    for (unsigned int i = 0; i < level->unk7C.unk4; i++) {
        float x = level->unk7C.unk0[i].unk0.x;
        if (x >= lo && x <= hi) {
            return false;
        }
        if (x > hi) {
            return true;
        }
    }
    return true;
}

// (its only call is inlined, so it isn't in the game on its own; the name is ours)
bool Struct_801B9DD4::fn_wallFar() {
    return fn_801BC9CC()->fn_801C4BB8() >= 0.5f;
}

// 0x801BA334
void Struct_801B9DD4::fn_801BA334() {
    if (unk8C != 0 && unk98 > 0) {
        unk98--;
    }
}

// 0x801BA358
void Struct_801B9DD4::fn_801BA358() {
    unk8C = 0;
    unk90 = 0.0f;
    unk98 = 0;
}

// 0x801BA370
void Struct_801B9DD4::fn_801BA370(float dt) {
    if (unk8C != 0) {
        unk90 += dt;
        if (unk90 >= 0.7f) {
            unk8C = 0;
            unk90 = 0.0f;
            unk98 = 0;
        }
    }
}

// 0x801BA3B4
inline void Struct_801B9DD4::fn_801BA3B4(int a, int b) {
    float air;
    float t;
    float held;
    t = fn_801BC9CC()->unk64C;
    if (t > fn_scriptNumber(fn_801BC978(), "m_pantBlowoutTime", 0.0f) - 1.0f) {
        held = fn_801BC9CC()->unk6D0.unk2C;
        air = fn_801BC9CC()->unk790.fn_amount();
        if (air + held >= fn_801BC9CC()->unk790.fn_801B9CE0() && fn_801BC8C8()) {
            return;
        }
    }
    unk54 = true;
}

// The room o is in
static inline Struct_8005DF84* fn_roomOf(const Struct_80021F3C* o) {
    return o->unk50;
}

// 0x801BA480
// Looks for things in the way, and steers round them
void Struct_801B9DD4::fn_801BA480(float dt) {
    Struct_801B8A2C* me = fn_801BC978();
    Struct_8005DF84* world = fn_roomOf(me);
    Struct_80007C74 pos = fn_801BC2A0();
    float radius = 0.5f + me->fn_801B8D74();
    Struct_80007C74 ahead = fn_801BBCB0(0.35f);
    Struct_801BCA70* level = fn_801BC950();
    if (unk79) {
        unk79 = false;
        radius += 1.0f;
    }
    for (unsigned int i = 0; i < level->unk3C.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(level->unk3C.unk0[i]);
        if (o != 0 && o->unk2C != 0 && o->unk2C->unk14 != 0 &&
            static_cast<unsigned int>(o->unk38->unk30) == world->unk8) {
            Struct_8000A870 hit;
            if (o->unk2C->unk14->fn_8000A5C4(&pos, &ahead, &hit, radius) ||
                o->unk2C->unk14->fn_8000A5A4(&pos.x, 0, radius)) {
                unk79 = true;
                unk7C = 0.0f;
                float x = o->unk2C->unk14->unk30.x;
                if (pos.y > o->unk2C->unk14->unk30.y || unk2C) {
                    unk5C = 1.0f;
                    fn_801BA3B4(2, 3);
                } else if (!unk2C) {
                    unk5C = -1.0f;
                    unk55 = true;
                }
                if (unk44 > 1.2f && unk48 > 1.0f) {
                    if (pos.x < x) {
                        if (fn_wallFar()) {
                            unk55 = false;
                            if (hit.unk18 <= 0.5f) {
                                fn_801BBC78();
                            } else {
                                unk58 = -1.0f;
                            }
                        } else {
                            unk58 = 0.0f;
                        }
                    } else {
                        if (!unk2C && unk5C < 0.0f) {
                            unk55 = true;
                        }
                        unk58 = 1.0f;
                    }
                }
            }
        }
    }
}

// 0x801BA7E8
// Works the pump, the valve and the stick for this step
void Struct_801B9DD4::fn_801BA7E8(float dt) {
    if (fn_801BC1D0()) {
        fn_801BAEBC();
    } else if (fn_801BC8C8()) {
        fn_801BA3B4(2, 3);
        unk55 = true;
    }

    if (unk34 > 0.5f) {
        unk34 = 0.0f;
        unk40 = fn_8019B74C(fn_801BC8F0(), 0.1f);
    }
    if (unk40) {
        float d = fn_801BC9CC()->fn_801C4BB8();
        if (d < fn_randRange(0.1f, 0.3f)) {
            if (d < 0.1f) {
                unk58 = 1.0f;
            } else {
                unk58 = fn_max(unk58, 0.5f);
            }
        }
    }
    if (!fn_801BC1D0() && fn_801BC9CC()->unk790.fn_801B9D68() < 0.2f) {
        fn_801BA3B4(2, 3);
    }

    Struct_80007C74 ahead = fn_801BBCB0(0.5f);
    Struct_80007C74 pos = fn_801BC2A0();
    Struct_80007C74 low = ahead.y < pos.y ? ahead : pos;
    float height = 3.4028235e38f;
    if (unk44 < 0.4f) {
        unk2C = false;
    } else if (unk28 >= 0.1f || low.y < unk30 - 0.1f) {
        unk28 = 0.0f;
        unk30 = low.y;
        float ground = fn_801BC950()->fn_801BF47C(low.x, low.z);
        if (low.y - 1.3f < ground) {
            height = low.y - ground;
            unk2C = true;
            fn_801BAEB0(0.0f, 1.0f);
        } else {
            unk2C = false;
        }
    }
    if (unk2C) {
        unk5C = 1.0f;
        if (height < 1.0f) {
            fn_801BA3B4(2, 3);
        }
        unk55 = false;
    }
    if (fn_801BC8C8()) {
        fn_801BA480(dt);
    }

    if (!unk55 && unk20 && fn_801BC9CC()->unk648 && unk5C > 0.0f && fn_801BC8C8()) {
        Struct_80007C74 p = fn_801BC2A0();
        Struct_80007C74 goal = unk8.unk4;
        if (!(goal.y < p.y - 0.5f) || !(goal.x > p.x + 0.5f)) {
            fn_801BA3B4(2, 3);
            unk5C = -1.0f;
        }
    }

    if (unk38 > 2.0f) {
        if (unkA0 != 0) {
            if (unk38 > 2.0f + fn_lerp(2.0f, 0.5f, fn_801BC8F0())) {
                unkA0 = 0;
                unk38 = 0.0f;
            } else if (unkA0 == 1) {
                unk55 = true;
            } else if (unkA0 == 2) {
                fn_801BA3B4(2, 3);
            }
        } else if (fn_8019B71C(fn_801BC8F0(), 0.3f)) {
            if (rand() % 2 == 0) {
                unkA0 = 1;
            } else {
                unkA0 = 2;
            }
        }
    }
}

// 0x801BAEB0
inline void Struct_801B9DD4::fn_801BAEB0(float x, float y) {
    unk60 = x;
    unk64 = y;
}

// 0x801BAEBC
// Heads for the target
void Struct_801B9DD4::fn_801BAEBC() {
    if (!unk20) {
        return;
    }
    if (fn_8019B71C(fn_801BC8F0(), 0.2f)) {
        return;
    }
    Struct_801C0A78* part = fn_801BC9CC();
    Struct_80007C74 target = unk8.unk4;
    Struct_80007C74 pos = fn_801BC2A0();
    if (unk4 == 1 && (unk80.x * (target.x - pos.x) < 0.0f || fabsf(target.x - pos.x) < 0.2f)) {
        unk48 = 0.0f;
        fn_801BC1D8();
        return;
    }
    fn_801BB1CC(&pos, &Struct_80007C74(target));
    fn_801BB9E8(&pos, &target);
    if (fn_801BBC94()) {
        if (unk4 == 1 && unk58 == 0.0f && unk5C == 0.0f) {
            fn_801BC1D8();
            return;
        }
        unk58 *= fn_randRange(0.0f, 1.0f);
        unk5C *= fn_randRange(0.0f, 1.0f);
    }
    if (part->fn_801C4D50() < 1.5f && target.x > pos.x) {
        unk55 = false;
    }
    if (fn_801BC9CC()->unk790.fn_801B9D68() < 0.1f && unk5C > 0.0f && fn_801BC8C8()) {
        fn_801BA3B4(2, 3);
        if (fn_801BC9CC()->unk610.y < 1.0f) {
            unk5C = 1.0f;
        }
    }
}

// 0x801BB1CC
void Struct_801B9DD4::fn_801BB1CC(const Struct_80007C74* pos, Struct_80007C74* target) {
    target->y += 0.6f;
    Struct_801C0A78* part = fn_801BC9CC();
    float climb = part->unk6D0.unk3C[18];
    float err = unk68;
    float dy = target->y - pos->y;
    float want = 5.0f * (dy * dy);
    if (dy < 0.0f) {
        want = -fabsf(want);
    }
    err += 2.0f * part->unk610.y / 0.5f;
    float diff = want - err;

    if (fn_8019B74C(fn_801BC8F0(), 0.5f)) {
        if (diff > 1.5f * climb) {
            fn_801BA3B4(2, 3);
        } else if (diff < 1.8f * -climb) {
            Struct_80007C74 to(target->x - pos->x, target->y - pos->y, 0.0f);
            fn_normalize(&to);
            Struct_80007C74 vel = part->unk610;
            fn_normalize(&vel);
            if (fn_dot(vel, to) < 0.8f) {
                unk58 = -0.01f;
            }
            unk55 = true;
        }
        unk5C = fn_clamp(diff / climb, -1.0f, 1.0f);
    }

    Struct_80007C74 to(target->x - pos->x, target->y - pos->y, 0.0f);
    fn_normalize(&to);
    Struct_80007C74 level;
    if (part->unk790.fn_801B9D68() < 0.6f) {
        level.x = 1.0f;
        level.y = -0.3f;
        level.z = 0.0f;
    } else {
        level.x = 1.0f;
        level.y = -0.1f;
        level.z = 0.0f;
    }
    fn_normalize(&level);
    if (!unk2C && !fn_801BBC94() && to.y < 0.0f && fn_dot(to, level) >= 0.9f) {
        if (part->unk790.fn_801B9D68() > 0.3f) {
            unk58 = 1.0f;
            unk55 = true;
        } else if (fabsf(pos->x - target->x) > 2.5f && target->y > pos->y) {
            if (!unk54) {
                unk5C = -1.0f;
            }
            fn_801BA3B4(2, 3);
        }
    }
}

// 0x801BB9E8
// Holds back or presses on, and checks what's ahead isn't blocked
void Struct_801B9DD4::fn_801BB9E8(const Struct_80007C74* pos, const Struct_80007C74* target) {
    Struct_801C0A78* part = fn_801BC9CC();
    float dy = fabsf(pos->y - target->y);
    Struct_80007C74 ahead = fn_801BBCB0(0.3f);
    float margin = 0.25f;
    if (dy > 0.6f) {
        margin = 1.0f;
    }
    if (unk58 == 0.0f && fn_8019B74C(fn_801BC8F0(), 0.2f)) {
        if (target->x - margin > ahead.x || target->x > pos->x) {
            if (dy < 0.8f) {
                unk58 = 1.0f;
            }
        } else {
            float past = 2.0f * margin + target->x;
            if (past < ahead.x && past < pos->x) {
                unk58 = -1.0f;
            }
        }
    }
    if (unk55 && part->unk790.fn_801B9D68() > 0.2f && unk58 <= 0.0f) {
        Struct_8001ED98* level = fn_801BC978()->unk50->unk58;
        float radius = 0.75f * fn_801BC978()->fn_801B8D74();
        Struct_8000A870 hit;
        if (level->fn_80015144(radius, pos, &ahead, &hit, 0x200,
                               reinterpret_cast<unsigned int>(fn_801BC978()->unk60[0]))) {
            unk58 = -0.05f;
        }
    }
    if (unk4 == 1 && dy > 0.5f && target->x < 2.8f + pos->x) {
        Struct_8001ED98* level = fn_801BC978()->unk50->unk58;
        Struct_80007C74 p = ahead + Struct_80007C74(0.2f, 0.0f, 0.0f);
        float radius = 0.75f * fn_801BC978()->fn_801B8D74();
        Struct_8000A870 hit;
        if (level->fn_80015144(radius, pos, &p, &hit, 0x200,
                               reinterpret_cast<unsigned int>(fn_801BC978()->unk60[0]))) {
            fn_801BBC78();
            unk44 = 0.0f;
        }
    }
}

// 0x801BBC78
void Struct_801B9DD4::fn_801BBC78() {
    unk94 = 0.15f;
    fn_801BAEB0(-1.0f, unk5C);
}

// 0x801BBC94
bool Struct_801B9DD4::fn_801BBC94() {
    return unk20 ? unk8.unk10 : false;
}

// 0x801BBCB0
inline Struct_80007C74 Struct_801B9DD4::fn_801BBCB0(float t) {
    Struct_80007C74 v = fn_801BC9CC()->unk610;
    float accel = fn_801BC9CC()->unk838;
    v.y += 0.5f * (accel * t);
    return fn_801BC978()->fn_801B8DF0() + v * t;
}

// 0x801BBD98
// Picks the next gate and a hole through it
void Struct_801B9DD4::fn_801BBD98() {
    int index = -1;
    Struct_801BC324_Gate* gate = fn_801BC7A4(&index);
    if (gate != 0 && index == 0 && fn_801BC9CC()->fn_801C4DAC(gate->unk0) < -1.0f) {
        gate = 0;
    }
    if (gate != 0) {
        Struct_80007C74 ahead = fn_801BBCB0(0.3f);
        const Struct_80007C74 pos = fn_801BC2A0();
        Struct_80007C74 from = ahead;
        if (fn_801BC8C8() && fabsf(gate->unk0.x - pos.x) < 1.0f) {
            from = pos;
            if (unk20 && fabsf(unk8.unk4.y - pos.y) < 2.0f && unk8.unk14 == gate) {
                return;
            }
        }

        Struct_801BC324_Target t = fn_801BC324(from, gate);
        if (fn_801BC8A0()) {
            // Slipping up: aim short of the one after the gate before
            float d = fn_801BC9CC()->fn_801C4DAC(t.unk4);
            if (((fn_8019B71C(fn_801BC8F0(), 0.1f) && d < fn_801BC9CC()->unk6D0.unk34) || d <= 0.0f) && index > 0) {
                index--;
                Struct_801BCA70* level = fn_801BC950();
                if (index < static_cast<int>(level->unk7C.unk4)) {
                    Struct_80007C74 old = t.unk4;
                    t = fn_801BC324(pos, &level->unk7C.unk0[index]);
                    Struct_80007C74 delta = old - t.unk4;
                    float amount = fn_randRange(0.5f, 1.0f);
                    t.unk10 = true;
                    t.unk4 = t.unk4 + delta * amount;
                }
            }
        }
        float err = 1.0f - fn_801BC8F0();
        t.unk4.x += fn_randRange(-1.5f * err, 1.5f * err);
        t.unk4.y += fn_randRange(-0.8f * err, 0.8f * err);
        if (t.unk0 != 0) {
            fn_801BC1F8(&t);
        }
    } else {
        fn_801BC1D8();
    }
}

// 0x801BC1CC
void Struct_801B9DD4::fn_801BC1CC() {
}

// 0x801BC1D0
bool Struct_801B9DD4::fn_801BC1D0() {
    return unk20;
}

// 0x801BC1D8
void Struct_801B9DD4::fn_801BC1D8() {
    if (unk20) {
        unk20 = false;
        unk9C = 2.0f;
    }
}

// 0x801BC1F8
void Struct_801B9DD4::fn_801BC1F8(const Struct_801BC324_Target* t) {
    Struct_80007C74 pos = fn_801BC2A0();
    // (the position is read here through a type that isn't const, and again for the copy below)
    Struct_80007C74& at = const_cast<Struct_80007C74&>(t->unk4);
    unk80 = Struct_80007C74(at.x - pos.x, at.y - pos.y, at.z - pos.z);
    unk8 = *t;
    unk20 = true;
}

// 0x801BC2A0
Struct_80007C74 Struct_801B9DD4::fn_801BC2A0() {
    return fn_801BC978()->fn_801B8DF0();
}

// 0x801BC2DC
void Struct_801B9DD4::fn_801BC2DC(Struct_801C0A78* other) {
    if (unk50 == other->fn_object()->unk58) {
        fn_801B9EF4(1);
    }
}

// 0x801BC324
Struct_801BC324_Target Struct_801B9DD4::fn_801BC324(const Struct_80007C74& from,
                                                    Struct_801BC324_Gate* gate) {
    Struct_801BC324_Target t;
    t.unk14 = gate;
    if (gate->unk14.unk4 == 0) {
        return t;
    }
    Struct_80007C74 centre = fn_getObject(gate->unk24)->unk6C->unk10.pos;
    bool noFirst = false;
    bool noLast = false;
    if (fn_801BC9CC()->fn_801C4E20(centre) < 1.3f && fn_801BC8C8()) {
        noFirst = true;
    }
    Struct_80007C74 over = fn_801BC760(&gate->unk14.unk0[gate->unk14.unk4 - 1], -gate->unkC);
    // (from the ground)
    float bottom = centre.y - gate->unk10;
    if (over.y > 2.5f + bottom) {
        over.y -= 0.8f;
    }
    if (over.y < 1.6f + bottom && fn_801BC8C8()) {
        noLast = true;
    }
    if (unk7C < 2.0f && (gate->unk14.unk4 > 1 || !noFirst)) {
        noLast = true;
    }

    bool lowest = false;
    if (fn_801BC8A0()) {
        // Any of them
        unsigned int r = rand() % (gate->fn_count() + 1);
        if (noFirst && r == 0) {
            r++;
        }
        if (noLast && r >= gate->unk14.unk4) {
            r--;
        }
        if (r < gate->unk14.unk4) {
            lowest = r == 0;
            t.unk0 = 1;
            t.unk4 = fn_801BC760(&gate->unk14.unk0[r], gate->unkC);
        } else {
            t.fn_set(over);
        }
    } else {
        // The hole nearest its height
        unsigned int count = gate->fn_count();
        for (unsigned int i = 0; i < count; i++) {
            if (noFirst && i == 0) {
                continue;
            }
            Struct_80007C74 p = fn_801BC760(&gate->unk14.unk0[i], gate->unkC);
            if (t.unk0 == 0 || fabsf(from.y - p.y) <= fabsf(from.y - t.unk4.y)) {
                lowest = i == 0;
                t.fn_set(p);
            }
        }
        if (!noLast && (t.unk0 == 0 || fabsf(from.y - over.y) <= fabsf(from.y - t.unk4.y))) {
            lowest = false;
            t.fn_set(over);
        }
    }

    if (lowest) {
        // Keep clear of the ground
        float radius = fn_801BC978()->fn_801B8D74();
        float lift = 0.6f;
        float margin = 0.2f + radius;
        const Struct_80007C74& p = centre + Struct_80007C74(0.0f, lift, 0.0f);
        float d = fn_801BC9CC()->fn_801C4E20(p);
        if (d < margin) {
            lift = margin - d;
        }
        if (lift > 0.0f) {
            t.unk4.y += lift;
        }
    }
    return t;
}

// 0x801BC760
// The top (f above 0) or bottom of a hole, raised by half of f
Struct_80007C74 fn_801BC760(const Struct_801BC760_Point* p, float f) {
    float x = p->unk0.x;
    float y = p->unk0.y;
    float z = p->unk0.z;
    if (f > 0.0f) {
        y += p->unkC;
    } else {
        y += p->unk10;
    }
    y += 0.5f * f;
    return Struct_80007C74(x, y, z);
}

// 0x801BC7A4
Struct_801BC324_Gate* Struct_801B9DD4::fn_801BC7A4(int* index) {
    if (fn_801BC950() == 0) {
        return 0;
    }
    Struct_801BCA70* level = fn_801BC950();
    float x = fn_801BC978()->fn_801B8DF0().x;
    int found = -1;
    for (unsigned int i = fn_801BC950()->fn_firstNet(); i < level->unk7C.unk4; i++) {
        if (level->unk7C.unk0[i].unk0.x > x) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        return 0;
    }
    if (index != 0) {
        *index = found;
    }
    return &level->unk7C.unk0[found];
}

// 0x801BC8A0
bool Struct_801B9DD4::fn_801BC8A0() {
    return fn_8019B71C(fn_801BC8F0(), 0.0f);
}

// 0x801BC8C8
bool Struct_801B9DD4::fn_801BC8C8() {
    return fn_8019B74C(fn_801BC8F0(), 0.0f);
}

// 0x801BC8F0
float Struct_801B9DD4::fn_801BC8F0() {
    float skill = fn_801BC9CC()->fn_801CCA9C();
    if (skill >= 0.95f) {
        skill = 1.0f;
    }
    return fn_clamp(skill, 0.0f, 1.0f);
}

// 0x801BC950
Struct_801BCA70* Struct_801B9DD4::fn_801BC950() {
    return static_cast<Struct_801B88D0*>(fn_801BC9CC()->fn_801CBB4C())->fn_801B8A0C();
}

// 0x801BC978
inline Struct_801B8A2C* Struct_801B9DD4::fn_801BC978() const {
    Struct_80026CAC h = unkA4;
    Struct_80021F3C* o = fn_getObject(h);
    return o != 0 ? static_cast<Struct_801B8A2C*>(o) : 0;
}

// 0x801BC9CC
Struct_801C0A78* Struct_801B9DD4::fn_801BC9CC() const {
    return fn_801BC978() != 0 ? static_cast<Struct_801C0A78*>(fn_801BC978()->unk34) : 0;
}
