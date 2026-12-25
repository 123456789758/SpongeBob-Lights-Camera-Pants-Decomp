// Seahorse Stampede: The ball game: the ball object's mode part moves a rolling, bouncing ball,
// lets players dribble, pass and shoot it, runs the goal keepers, scores goals and tells the
// object's script what happens. With its scripts' functions. The file name and the names in it are
// made up.
// NON-MATCHING: 10 functions
#include "game/minigames/jail/seahorsestampede/unk_8029A7D0.h"
#include "game/minigames/jail/seahorsestampede/unk_802A07D8.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80093884.h"
#include "gmCallScript.h"
#include <new>

// Vector maths on RenderWare's vectors
static inline Struct_80007C74 operator-(const RwV3d& a, const Struct_80007C74& b) {
    return Struct_80007C74(a.x - b.x, a.y - b.y, a.z - b.z);
}

inline Struct_80007C74::Struct_80007C74() {}

static inline void fn_setV3d(RwV3d* out, const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
}

// Where an object is, as a matrix of ours
static inline const Struct_802A07B4& fn_matrix(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    return reinterpret_cast<const Struct_802A07B4&>(o->fn_matrix());
}

static inline void fn_setIdentity(RwMatrix* m) {
    // NON-MATCHING: first draft
    m->unk0.x = 1.0f;
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.0f;
    m->unk0.y = 0.0f;
    m->unk10.y = 1.0f;
    m->unk20.y = 0.0f;
    m->unk30.y = 0.0f;
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = 1.0f;
    m->unk30.z = 0.0f;
    m->unkC = 0;
    m->unk1C = 0;
    m->unk2C = 0;
    m->unk3C = 0;
}

// A point from m's space to the world's
static inline Struct_80007C74 fn_toWorld(const RwMatrix& m, const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    return Struct_80007C74(m.unk30.x + (v.x * m.unk0.x + v.y * m.unk10.x + v.z * m.unk20.x),
                           m.unk30.y + (v.x * m.unk0.y + v.y * m.unk10.y + v.z * m.unk20.y),
                           m.unk30.z + (v.x * m.unk0.z + v.y * m.unk10.z + v.z * m.unk20.z));
}

// Scales m's axes by v
static inline void fn_scale(RwMatrix* m, const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    m->unk0.x *= v.x;
    m->unk0.y *= v.x;
    m->unk0.z *= v.x;
    m->unk10.x *= v.y;
    m->unk10.y *= v.y;
    m->unk10.z *= v.y;
    m->unk20.x *= v.z;
    m->unk20.y *= v.z;
    m->unk20.z *= v.z;
}

// Makes m a turn about z
static inline void fn_setTurnZ(RwMatrix* m, float angle) {
    // NON-MATCHING: first draft
    fn_setIdentity(m);
    float s = sinf(angle);
    float c = cosf(angle);
    m->unk0.x = c;
    m->unk0.y = s;
    m->unk10.x = -s;
    m->unk10.y = c;
}

// Makes m a turn about x
static inline void fn_setTurnX(RwMatrix* m, float angle) {
    // NON-MATCHING: first draft
    fn_setIdentity(m);
    float s = sinf(angle);
    float c = cosf(angle);
    m->unk10.y = c;
    m->unk10.z = s;
    m->unk20.y = -s;
    m->unk20.z = c;
}

// The flags of the collision object of an object
static inline void fn_setCollision(Struct_80021F3C* o, int flags) {
    // NON-MATCHING: first draft
    o->unk2C->unk14->unk5C = flags;
}

// 0x8029A7D0
Struct_8029A7D0::~Struct_8029A7D0() {
}

// 0x8029A838
// Makes the game from the ball's data
Struct_8002CE84* fn_8029A838(Struct_80021F3C* o, Struct_8029A838_Data* data) {
    // NON-MATCHING: first draft
    Struct_8029A7D0* p = (Struct_8029A7D0*)fn_800959F4(sizeof(Struct_8029A7D0), 0);
    new (p) Struct_8029A7D0;
    p->fn_vt10(o);
    p->unk1BC = data->unk78;
    p->unk1C0 = data->unk7C;
    p->unk1F0 = data->unk80;
    p->unk1F4 = data->unk84;
    p->unk1F8 = data->unk88;
    p->unk1FC = data->unk8C;
    p->unk200 = data->unk90;
    p->unk19C = data->unk94;
    p->unk1A0 = data->unk98;
    p->unk1A4 = data->unk9C;
    p->unk1A8 = data->unkA0;
    p->unk1AC = data->unkA4;
    p->unk1B0 = data->unkA8;
    p->unk1B4 = data->unkAC;
    p->unk1B8 = data->unkB0;
    p->unk1C4 = data->unkB4;
    p->unk1C8 = data->unkB8;
    p->unk1CC = data->unkBC;
    p->unk1D0 = data->unkC0;
    p->unk1D4 = data->unkC4;
    p->unk1D8 = data->unkC8;
    p->unk1E4 = data->unkD4;
    p->unk1DC = data->unkCC;
    p->unk1E8 = data->unkD8;
    p->unk1E0 = data->unkD0;
    p->unk160 = o->unk6C->unk10.unk30;
    fn_802A0784(lbl_804E6770);
    return p;
}

// 0x8029AAD8
// Releases it
void Struct_8029A7D0::fn_vt0C() {
    this->~Struct_8029A7D0();
    fn_80095A24(this);
}

// 0x8029AB1C
// Finds the goals, the goal keepers and the goal areas
bool Struct_8029A7D0::fn_vt14() {
    // NON-MATCHING: first draft
    Struct_80021F3C* a;
    Struct_80021F3C* b;
    fn_setIdentity(&unk60[0].unk0);
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1C4);
    b = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1C8);
    if (a != 0 && b != 0) {
        unk60[0] = fn_matrix(a);
        Struct_80007C74 pa = a->unk6C->unk10.unk30;
        Struct_80007C74 pb = b->unk6C->unk10.unk30;
        Struct_80007C74 mid = pa + pb;
        mid *= 0.5f;
        fn_setV3d(&unk60[0].unk0.unk30, mid);
        Struct_80007C74 half = pa - mid;
        float len = sqrtf(half.fn_lengthSq());
        fn_scale(&unk60[0].unk0, Struct_80007C74(len, 1.0f, 1.0f));
    }
    fn_setIdentity(&unk60[1].unk0);
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1CC);
    b = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1D0);
    if (a != 0 && b != 0) {
        unk60[1] = fn_matrix(a);
        Struct_80007C74 pa = a->unk6C->unk10.unk30;
        Struct_80007C74 pb = b->unk6C->unk10.unk30;
        Struct_80007C74 mid = pa + pb;
        mid *= 0.5f;
        fn_setV3d(&unk60[1].unk0.unk30, mid);
        Struct_80007C74 half = pa - mid;
        float len = sqrtf(half.fn_lengthSq());
        fn_scale(&unk60[1].unk0, Struct_80007C74(len, 1.0f, 1.0f));
    }
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1D8);
    unk16C[0] = a;
    if (a != 0) {
        unk174[0] = static_cast<Struct_800331EC*>(a->unk28)->fn_vt94();
    }
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1DC);
    unk16C[1] = a;
    if (a != 0) {
        unk174[1] = static_cast<Struct_800331EC*>(a->unk28)->fn_vt94();
    }
    fn_setIdentity(&unkE0[0].unk0);
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1E4);
    if (a != 0) {
        unkE0[0] = fn_matrix(a);
        fn_80094840(&unkE0[0].unk0);
    }
    fn_setIdentity(&unkE0[1].unk0);
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1E8);
    if (a != 0) {
        unkE0[1] = fn_matrix(a);
        fn_80094840(&unkE0[1].unk0);
    }
    return true;
}

// 0x8029B308
// Steps the players' timers, the ball, the goals and the keepers
void Struct_8029A7D0::fn_vt2C(float dt) {
    for (int i = 0; i < unk30; i++) {
        if (unk180[i] > 0.0f) {
            unk180[i] -= dt;
        }
        Struct_80021F3C* o = fn_getObject(unk34[i]);
        if (o != 0) {
            static_cast<Struct_802A07D8*>(o->unk34)->fn_802A0D80(dt);
        }
    }
    fn_8029B504(dt);
    if (!unk196) {
        fn_8029C910(dt);
    }
    fn_8029CDC8(dt);
}

// 0x8029B41C
void Struct_8029A7D0::fn_8029B41C(Struct_80021F3C* o, int team) {
    if (unk30 < 4) {
        unk34[unk30] = o;
        unk44[unk30] = team;
        unk190[unk30] = false;
        unk30++;
    }
}

// 0x8029B498
Struct_80021F3C* Struct_8029A7D0::fn_8029B498(Struct_80021F3C* o, int team) {
    for (int i = 0; i < unk30; i++) {
        if (unk44[i] == team) {
            Struct_80021F3C* other = fn_getObject(unk34[i]);
            if (other != o) {
                return other;
            }
        }
    }
    return 0;
}

// 0x8029B504
// Moves the ball: it follows whoever dribbles it, falls, bounces off walls and the floor, rolls, and
// takes this frame's pushes
void Struct_8029A7D0::fn_8029B504(float dt) {
    // NON-MATCHING: first draft
    int i;
    if (unk235) {
        unk204.y += unk1F4 * dt;
        Struct_80021F3C* owner = Struct_80023F8C::unk4;
        Struct_80031DC8_Matrix m = owner->fn_matrix();
        Struct_80021F3C* holder = fn_getObject(unk22C);
        if (holder != 0) {
            Struct_80007C74 from = m.unk30;
            Struct_80007C74 flat(unk204.x, 0.0f, unk204.z);
            float speed = fn_length(flat);
            if (speed < 0.1f) {
                unk22C = 0;
            } else {
                Struct_80007C74 d = holder->unk6C->unk10.unk30 - from;
                float len = fn_length(d);
                if (len > 1e-6f) {
                    unk204.x = d.x * (1.0f / len) * speed;
                    unk204.z = d.z * (1.0f / len) * speed;
                } else {
                    unk22C = 0;
                }
            }
        }
        Struct_80007C74 pos = m.unk30;
        Struct_80007C74 newPos = pos + unk204 * dt;
        Struct_800146B8* world = owner->unk50->unk58;
        if (unk194[0]) {
            Struct_80021F3C* keeper = fn_getObject(unk16C[0]);
            if (keeper != 0) {
                fn_setCollision(keeper, 4);
            }
        }
        if (unk194[1]) {
            Struct_80021F3C* keeper = fn_getObject(unk16C[1]);
            if (keeper != 0) {
                fn_setCollision(keeper, 4);
            }
        }
        for (i = 0; i < unk30; i++) {
            if (unk180[i] > 0.0f) {
                Struct_80021F3C* o = fn_getObject(unk34[i]);
                if (o != 0) {
                    fn_setCollision(o, 0);
                }
            }
        }
        Struct_8000A870 hit;
        if (world != 0) {
            Struct_80007C74 from = pos;
            Struct_80007C74 to = newPos;
            from.y += 0.05f;
            to.y += 0.05f;
            if (world->fn_80015144(unk1F0, &from, &to, &hit, 4,
                                   (unsigned int)Struct_80023F8C::unk4->unk60[0])) {
                if (fn_8029EF48() < 1) {
                    fn_8029F610("OnWallBounce", sqrtf(unk204.fn_lengthSq()));
                }
                unk22C = 0;
                unk236 = false;
                float speed = sqrtf(unk204.fn_lengthSq());
                float s = speed;
                if (speed < 0.01f) {
                    s = 0.01f;
                }
                unk204 *= 1.0f / s;
                s -= unk1FC;
                if (s < 0.0f) {
                    s = 0.0f;
                }
                s *= unk1F8;
                if (unk196) {
                    s *= 0.125f;
                }
                float d = 2.0f * fn_dot(unk204, hit.unk0);
                unk204 -= hit.unk0 * d;
                unk204 *= s;
                unk204 += hit.unk0 * 0.05f;
                newPos = pos + hit.unk0 * 0.01f;
            }
            from = pos;
            to = pos;
            to.y = newPos.y;
            if (world->fn_80015144(unk1F0, &from, &to, &hit, 4,
                                   (unsigned int)Struct_80023F8C::unk4->unk60[0])) {
                if (unk204.y < 0.1f * unk1F4) {
                    fn_8029F610("OnGroundBounce", fabsf(unk204.y));
                }
                hit.unk18 *= 0.9f;
                newPos.y = newPos.y * hit.unk18 + pos.y * (1.0f - hit.unk18);
                unk204.y = fabsf(unk204.y);
                unk204.y -= unk1FC;
                if (unk204.y < 0.0f) {
                    unk204.y = 0.0f;
                }
                unk204.y *= unk1F8;
                Struct_80007C74 flat(unk204);
                flat.y = 0.0f;
                float speed = fn_length(flat);
                if (speed > 1e-6f) {
                    Struct_80007C74 drop = flat * -1.0f;
                    drop *= 1.0f / speed;
                    drop *= unk200 * dt;
                    if (fn_length(drop) > speed) {
                        flat.x = flat.z = 0.0f;
                    } else {
                        flat += drop;
                    }
                    unk204.x = flat.x;
                    unk204.z = flat.z;
                }
            }
        }
        Struct_802A07B4 turn;
        fn_setTurnZ(&turn.unk0, -(unk204.x / (2.0f * unk1F0)) * dt);
        fn_800951F8(&m, &turn.unk0);
        fn_setTurnX(&turn.unk0, unk204.z / (2.0f * unk1F0) * dt);
        fn_800951F8(&m, &turn.unk0);
        fn_setV3d(&m.unk30, newPos);
        m.unkC &= ~0x20000;
        RwFrameTransform(owner->unk6C, &m, 0);
        if (sqrtf(unk210.fn_lengthSq()) > 1e-6f) {
            unk204 = unk210;
        }
        unk21C.y = 0.0f;
        for (int k = 0; k < 2; k++) {
            Struct_80021F3C* keeper = fn_getObject(unk16C[k]);
            if (keeper != 0) {
                fn_setCollision(keeper, 0);
            }
        }
        if (sqrtf(unk21C.fn_lengthSq()) > 1e-6f) {
            for (i = 0; i < unk30; i++) {
                Struct_80021F3C* o = fn_getObject(unk34[i]);
                if (o != 0) {
                    fn_setCollision(o, 0);
                }
            }
            if (world != 0) {
                Struct_80007C74 target = newPos + unk21C * (1.0f / unk228);
                Struct_80007C74 from = newPos;
                Struct_80007C74 to = target;
                from.y += 0.05f;
                to.y += 0.05f;
                if (world->fn_80015144(unk1F0, &from, &to, &hit, 4,
                                       (unsigned int)Struct_80023F8C::unk4->unk60[0])) {
                    hit.unk18 *= 0.9f;
                    target = target * hit.unk18 + newPos * (1.0f - hit.unk18);
                }
                fn_setTurnZ(&turn.unk0, (newPos.x - target.x) / (2.0f * unk1F0));
                fn_800951F8(&m, &turn.unk0);
                fn_setTurnX(&turn.unk0, -((newPos.z - target.z) / (2.0f * unk1F0)));
                fn_800951F8(&m, &turn.unk0);
                fn_setV3d(&m.unk30, target);
                m.unkC &= ~0x20000;
                RwFrameTransform(owner->unk6C, &m, 0);
            }
            for (i = 0; i < unk30; i++) {
                Struct_80021F3C* o = fn_getObject(unk34[i]);
                if (o != 0) {
                    fn_setCollision(o, 4);
                }
            }
        }
        for (i = 0; i < unk30; i++) {
            if (unk180[i] > 0.0f) {
                Struct_80021F3C* o = fn_getObject(unk34[i]);
                if (o != 0) {
                    fn_setCollision(o, 4);
                }
            }
        }
    }
    unk210 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk21C = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk228 = 0.0f;
    unk234 = false;
}

// 0x8029C910
// Scores a goal when the ball is past a goal line
void Struct_8029A7D0::fn_8029C910(float dt) {
    for (int k = 0; k < 2; k++) {
        Struct_802A07B4 m = unk60[k];
        Struct_80007C74 p = Struct_80023F8C::unk4->unk6C->unk10.unk30;
        fn_80094840(&m.unk0);
        if (p.x * m.unk0.unk0.z + p.y * m.unk0.unk10.z + p.z * m.unk0.unk20.z + m.unk0.unk30.z < 0.0f) {
            unk196 = true;
            if (!unk237) {
                if (k != unk230) {
                    unk230 ^= 1;
                }
                fn_8029F3B8("OnGoalWillBeScored", unk230);
            }
            fn_8029FB48("OnGoalScored", fn_getObject(unk198), k);
        }
    }
    if (unk236) {
        unk237 = false;
        Struct_80007C74 v(unk204);
        v.y = 0.0f;
        float lenSq = v.fn_lengthSq();
        if (sqrtf(lenSq) < 0.1f) {
            unk236 = false;
            return;
        }
        fn_normalize(v);
        Struct_80007C74 ball = Struct_80023F8C::unk4->unk6C->unk10.unk30;
        for (int i = 0; i < unk30; i++) {
            Struct_80021F3C* o = fn_getObject(unk34[i]);
            if (o != 0) {
                Struct_80007C74 d = o->unk6C->unk10.unk30;
                d -= ball;
                if (fn_dot(d, v) > -unk1D4) {
                    break;
                }
            }
        }
    }
}

// 0x8029CDC8
// Runs the goal keepers: they go for a ball near their goal, clear it to a team mate, and go back
void Struct_8029A7D0::fn_8029CDC8(float dt) {
    // NON-MATCHING: first draft
    unk17C += dt;
    if (unk236) {
        unk17C = 1.0f + unk1E0;
    } else {
        Struct_80007C74 ball = Struct_80023F8C::unk4->unk6C->unk10.unk30;
        for (int k = 0; k < 2; k++) {
            Struct_80021F3C* keeper = fn_getObject(unk16C[k]);
            if (keeper != 0 && unk194[k]) {
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(keeper->unk28);
                mover->fn_vt98(unk174[k]);
                bool go = false;
                Struct_80007C74 d = ball - Struct_80007C74(unk60[k ^ 1].unk0.unk30);
                if (sqrtf(d.fn_lengthSq()) < 4.0f && fn_8029EF48() != 0) {
                    for (int i = 0; i < unk30; i++) {
                        if (unk190[i] && unk44[i] != k) {
                            go = true;
                        }
                    }
                    mover->fn_vt98(2.0f * unk174[k]);
                }
                Struct_802A07B4* area = &unkE0[k ^ 1];
                if (!go) {
                    Struct_80007C74 at = ball;
                    fn_place(&at, reinterpret_cast<const Struct_80007BC8*>(area));
                    if (fabsf(at.x) <= 0.5f && fabsf(at.z) <= 0.5f) {
                        if (fn_8029EF48() > 0) {
                            for (int i = 0; i < unk30; i++) {
                                if (unk190[i] && unk44[i] != k) {
                                    go = true;
                                }
                            }
                        } else {
                            go = true;
                        }
                    }
                }
                if (unk196) {
                    mover->fn_vt54(0);
                } else if (go) {
                    mover->fn_vt8C(&ball);
                    mover->fn_vt6C(2);
                    mover->fn_vt54(1);
                    unk17C = 0.0f;
                    Struct_80007C74 p = keeper->unk6C->unk10.unk30;
                    Struct_80007C74 d = ball - p;
                    float dy = d.y;
                    d.y = 0.0f;
                    if (fn_length(d) < 0.35f + unk1F0 && dy < 2.0f) {
                        for (int i = 0; i < unk30; i++) {
                            if (unk44[i] == (k ^ 1)) {
                                Struct_80021F3C* o = fn_getObject(unk34[i]);
                                if (o != 0) {
                                    unk180[i] = 0.5f;
                                    static_cast<Struct_802A07D8*>(o->unk34)->fn_802A4840();
                                }
                            }
                        }
                        float best = 1000.0f;
                        Struct_80021F3C* target = 0;
                        for (int i = 0; i < unk30; i++) {
                            if (unk44[i] == k) {
                                Struct_80021F3C* o = fn_getObject(unk34[i]);
                                if (o != 0) {
                                    Struct_80007C74 to = o->unk6C->unk10.unk30 - p;
                                    float len = sqrtf(to.fn_lengthSq());
                                    if (len < best && len > 4.0f) {
                                        best = len;
                                        target = o;
                                        ball = to;
                                    }
                                }
                            }
                        }
                        // (from here on ball is the direction it's cleared to)
                        if (target != 0) {
                            ball.y = 0.0f;
                            if (sqrtf(ball.fn_lengthSq()) < 0.01f) {
                                ball.x = 0.01f;
                            }
                            fn_normalize(ball);
                            ball *= unk1A4;
                            ball.y = unk1A8;
                            unk204 = ball;
                        } else {
                            ball = unk60[k].unk0.unk30;
                            ball -= p;
                            ball.y = 0.0f;
                            fn_normalize(ball);
                            ball *= unk1A4;
                            ball.y = unk1A8;
                            unk204 = ball;
                        }
                        unk194[k] = false;
                        unk22C = 0;
                        unk17C = 0.0f;
                    }
                }
            }
        }
    }
    if (unk17C > unk1E0 && !unk196) {
        unk17C = 0.0f;
        Struct_80007C74 ball = Struct_80023F8C::unk4->unk6C->unk10.unk30;
        for (int k = 0; k < 2; k++) {
            unk194[k] = true;
            Struct_80021F3C* keeper = fn_getObject(unk16C[k]);
            if (keeper != 0) {
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(keeper->unk28);
                mover->fn_vt98(unk174[k]);
                Struct_80007C74 goal = unk60[k ^ 1].unk0.unk30;
                Struct_80007C74 from = goal;
                if (ball.x > from.x) {
                    from.x -= 1.0f;
                } else {
                    from.x += 1.0f;
                }
                Struct_80007C74 d = ball - from;
                if (sqrtf(d.fn_lengthSq()) > 1e-6f) {
                    fn_normalize(d);
                    d = d * 2.0f;
                    d += goal;
                    if (unk236 && k != unk230) {
                        d = ball;
                    }
                    Struct_80007C74 to(d.x - keeper->unk6C->unk10.unk30.x, 0.0f,
                                       d.z - keeper->unk6C->unk10.unk30.z);
                    if (sqrtf(to.fn_lengthSq()) > 0.25f) {
                        mover->fn_vt8C(&d);
                        mover->fn_vt68(2);
                        mover->fn_vt54(1);
                    }
                }
            }
        }
    } else {
        Struct_80007C74 ball = Struct_80023F8C::unk4->unk6C->unk10.unk30;
        for (int k = 0; k < 2; k++) {
            Struct_80021F3C* keeper = fn_getObject(unk16C[k]);
            if (keeper != 0) {
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(keeper->unk28);
                if (mover->fn_vt50() == 0) {
                    mover->fn_vt8C(&ball);
                    mover->fn_vt54(2);
                }
            }
        }
    }
}

// 0x8029DF30
void Struct_8029A7D0::fn_8029DF30(Struct_80007C74* pos, float) {
    if (fn_8029EF48() <= 0) {
        unk22C = 0;
        unk236 = false;
        unk237 = false;
        Struct_80007C74 d = Struct_80023F8C::unk4->unk6C->unk10.unk30;
        d -= *pos;
        float len = fn_length(d);
        if (len < 1e-6f) {
            d.x = 0.0f;
            d.y = 0.0f;
            d.z = 1.0f;
            len = 1.0f;
        }
        d *= 1.0f / len;
        unk210 += d * unk19C;
        unk210.y = unk1A0;
    }
}

// 0x8029E108
void Struct_8029A7D0::fn_8029E108(Struct_80007C74* v) {
    if (!unk234 && !unk196) {
        unk21C += *v;
        unk228 += 1.0f;
    }
}

// 0x8029E164
bool Struct_8029A7D0::fn_8029E164(Struct_80007C74* pos, float r) {
    // NON-MATCHING: first draft
    const RwV3d& p = Struct_80023F8C::unk4->unk6C->unk10.unk30;
    Struct_80007C74 d(p.x - pos->x, p.y - pos->y, p.z - pos->z);
    return sqrtf(d.fn_lengthSq()) < unk1F0 + r;
}

// 0x8029E294
// Passes to the team mate it faces (or just kicks it the way it's from the passer)
void Struct_8029A7D0::fn_8029E294(Struct_80021F3C* o, int team, float cosAngle, float x) {
    // NON-MATCHING: first draft
    unk22C = 0;
    unk236 = false;
    unk210 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk21C = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk228 = 0.0f;
    unk234 = true;
    bool kick = true;
    Struct_80007C74 from = o->unk6C->unk10.unk30;
    Struct_80021F3C* mate = fn_8029B498(o, team);
    if (mate != 0) {
        Struct_80007C74 heading = mate->unk6C->unk10.unk20;
        Struct_80007C74 to = mate->unk6C->unk10.unk30;
        Struct_802A07D8* part = static_cast<Struct_802A07D8*>(mate->unk34);
        heading = fn_normalized(heading);
        heading *= part->unk3A0.unk10;
        to += heading;
        Struct_80007C74 d(to.x - from.x, 0.0f, to.z - from.z);
        float len = fn_length(d);
        float inv = 1.0f / len;
        d *= inv;
        Struct_80007C74 facing = o->unk6C->unk10.unk20;
        fn_normalize(facing);
        if (fn_dot(facing, d) > cosAngle) {
            kick = false;
            if (len > 1e-6f) {
                Struct_80007C74 dir(d.x * inv, 0.0f, d.z * inv);
                fn_normalize(dir);
                dir *= unk1A4;
                dir.y = unk1A8;
                unk204 = dir;
                unk22C = mate;
            } else {
                kick = true;
            }
        }
    }
    if (kick) {
        Struct_80007C74 ball = Struct_80023F8C::unk4->unk6C->unk10.unk30;
        Struct_80007C74 d(ball.x - from.x, 0.0f, ball.z - from.z);
        d = fn_normalized(d);
        d *= unk1AC;
        d.y = unk1B0;
        unk204 = d;
    }
    unk198 = o;
    unk230 = fn_8029F064(o);
    fn_8029FB48("OnPass", o, kick ? 0 : 1);
}

// 0x8029EA0C
// Shoots at a team's goal, aimed across it by aim
void Struct_8029A7D0::fn_8029EA0C(float aim, Struct_80021F3C* o, int team) {
    // NON-MATCHING: first draft
    unk22C = 0;
    unk236 = true;
    unk210 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk21C = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk228 = 0.0f;
    unk234 = true;
    Struct_80007C74 from = o->unk6C->unk10.unk30;
    float w = (1.0f - unk1F0) * aim;
    if (from.x > unk60[team].unk0.unk30.x) {
        w *= -1.0f;
    }
    Struct_80007C74 to = fn_toWorld(unk60[team].unk0, Struct_80007C74(w, 0.0f, 0.0f));
    Struct_80007C74 d(to.x - from.x, 0.0f, to.z - from.z);
    fn_normalize(d);
    d *= unk1B4;
    d.y = unk1B8;
    unk204 = d;
    unk230 = team;
    unk17C = 1.0f + unk1E0;
    unk198 = o;
    fn_8029F888("OnGoalShot", o);
}

// 0x8029EC74
void Struct_8029A7D0::fn_8029EC74(Struct_80021F3C* o, bool has) {
    bool had = false;
    bool caught = false;
    bool intercepted = false;
    if (has) {
        Struct_80021F3C* holder = fn_getObject(unk22C);
        if (holder != 0) {
            if (o == holder) {
                caught = true;
            } else {
                intercepted = true;
            }
        }
        unk22C = 0;
        unk236 = false;
        unk237 = false;
        had = fn_8029EE50(o);
    }
    for (int i = 0; i < unk30; i++) {
        if (fn_getObject(unk34[i]) == o) {
            unk190[i] = has;
        }
    }
    if (has) {
        unk198 = o;
        unk230 = fn_8029F064(o);
        if (!had) {
            if (caught) {
                fn_8029F888("OnCatchPass", o);
                fn_8029F888("OnDribbleStart", o);
            } else if (intercepted) {
                fn_8029F888("OnInterceptPass", o);
                fn_8029F888("OnDribbleStart", o);
            } else {
                fn_8029F888("OnDribbleStart", o);
            }
        }
    }
}

// 0x8029EE50
bool Struct_8029A7D0::fn_8029EE50(Struct_80021F3C* o) {
    for (int i = 0; i < unk30; i++) {
        if (fn_getObject(unk34[i]) == o) {
            return unk190[i];
        }
    }
    return false;
}

// 0x8029EEC0
bool Struct_8029A7D0::fn_8029EEC0(Struct_80021F3C* o) {
    for (int i = 0; i < unk30; i++) {
        if (fn_getObject(unk34[i]) == o) {
            return unk180[i] <= 0.0f;
        }
    }
    return true;
}

// 0x8029EF48
int Struct_8029A7D0::fn_8029EF48() {
    int n = 0;
    for (int i = 0; i < unk30; i++) {
        if (unk190[i]) {
            n++;
        }
    }
    return n;
}

// 0x8029EF84
bool Struct_8029A7D0::fn_8029EF84() {
    for (int i = 0; i < unk30; i++) {
        if (fn_getObject(unk34[i]) != 0 && unk190[i]) {
            return true;
        }
    }
    return false;
}

// 0x8029F000
void Struct_8029A7D0::fn_8029F000(Struct_80021F3C* o, int team) {
    for (int i = 0; i < unk30; i++) {
        if (fn_getObject(unk34[i]) == o) {
            unk44[i] = team;
        }
    }
}

// 0x8029F064
int Struct_8029A7D0::fn_8029F064(Struct_80021F3C* o) {
    for (int i = 0; i < unk30; i++) {
        if (fn_getObject(unk34[i]) == o) {
            return unk44[i];
        }
    }
    return 0;
}

// 0x8029F0D8
bool Struct_8029A7D0::fn_8029F0D8(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    return o == fn_getObject(unk22C);
}

// 0x8029F11C
void Struct_8029A7D0::fn_8029F11C(int goal, RwV3d* out) {
    *out = unk60[goal].unk0.unk30;
}

// 0x8029F140
bool Struct_8029A7D0::fn_8029F140(float width, int team, const Struct_80007C74* from,
                                  const Struct_80007C74* to, float* out) {
    // NON-MATCHING: first draft
    bool found = false;
    float sum = 0.0f;
    Struct_80007C74 dir = fn_normalized(*to - *from);
    for (int i = 0; i < unk30; i++) {
        if (unk44[i] != team) {
            Struct_80021F3C* o = fn_getObject(unk34[i]);
            if (o != 0) {
                Struct_80007C74 p = o->unk6C->unk10.unk30;
                if (fn_dot(dir, p - *to) < 0.0f) {
                    Struct_80007C74 d = p - *from;
                    if (fn_dot(dir, d) > 0.0f) {
                        Struct_80007C74 up(0.0f, 1.0f, 0.0f);
                        Struct_80007C74 right = fn_cross(dir, up);
                        float side = fn_dot(right, d);
                        if (fabsf(side) < width) {
                            sum += side;
                            found = true;
                        }
                    }
                }
            }
        }
    }
    if (out != 0) {
        *out = sum;
    }
    return found;
}

// Adds an object's script object to a call (null if it has no script)
static inline void fn_addParamObject(Struct_8004729C* script) {
    // NON-MATCHING: first draft
    if (script != 0) {
        gmCallScript::AddParamUser(script->fn_8004724C());
    } else {
        gmCallScript::AddParamNull();
    }
}

// 0x8029F3B8
void Struct_8029A7D0::fn_8029F3B8(const char* name, int v) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            gmCallScript::AddParamInt(v);
            gmCallScript::End();
        }
    }
}

// 0x8029F610
void Struct_8029A7D0::fn_8029F610(const char* name, float v) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            gmCallScript::AddParamFloat(v);
            gmCallScript::End();
        }
    }
}

// 0x8029F888
void Struct_8029A7D0::fn_8029F888(const char* name, Struct_80021F3C* other) {
    Struct_8004729C* otherScript = static_cast<Struct_8004729C*>(other->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            fn_addParamObject(otherScript);
            gmCallScript::End();
        }
    }
}

// 0x8029FB48
void Struct_8029A7D0::fn_8029FB48(const char* name, Struct_80021F3C* other, int v) {
    Struct_8004729C* otherScript = static_cast<Struct_8004729C*>(other->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            fn_addParamObject(otherScript);
            gmCallScript::AddParamInt(v);
            gmCallScript::End();
        }
    }
}

// 0x8029FE48
void Struct_8029A7D0::fn_8029FE48(const char* name, Struct_80021F3C* a, Struct_80021F3C* b) {
    Struct_8004729C* scriptA = static_cast<Struct_8004729C*>(a->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    Struct_8004729C* scriptB = static_cast<Struct_8004729C*>(b->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            fn_addParamObject(scriptA);
            fn_addParamObject(scriptB);
            gmCallScript::End();
        }
    }
}

// The game of the object a script's function was called on (0 if it isn't the ball)
static inline Struct_8029A7D0* fn_ballOf(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x89U) {
        return 0;
    }
    return static_cast<Struct_8029A7D0*>(o->unk34);
}

// 0x802A01B0
// Puts the ball back where it started
int fn_802A01B0(gmThread* a_thread) {
    Struct_8029A7D0* ball = fn_ballOf(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    ball->fn_stop();
    Struct_80031DC8_Matrix m = ball->Struct_80023F8C::unk4->fn_matrix();
    fn_setV3d(&m.unk30, ball->unk160);
    m.unkC &= ~0x20000;
    RwFrameTransform(ball->Struct_80023F8C::unk4->unk6C, &m, 0);
    ball->unk196 = false;
    return GM_OK;
}

// 0x802A0350
int fn_802A0350(gmThread* a_thread) {
    Struct_8029A7D0* ball = fn_ballOf(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    ball->unk197 = true;
    return GM_OK;
}

// 0x802A03E4
int fn_802A03E4(gmThread* a_thread) {
    Struct_8029A7D0* ball = fn_ballOf(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    ball->unk197 = false;
    return GM_OK;
}

// 0x802A0478
// TipBall(team, power, up): tips it towards the other team's goal
int fn_802A0478(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_INT_PARAM(team, 0);
    float power;
    switch (a_thread->ParamType(1)) {
    case GM_FLOAT:
        power = a_thread->Param(1).m_value.m_float;
        break;
    case GM_INT:
        power = (float)a_thread->Param(1).m_value.m_int;
        break;
    default:
        return GM_EXCEPTION;
    }
    float up;
    switch (a_thread->ParamType(2)) {
    case GM_FLOAT:
        up = a_thread->Param(2).m_value.m_float;
        break;
    case GM_INT:
        up = (float)a_thread->Param(2).m_value.m_int;
        break;
    default:
        return GM_EXCEPTION;
    }
    Struct_8029A7D0* ball = fn_ballOf(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    Struct_80007C74 d = ball->unk60[team ^ 1].unk0.unk30 - ball->Struct_80023F8C::unk4->unk6C->unk10.unk30;
    ball->unk204 = d * power;
    ball->unk204.y = up;
    return GM_OK;
}

// 0x802A0658
// SuspendPhysics(n): stops the ball, and stops moving it when n is 1
int fn_802A0658(gmThread* a_thread) {
    Struct_8029A7D0* ball = fn_ballOf(a_thread);
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(suspend, 0);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    ball->fn_stop();
    ball->unk235 = suspend != 1;
    return GM_OK;
}

// The scripts' functions for the ball
gmFunctionEntry lbl_803A1A70[] = {
    {"SeaHorseStampede_ResetBall", fn_802A01B0},
    {"SeaHorseStampede_StartPlayerReset", fn_802A0350},
    {"SeaHorseStampede_EndPlayerReset", fn_802A03E4},
    {"SeaHorseStampede_TipBall", fn_802A0478},
    {"SeaHorseStampede_SuspendPhysics", fn_802A0658},
};

// 0x802A0784
void fn_802A0784(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A1A70, 5);
}
