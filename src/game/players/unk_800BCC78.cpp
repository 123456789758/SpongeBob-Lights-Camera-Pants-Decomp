// The file name is made up (the original's isn't known).
// The rest of the wind object (its functions, SetWind and GetWind, are registered here), and the
// mode part of the second player object type: a creature that stands about, or patrols from
// waypoint to waypoint of a grid (found by name) with a state (Normal, Patrol), a range and a
// beam radius it avoids things within, and idle, walk, run and turn animations picked by how fast it
// is going. The names are made up.
#include "game/players/unk_800BCC78.h"
#include "game/objects/unk_800BA4D4.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/world/unk_800604C0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_800A61E8.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <new>

int stricmp(const char* a, const char* b);

inline Struct_80007C74::Struct_80007C74() {}

// Makes out v as a unit vector (0 stays 0)
static inline void fn_setUnit(Struct_80007C74& out, const Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        out.x = out.y = out.z = 0.0f;
    } else {
        float s = 1.0f / len;
        out.x = v.x * s;
        out.y = v.y * s;
        out.z = v.z * s;
    }
}

// Copies v
static inline void fn_copy(Struct_80007C74* out, const RwV3d* v) {
    out->x = v->x;
    out->y = v->y;
    out->z = v->z;
}

// Copies where a waypoint is
static inline void fn_copyPoint(Struct_80007C74* out, const Struct_80062440_Point& p) {
    out->x = p.unk0;
    out->y = p.unk4;
    out->z = p.unk8;
}

// Sends mover to the grid's waypoint next, if there is one
static inline void fn_goTo(Struct_800BE6B4* part, Struct_80062440* grid, unsigned int next,
                           Struct_800331EC* mover) {
    if (next != -1) {
        fn_copyPoint(&part->unkAC, grid->unk14[next]);
        part->unkC4 = next;
        mover->fn_vt8C(&part->unkAC);
        mover->fn_vt54(1);
    }
}

// 0x800BCC78
Struct_800BCC78::Struct_800BCC78() {
}

// The direction at angle round the up axis. The form of this helper and of the next two is a guess,
// and their names are ours: only the constructor uses them, and they only serve to make it as big as
// the original's
static inline Struct_80007C74 fn_direction(float angle) {
    float x = sinf(angle);
    float z = cosf(angle);
    Struct_80007C74 dir(x, 0.0f, z);
    return dir;
}

// Has set call callback with data to name its animations
static inline void fn_setCallback(Struct_8001CAB8& set, void (*callback)(void*), void* data) {
    set.unk24 = static_cast<Struct_8001D32C*>(data);
    set.unk1C = callback;
}

// Lays out the directions around it, a circle of sixteen
inline void Struct_800BE6B4::fn_layOutDirections() {
    float angle = 0.0f;
    for (int i = 0; i < 16; i++) {
        Struct_80007C74 dir = fn_direction(angle);
        unk1AC[i].fn_setDirection(dir);
        angle += 0.3926991f;
    }
}

// Made as a mode part: the animations are named by a callback, and the directions around it (a
// circle of sixteen) are laid out
Struct_800BE6B4::Struct_800BE6B4()
    : Struct_8002CE84(0, 4, 0), unkC4(-1), unkC8(false), unkCC(-1.0f), unkD0(0.0f), unk338(false) {
    unkD4.fn_8001CC78(0.25f, 0.25f);
    fn_setCallback(unkD4, fn_800BDCEC, this);
    for (int i = 0; i < 4; i++) {
        unkD4.fn_8001CCD4(&unk33C[i]);
    }
    unkD4.fn_8001CC84();
    fn_layOutDirections();
}

// 0x800BCC7C
Struct_800BE6B4::~Struct_800BE6B4() {
}

// 0x800BCD0C
// Makes the mode part for o: it starts at the waypoint named in the data (if there is one), and
// takes how far it avoids things and how wide its beam is from the data
Struct_8002CE84* fn_800BCD0C(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_800BCD0C_Data* d = static_cast<Struct_800BCD0C_Data*>(data);
    Struct_800BE6B4* part = (Struct_800BE6B4*)fn_800959F4(sizeof(Struct_800BE6B4), 0);
    fn_construct(part);
    part->fn_vt10(o);
    part->unk28 = 0;
    fn_copy(&part->unkAC, &o->unk6C->unk10.pos);
    if (d->unk7C != 0 && *d->unk7C != 0) {
        strcpy(part->unk2C.unk0, d->unk7C);
        if (o->unk50->unk5C != 0) {
            unsigned int idx = o->unk50->unk5C->fn_80062820(d->unk7C);
            if (idx != -1) {
                fn_copyPoint(&part->unkAC, o->unk50->unk5C->unk14[(unsigned short)idx]);
                part->unk28 = 1;
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
                part->unkC4 = idx;
                if (mover != 0) {
                    mover->fn_vt8C(&part->unkAC);
                    mover->fn_vt54(1);
                }
            }
        }
    }
    part->unkCC = d->unk80;
    part->unkD0 = d->unk84;
    return part;
}

// 0x800BCE68
// Releases it
void Struct_800BE6B4::fn_vt0C() {
    this->~Struct_800BE6B4();
    fn_80095A24(this);
}

// 0x800BCEAC
// Steps it on by dt: it patrols, or if it isn't patrolling it just looks for things in its way
void Struct_800BE6B4::fn_vt2C(float dt) {
    if (unk28 != 1) {
        fn_800BD1D0();
    } else {
        fn_800BD8E4();
    }
}

// 0x800BCEE0
// Gives the object's animation part its blender
bool Struct_800BE6B4::fn_vt14() {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    if (o->unk30 != 0) {
        o->unk30->unkB0 = &unkD4;
    }
    return true;
}

// 0x800BCF00
void Struct_800BE6B4::fn_vt18() {
}

// 0x800BCF04
// Sets a property from text: SetState (Normal or Patrol), SetPatrolGrid (the grid's name),
// SetAvoidanceRange and SetAvoidanceBeamRadius (numbers)
int Struct_800BE6B4::fn_vt38(const char* name, const char* value) {
    if (stricmp(name, "SetState") == 0) {
        if (stricmp(value, "Normal") == 0) {
            fn_800BD134(0);
            return 1;
        }
        if (stricmp(value, "Patrol") == 0) {
            fn_800BD134(1);
            return 1;
        }
    } else if (stricmp(name, "SetPatrolGrid") == 0) {
        if (stricmp(unk2C.unk0, value) == 0) {
            return 1;
        }
        strcpy(unk2C.unk0, value);
        Struct_80062440* grid = Struct_80023F8C::unk4->unk50->unk5C;
        if (grid != 0) {
            unsigned int idx = grid->fn_80062820(value);
            if (idx != -1) {
                fn_copyPoint(&unkAC, grid->unk14[(unsigned short)idx]);
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
                unkC4 = idx;
                if (unk28 == 1 && mover != 0) {
                    mover->fn_vt8C(&unkAC);
                    mover->fn_vt54(1);
                }
                return 1;
            }
        }
        return 0;
    } else if (stricmp(name, "SetAvoidanceRange") == 0) {
        unkCC = atof(value);
        return 1;
    } else if (stricmp(name, "SetAvoidanceBeamRadius") == 0) {
        unkD0 = atof(value);
        if (unkD0 < 0.0f) {
            unkD0 = 0.0f;
        }
        return 1;
    }
    return 0;
}

// 0x800BD134
// Changes its state: going to patrol sends it to the waypoint it was told to go to
void Struct_800BE6B4::fn_800BD134(int state) {
    if (state != unk28) {
        switch (state) {
        case 0:
            break;
        case 1: {
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
            if (mover != 0) {
                mover->fn_vt8C(&unkAC);
                mover->fn_vt54(1);
            }
            break;
        }
        }
        unk28 = state;
    }
}

// The collision world o is in
static inline Struct_800146B8* fn_world(Struct_80021F3C* o) {
    return o->unk50->unk58;
}

// The collision object's mask
static inline int fn_maskOf(const Struct_80009DAC* c) {
    return c->unk5C;
}

// 0x800BD1D0
// Looks ahead for things in its way and turns away from them (when it isn't patrolling): a beam is
// cast towards its target and bounced off the walls it hits (3 at the most), and it's sent the way
// the last bounce goes
void Struct_800BE6B4::fn_800BD1D0() {
    fn_800BDA38();
    if (unkCC > 0.0f) {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
        if (mover != 0 && (mover->fn_vt50() & 1)) {
            if (unkC8) {
                mover->fn_vt8C(&unkB8);
                unkC8 = false;
            }
            Struct_800146B8* world = fn_world(Struct_80023F8C::unk4);
            if (world != 0) {
                Struct_8000A870 hit;
                float range = unkCC;
                // Its own collision object is left out while the beam's cast
                Struct_80009DAC* body = Struct_80023F8C::unk4->unk2C->unk14;
                int mask = fn_maskOf(body);
                body->unk5C = 0;
                int bounces = 0;
                Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
                Struct_80007C74 dir(0.0f, 0.0f, 0.0f);  // fn_setUnit below sets all of it
                Struct_80007C74 pos(m.pos);
                const Struct_80007C74* goal = mover->fn_vt80();
                Struct_80007C74 way(goal->x - pos.x, goal->y - pos.y, goal->z - pos.z);
                fn_setUnit(dir, way);
                Struct_80007C74 target;
                bool blocked;
                do {
                    Struct_80007C74 from(pos);
                    from.y += 0.3f;
                    Struct_80007C74 to(dir);
                    to *= range;
                    to += from;
                    if (unkD0 < 0.01f) {
                        blocked = world->fn_80015018(&from, &to, &hit, 2,
                                                     (unsigned int)Struct_80023F8C::unk4->unk60[0]);
                    } else {
                        Struct_80007C74 a(from);
                        a.y += unkD0;
                        Struct_80007C74 b(to);
                        b.y += unkD0;
                        blocked = world->fn_80015144(unkD0, &a, &b, &hit, 2,
                                                     (unsigned int)Struct_80023F8C::unk4->unk60[0]);
                    }
                    if (blocked) {
                        // Only a wall counts, not the floor
                        blocked = false;
                        if (fabsf(hit.unk0.y) < 0.707f) {
                            blocked = true;
                            bounces++;
                            float along = fn_dot(dir, hit.unk0);
                            float twice = 2.0f * along;
                            Struct_80007C74 back = hit.unk0;
                            back *= twice;
                            Struct_80007C74 out = dir - back;
                            dir.x = out.x;
                            dir.y = 0.0f;
                            dir.z = out.z;
                            fn_normalize(dir);
                            out *= range;
                            target = hit.unkC + out;
                            // The next beam starts just off the wall
                            pos = hit.unk0 * (0.05f + unkD0);
                            pos += hit.unkC;
                            pos.y -= 0.3f;
                            hit.unkC -= from;
                            to = dir;
                            to *= 100.0f;
                            target += to;
                        }
                    }
                } while (blocked && bounces < 3);
                Struct_80023F8C::unk4->unk2C->unk14->unk5C = mask;
                if (bounces != 0) {
                    unkB8 = *mover->fn_vt80();
                    unkC8 = true;
                    mover->fn_vt8C(&target);
                }
            }
        } else {
            unkC8 = false;
        }
    } else {
        unkC8 = false;
    }
}

// 0x800BD8E4
// When it's got to a waypoint, picks one of that waypoint's links and goes to it
void Struct_800BE6B4::fn_800BD8E4() {
    fn_800BDA38();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(Struct_80023F8C::unk4->unk28);
    if (mover != 0) {
        fn_800BDD84(mover);
        if (mover->fn_vt50() == 0) {
            Struct_80062440* grid = Struct_80023F8C::unk4->unk50->unk5C;
            if (grid != 0) {
                int links = grid->unk14[(unsigned short)unkC4].unk10;
                if (links > 0) {
                    int link = rand() % links;
                    unsigned int first = grid->unk14[(unsigned short)unkC4].unk12;
                    fn_goTo(this, grid, grid->unk2C[link + first], mover);
                }
            }
        }
        fn_800BDDD8(mover);
    }
}

// How fast an animation moves (0 if it isn't loaded)
static inline float fn_animSpeed(const Struct_8001C9D4& a) {
    return a.unk0 != 0 ? a.unk0->unk14 : 0.0f;
}

// The animator of o's model
static inline Struct_8001DA18* fn_animOf(const Struct_80021F3C* o) {
    return o->unk30;
}

// 0x800BDA38
// Picks the animation for how fast it's going: idle, walk, run or turn (just idle if it's attached
// to another object)
void Struct_800BE6B4::fn_800BDA38() {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8001DA18* anim = fn_animOf(o);
    if (o->unk3C != 0 && o->unk3C->fn_parent() != 0) {
        unkD4.fn_8001CE00(anim);
        unk33C[0].unkC = 1.0f;
        unkD4.fn_8001CE54();
        return;
    }
    if (mover != 0 && anim != 0) {
        unkD4.fn_8001CE00(anim);
        Struct_80007C74 v(*mover->fn_vtFC());
        v.y = 0.0f;
        float speed = sqrtf(v.fn_lengthSq());
        if (mover->fn_vt50() & 4) {
            unk33C[3].unkC = 1.0f;
        } else if (speed < 0.1f * fn_animSpeed(unk33C[1])) {
            unk33C[0].unkC = 1.0f;
        } else if (unkD4.fn_8001CF74(speed, &unk33C[0], &unk33C[1])) {
            unk33C[0].unkC = -1.0f;
            unk33C[1].unkC = 1.0f;
            anim->fn_vt64(speed, 8);
        } else if (!unkD4.fn_8001CF74(speed, &unk33C[1], &unk33C[2])) {
            if (unkD4.fn_8001CF74(speed, &unk33C[2], 0)) {
                anim->fn_vt64(speed, 0x10);
            }
        }
        unkD4.fn_8001CE54();
    }
}

// 0x800BDCEC
// Names the four animations
void Struct_800BE6B4::fn_800BDCEC(void* user) {
    Struct_800BE6B4* p = static_cast<Struct_800BE6B4*>(user);
    p->unk33C[0].unk14 = 0x82;
    p->unk33C[0].unk28 = "Idle";
    p->unk33C[1].unk14 = 0x82;
    p->unk33C[1].unk28 = "Walk";
    p->unk33C[2].unk14 = 0x82;
    p->unk33C[2].unk28 = "Run";
    p->unk33C[3].unk14 = 0x82;
    p->unk33C[3].unk28 = "Turn";
}

// 0x800BDD84
// If it was told to, sends the mover to the place it was given
void Struct_800BE6B4::fn_800BDD84(Struct_800331EC* mover) {
    if (unk338) {
        mover->fn_vt8C(&unk32C);
        unk338 = false;
    }
}

// 0x800BDDD8
// Steers it round what's in its way: a beam is cast in each of the 16 directions around it, and if
// any of them hits something it's sent in the clear one closest to the way to its target (or if
// none is clear, in the one that gets furthest). unk_800BE874.cpp's fn_800BFA38 does the same.
void Struct_800BE6B4::fn_800BDDD8(Struct_800331EC* mover) {
    if (!(mover->fn_vt50() & 1)) {
        return;
    }
    Struct_800146B8* world = fn_world(Struct_80023F8C::unk4);
    if (world == 0) {
        return;
    }
    Struct_8000A870 hit;
    Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
    Struct_80007C74 pos(m.pos);
    float room = unkCC - unkD0;
    Struct_80007C74 dir(*mover->fn_vt80());
    dir -= pos;
    float length = sqrtf(dir.fn_lengthSq());
    if (length - unkD0 < room) {
        room = length - unkD0;
    }
    if (room <= 0.0f) {
        return;
    }
    fn_normalize(dir);
    int i;
    for (i = 0; i < 16; i++) {
        unk1AC[i].unk14 = true;
        Struct_80007C74 way(unk1AC[i].unk0);
        unk1AC[i].unkC = fn_dot(way, dir);
        unk1AC[i].unk10 = room;
    }

    // Its own collision object is left out while the beams are cast
    Struct_80009DAC* body = Struct_80023F8C::unk4->unk2C->unk14;
    int mask = fn_maskOf(body);
    body->unk5C = 0;
    bool allClear = true;
    bool allBlocked = true;
    for (i = 0; i < 16; i++) {
        Struct_80007C74 from(pos);
        from.y += 0.3f;
        Struct_80007C74 to(unk1AC[i].unk0);
        to *= room;
        to += from;
        from.y += unkD0;
        to.y += unkD0;
        if (world->fn_80015144(unkD0, &from, &to, &hit, 2,
                               (unsigned int)Struct_80023F8C::unk4->unk60[0]) &&
            fabsf(hit.unk0.y) < 0.5f) {
            unk1AC[i].unk14 = false;
            from -= hit.unkC;
            unk1AC[i].unk10 = sqrtf(from.fn_lengthSq());
        }
        allClear &= unk1AC[i].unk14;
        allBlocked &= !unk1AC[i].unk14;
    }
    Struct_80023F8C::unk4->unk2C->unk14->unk5C = mask;
    if (allClear) {
        return;
    }

    int best = -1;
    if (allBlocked) {
        float bestDist = -1.0f;
        for (i = 0; i < 16; i++) {
            if (unk1AC[i].unk10 > bestDist) {
                best = i;
                bestDist = unk1AC[i].unk10;
            }
        }
    } else {
        float bestDot = -1.5f;
        for (i = 0; i < 16; i++) {
            if (unk1AC[i].unk14 && unk1AC[i].unkC > bestDot) {
                best = i;
                bestDot = unk1AC[i].unkC;
            }
        }
    }
    if (best >= 0) {
        Struct_80007C74 way(unk1AC[best].unk0);
        way *= 100.0f;
        way += pos;
        unk32C = *mover->fn_vt80();
        unk338 = true;
        mover->fn_vt8C(&way);
    }
}
