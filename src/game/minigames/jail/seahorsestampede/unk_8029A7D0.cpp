// Seahorse Stampede: The ball game: the ball object's mode part moves a rolling, bouncing ball,
// lets players dribble, pass and shoot it, runs the goal keepers, scores goals and tells the
// object's script what happens. With its scripts' functions. The file name and the names in it are
// made up.
#include "game/minigames/jail/seahorsestampede/unk_8029A7D0.h"
#include "game/minigames/jail/seahorsestampede/unk_802A07D8.h"
#include "game/util/unk_80104D88_Matrix.h"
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

static inline void fn_set(Struct_80007C74& v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

static inline void fn_setV3d(RwV3d* out, const Struct_80007C74& v) {
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
}

static inline void fn_setIdentity(RwMatrixTag* m) {
    m->right.x = 1.0f;
    m->up.x = 0.0f;
    m->at.x = 0.0f;
    m->pos.x = 0.0f;
    m->right.y = 0.0f;
    m->up.y = 1.0f;
    m->at.y = 0.0f;
    m->pos.y = 0.0f;
    m->right.z = 0.0f;
    m->up.z = 0.0f;
    m->at.z = 1.0f;
    m->pos.z = 0.0f;
    m->flags = 0;
    m->pad1 = 0;
    m->pad2 = 0;
    m->pad3 = 0;
}

// A point from m's space to the world's
static inline Struct_80007C74 fn_toWorld(const RwMatrixTag& m, const Struct_80007C74& v) {
    return Struct_80007C74(m.pos.x + (v.x * m.right.x + v.y * m.up.x + v.z * m.at.x),
                           m.pos.y + (v.x * m.right.y + v.y * m.up.y + v.z * m.at.y),
                           m.pos.z + (v.x * m.right.z + v.y * m.up.z + v.z * m.at.z));
}

// Scales m's axes by v
static inline void fn_scale(RwMatrixTag* m, const Struct_80007C74& v) {
    m->right.x *= v.x;
    m->right.y *= v.x;
    m->right.z *= v.x;
    m->up.x *= v.y;
    m->up.y *= v.y;
    m->up.z *= v.y;
    m->at.x *= v.z;
    m->at.y *= v.z;
    m->at.z *= v.z;
}

// Makes m a turn about z
static inline void fn_setTurnZ(RwMatrixTag* m, float angle) {
    fn_setIdentity(m);
    float s = sinf(angle);
    float c = cosf(angle);
    m->right.x = c;
    m->right.y = s;
    m->up.y = c;
    m->up.x = -s;
}

// Makes m a turn about x
static inline void fn_setTurnX(RwMatrixTag* m, float angle) {
    fn_setIdentity(m);
    float s = sinf(angle);
    float c = cosf(angle);
    m->up.y = c;
    m->up.z = s;
    m->at.z = c;
    m->at.y = -s;
}

// The flags of the collision object of an object
static inline void fn_setCollision(Struct_80021F3C* o, int flags) {
    o->unk2C->unk14->unk5C = flags;
}

// 0x8029A7D0
Struct_8029A7D0::~Struct_8029A7D0() {
}

// 0x8029A838
// Makes the game from the ball's data
Struct_8002CE84* fn_8029A838(Struct_80021F3C* o, Struct_8029A838_Data* data) {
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
    p->unk30.unk16C = data->unk94;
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
    p->unk30.unk130 = o->unk6C->unk10.pos;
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
    Struct_80021F3C* a;
    Struct_80021F3C* b;
    fn_setIdentity(&unk30.unk30[0]);
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1C4);
    b = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1C8);
    if (a != 0 && b != 0) {
        unk30.unk30[0] = a->fn_matrix();
        Struct_80007C74 pa = a->unk6C->unk10.pos;
        Struct_80007C74 pb = b->unk6C->unk10.pos;
        Struct_80007C74 mid = pa + pb;
        mid *= 0.5f;
        fn_setV3d(&unk30.unk30[0].pos, mid);
        pa -= mid;
        float len = sqrtf(pa.fn_lengthSq());
        fn_scale(&unk30.unk30[0], Struct_80007C74(len, 1.0f, 1.0f));
    }
    fn_setIdentity(&unk30.unk30[1]);
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1CC);
    b = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1D0);
    if (a != 0 && b != 0) {
        unk30.unk30[1] = a->fn_matrix();
        Struct_80007C74 pa = a->unk6C->unk10.pos;
        Struct_80007C74 pb = b->unk6C->unk10.pos;
        Struct_80007C74 mid = pa + pb;
        mid *= 0.5f;
        fn_setV3d(&unk30.unk30[1].pos, mid);
        pa -= mid;
        float len = sqrtf(pa.fn_lengthSq());
        fn_scale(&unk30.unk30[1], Struct_80007C74(len, 1.0f, 1.0f));
    }
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1D8);
    unk30.unk13C[0] = a;
    if (a != 0) {
        unk30.unk144[0] = static_cast<Struct_800331EC*>(a->unk28)->fn_vt94();
    }
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1DC);
    unk30.unk13C[1] = a;
    if (a != 0) {
        unk30.unk144[1] = static_cast<Struct_800331EC*>(a->unk28)->fn_vt94();
    }
    fn_setIdentity(&unk30.unkB0[0]);
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1E4);
    if (a != 0) {
        unk30.unkB0[0] = a->fn_matrix();
        fn_80094840(&unk30.unkB0[0]);
    }
    fn_setIdentity(&unk30.unkB0[1]);
    a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1E8);
    if (a != 0) {
        unk30.unkB0[1] = a->fn_matrix();
        fn_80094840(&unk30.unkB0[1]);
    }
    return true;
}

// 0x8029B308
// Steps the players' timers, the ball, the goals and the keepers
void Struct_8029A7D0::fn_vt2C(float dt) {
    for (int i = 0; i < unk30.unk0; i++) {
        if (unk30.unk150[i] > 0.0f) {
            unk30.unk150[i] -= dt;
        }
        Struct_80021F3C* o = fn_getObject(unk30.unk4[i]);
        if (o != 0) {
            static_cast<Struct_802A07D8*>(o->unk34)->fn_802A0D80(dt);
        }
    }
    fn_8029B504(dt);
    if (!unk30.unk166) {
        fn_8029C910(dt);
    }
    fn_8029CDC8(dt);
}

// 0x8029B41C
void Struct_8029A7D0::fn_8029B41C(Struct_80021F3C* o, int team) {
    if (unk30.unk0 < 4) {
        unk30.unk4[unk30.unk0] = o;
        unk30.unk14[unk30.unk0] = team;
        unk30.unk160[unk30.unk0] = false;
        unk30.unk0++;
    }
}

// 0x8029B498
Struct_80021F3C* Struct_8029A7D0::fn_8029B498(Struct_80021F3C* o, int team) {
    for (int i = 0; i < unk30.unk0; i++) {
        if (unk30.unk14[i] == team) {
            Struct_80021F3C* other = fn_getObject(unk30.unk4[i]);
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
    int i;
    if (unk204.unk31) {
        unk204.unk0.y += unk1F4 * dt;
        Struct_80021F3C* owner = Struct_80023F8C::unk4;
        Struct_80031DC8_Matrix m = owner->fn_matrix();
        Struct_80021F3C* holder = fn_getObject(unk204.unk28);
        if (holder != 0) {
            Struct_80007C74 from = m.pos;
            Struct_80007C74 flat(unk204.unk0.x, 0.0f, unk204.unk0.z);
            float speed = fn_length(flat);
            if (speed < 0.1f) {
                unk204.unk28 = 0;
            } else {
                Struct_80007C74 d = holder->unk6C->unk10.pos;
                d -= from;
                float len = fn_length(d);
                if (len > 1e-6f) {
                    d *= 1.0f / len;
                    d *= speed;
                    unk204.unk0.x = d.x;
                    unk204.unk0.z = d.z;
                } else {
                    unk204.unk28 = 0;
                }
            }
        }
        Struct_80007C74 step = unk204.unk0 * dt;
        Struct_80007C74 newPos(m.pos.x + step.x, m.pos.y + step.y, m.pos.z + step.z);
        Struct_80007C74 pos = m.pos;
        Struct_800146B8* world = owner->unk50->unk58;
        if (unk30.unk164[0]) {
            Struct_80021F3C* keeper = fn_getObject(unk30.unk13C[0]);
            if (keeper != 0) {
                fn_setCollision(keeper, 4);
            }
        }
        if (unk30.unk164[1]) {
            Struct_80021F3C* keeper = fn_getObject(unk30.unk13C[1]);
            if (keeper != 0) {
                fn_setCollision(keeper, 4);
            }
        }
        for (i = 0; i < unk30.unk0; i++) {
            if (unk30.unk150[i] > 0.0f) {
                Struct_80021F3C* o = fn_getObject(unk30.unk4[i]);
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
            //! @bug: adds the raised height of `from` where the same lift of 0.05f was surely meant
            to.y += from.y;
            if (world->fn_80015144(unk1F0, &from, &to, &hit, 4,
                                   (unsigned int)Struct_80023F8C::unk4->unk60[0])) {
                if (fn_8029EF48() < 1) {
                    fn_8029F610("OnWallBounce", fn_length(unk204.unk0));
                }
                unk204.unk28 = 0;
                unk204.unk32 = false;
                float speed = fn_length(unk204.unk0);
                float s = speed;
                if (speed < 0.01f) {
                    s = 0.01f;
                }
                unk204.unk0 *= 1.0f / s;
                s -= unk1FC;
                if (s < 0.0f) {
                    s = 0.0f;
                }
                s *= unk1F8;
                if (unk30.unk166) {
                    s *= 0.125f;
                }
                float along = fn_dot(unk204.unk0, hit.unk0);
                float d = 2.0f * along;
                Struct_80007C74 back = hit.unk0;
                back *= d;
                unk204.unk0 -= back;
                unk204.unk0 *= s;
                unk204.unk0 += hit.unk0 * 0.05f;
                newPos = pos + hit.unk0 * 0.01f;
            }
            from = pos;
            to = pos;
            to.y = newPos.y;
            if (world->fn_80015144(unk1F0, &from, &to, &hit, 4,
                                   (unsigned int)Struct_80023F8C::unk4->unk60[0])) {
                if (unk204.unk0.y < 0.1f * unk1F4) {
                    fn_8029F610("OnGroundBounce", fabsf(unk204.unk0.y));
                }
                hit.unk18 *= 0.9f;
                newPos.y = pos.y * (1.0f - hit.unk18) + newPos.y * hit.unk18;
                unk204.unk0.y = fabsf(unk204.unk0.y);
                unk204.unk0.y -= unk1FC;
                if (unk204.unk0.y < 0.0f) {
                    unk204.unk0.y = 0.0f;
                }
                unk204.unk0.y *= unk1F8;
                Struct_80007C74 flat(unk204.unk0);
                flat.y = 0.0f;
                float speed = fn_length(flat);
                if (speed > 1e-6f) {
                    Struct_80007C74 drop = flat * -1.0f;
                    drop *= 1.0f / speed;
                    drop *= unk200 * dt;
                    if (fn_length(drop) > speed) {
                        flat.z = flat.x = 0.0f;
                    } else {
                        flat += drop;
                    }
                    unk204.unk0.x = flat.x;
                    unk204.unk0.z = flat.z;
                }
            }
        }
        Struct_80104D88_Matrix turn;
        float turnZ = unk204.unk0.x / (2.0f * unk1F0);
        fn_setTurnZ(&turn.unk0, -turnZ * dt);
        fn_800951F8(&m, &turn.unk0);
        float turnX = unk204.unk0.z / (2.0f * unk1F0);
        fn_setTurnX(&turn.unk0, turnX * dt);
        fn_800951F8(&m, &turn.unk0);
        fn_setV3d(&m.pos, newPos);
        m.flags &= ~0x20000;
        RwFrameTransform(owner->unk6C, &m, 0);
        if (fn_length(unk204.unkC) > 1e-6f) {
            unk204.unk0 = unk204.unkC;
        }
        unk204.unk18.y = 0.0f;
        for (int k = 0; k < 2; k++) {
            Struct_80021F3C* keeper = fn_getObject(unk30.unk13C[k]);
            if (keeper != 0) {
                fn_setCollision(keeper, 0);
            }
        }
        if (fn_length(unk204.unk18) > 1e-6f) {
            for (i = 0; i < unk30.unk0; i++) {
                Struct_80021F3C* o = fn_getObject(unk30.unk4[i]);
                if (o != 0) {
                    fn_setCollision(o, 0);
                }
            }
            if (world != 0) {
                Struct_80007C74 push = unk204.unk18 * (1.0f / unk204.unk24);
                pos = newPos;
                fn_set(newPos, pos.x + push.x, pos.y + push.y, pos.z + push.z);
                Struct_80007C74 from = pos;
                Struct_80007C74 to = newPos;
                from.y += 0.05f;
                to.y += 0.05f;
                if (world->fn_80015144(unk1F0, &from, &to, &hit, 4,
                                       (unsigned int)Struct_80023F8C::unk4->unk60[0])) {
                    hit.unk18 *= 0.9f;
                    newPos = newPos * hit.unk18 + pos * (1.0f - hit.unk18);
                }
                float rollZ = (pos.x - newPos.x) / (2.0f * unk1F0);
                fn_setTurnZ(&turn.unk0, rollZ);
                fn_800951F8(&m, &turn.unk0);
                float rollX = (pos.z - newPos.z) / (2.0f * unk1F0);
                fn_setTurnX(&turn.unk0, -rollX);
                fn_800951F8(&m, &turn.unk0);
                fn_setV3d(&m.pos, newPos);
                m.flags &= ~0x20000;
                RwFrameTransform(owner->unk6C, &m, 0);
            }
            for (i = 0; i < unk30.unk0; i++) {
                Struct_80021F3C* o = fn_getObject(unk30.unk4[i]);
                if (o != 0) {
                    fn_setCollision(o, 4);
                }
            }
        }
        for (i = 0; i < unk30.unk0; i++) {
            if (unk30.unk150[i] > 0.0f) {
                Struct_80021F3C* o = fn_getObject(unk30.unk4[i]);
                if (o != 0) {
                    fn_setCollision(o, 4);
                }
            }
        }
    }
    unk204.unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk204.unk18 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk204.unk24 = 0.0f;
    unk204.unk30 = false;
}

// 0x8029C910
// Scores a goal when the ball is past a goal line
void Struct_8029A7D0::fn_8029C910(float dt) {
    for (int k = 0; k < 2; k++) {
        Struct_80104D88_Matrix m = fn_gameMatrix(unk30.unk30[k]);
        Struct_80007C74 p = Struct_80023F8C::unk4->unk6C->unk10.pos;
        fn_80094840(&m.unk0);
        if (p.x * m.unk0.right.z + p.y * m.unk0.up.z + p.z * m.unk0.at.z + m.unk0.pos.z < 0.0f) {
            unk30.unk166 = true;
            if (!unk204.unk33) {
                if (k != unk204.unk2C) {
                    unk204.unk2C ^= 1;
                }
                fn_8029F3B8("OnGoalWillBeScored", unk204.unk2C);
            }
            fn_8029FB48("OnGoalScored", fn_getObject(unk30.unk168), k);
        }
    }
    if (unk204.unk32) {
        unk204.unk33 = false;
        Struct_80007C74 v(unk204.unk0);
        v.y = 0.0f;
        float lenSq = v.fn_lengthSq();
        if (sqrtf(lenSq) < 0.1f) {
            unk204.unk32 = false;
            return;
        }
        fn_normalize(v);
        Struct_80007C74 ball = Struct_80023F8C::unk4->unk6C->unk10.pos;
        for (int i = 0; i < unk30.unk0; i++) {
            Struct_80021F3C* o = fn_getObject(unk30.unk4[i]);
            if (o != 0) {
                Struct_80007C74 d = o->unk6C->unk10.pos;
                d -= ball;
                if (fn_dot(d, v) > -unk1D4) {
                    break;
                }
            }
        }
    }
}

// Makes v a unit vector (a zero one stays zero)
static inline void fn_unit(Struct_80007C74& v) {
    float len = fn_length(v);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// The point x, y, z placed by m
static inline void fn_transform(Struct_80007C74* out, float x, float y, float z,
                                const RwMatrixTag& m) {
    float px = x * m.right.x + y * m.up.x + z * m.at.x + m.pos.x;
    float py = x * m.right.y + y * m.up.y + z * m.at.y + m.pos.y;
    float pz = x * m.right.z + y * m.up.z + z * m.at.z + m.pos.z;
    out->x = px;
    out->y = py;
    out->z = pz;
}

// 0x8029CDC8
// Runs the goal keepers: they go for a ball near their goal, clear it to a team mate, and go back
void Struct_8029A7D0::fn_8029CDC8(float dt) {
    unk30.unk14C += dt;
    if (unk204.unk32) {
        unk30.unk14C = 1.0f + unk1E0;
    } else {
        Struct_80007C74 ball = Struct_80023F8C::unk4->unk6C->unk10.pos;
        for (int k = 0; k < 2; k++) {
            Struct_80021F3C* keeper = fn_getObject(unk30.unk13C[k]);
            if (keeper != 0 && unk30.unk164[k]) {
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(keeper->unk28);
                mover->fn_vt98(unk30.unk144[k]);
                bool go = false;
                // The goal's place, later the ball in the goal area's space and the keeper's place
                Struct_80007C74 p = unk30.unk30[k ^ 1].pos;
                Struct_80007C74 d(ball.x - p.x, ball.y - p.y, ball.z - p.z);
                if (sqrtf(d.fn_lengthSq()) < 4.0f && fn_8029EF48() != 0) {
                    for (int i = 0; i < unk30.unk0; i++) {
                        if (unk30.unk160[i] && unk30.unk14[i] != k) {
                            go = true;
                        }
                    }
                    mover->fn_vt98(2.0f * unk30.unk144[k]);
                }
                Struct_800331EC_Matrix* area = &unk30.unkB0[k ^ 1];
                if (!go) {
                    fn_transform(&p, ball.x, ball.y, ball.z, *area);
                    if (fabsf(p.x) <= 0.5f && fabsf(p.z) <= 0.5f) {
                        if (fn_8029EF48() > 0) {
                            for (int i = 0; i < unk30.unk0; i++) {
                                if (unk30.unk160[i] && unk30.unk14[i] != k) {
                                    go = true;
                                }
                            }
                        } else {
                            go = true;
                        }
                    }
                }
                if (unk30.unk166) {
                    mover->fn_vt54(0);
                } else if (go) {
                    mover->fn_vt8C(&ball);
                    mover->fn_vt6C(2);
                    mover->fn_vt54(1);
                    unk30.unk14C = 0.0f;
                    p = keeper->unk6C->unk10.pos;
                    Struct_80007C74 d = ball - p;
                    float dy = d.y;
                    d.y = 0.0f;
                    if (sqrtf(d.fn_lengthSq()) < 0.35f + unk1F0 && dy < 2.0f) {
                        for (int i = 0; i < unk30.unk0; i++) {
                            if (unk30.unk14[i] == (k ^ 1)) {
                                Struct_80021F3C* o = fn_getObject(unk30.unk4[i]);
                                if (o != 0) {
                                    unk30.unk150[i] = 0.5f;
                                    static_cast<Struct_802A07D8*>(o->unk34)->fn_802A4840();
                                }
                            }
                        }
                        float best = 1000.0f;
                        Struct_80021F3C* target = 0;
                        for (int i = 0; i < unk30.unk0; i++) {
                            if (unk30.unk14[i] == k) {
                                Struct_80021F3C* o = fn_getObject(unk30.unk4[i]);
                                if (o != 0) {
                                    Struct_80007C74 to = o->unk6C->unk10.pos;
                                    to -= p;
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
                            fn_unit(ball);
                            ball *= unk1A4;
                            ball.y = unk1A8;
                            unk204.unk0 = ball;
                        } else {
                            ball = unk30.unk30[k].pos;
                            ball -= p;
                            ball.y = 0.0f;
                            fn_unit(ball);
                            ball *= unk1A4;
                            ball.y = unk1A8;
                            unk204.unk0 = ball;
                        }
                        unk30.unk164[k] = false;
                        unk204.unk28 = target;
                        unk30.unk14C = 0.0f;
                    }
                }
            }
        }
    }
    if (unk30.unk14C > unk1E0 && !unk30.unk166) {
        unk30.unk14C = 0.0f;
        Struct_80007C74 ball = Struct_80023F8C::unk4->unk6C->unk10.pos;
        for (int k = 0; k < 2; k++) {
            unk30.unk164[k] = true;
            Struct_80021F3C* keeper = fn_getObject(unk30.unk13C[k]);
            if (keeper != 0) {
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(keeper->unk28);
                mover->fn_vt98(unk30.unk144[k]);
                Struct_80007C74 from = unk30.unk30[k ^ 1].pos;
                Struct_80007C74 goal = from;
                if (ball.x > from.x) {
                    from.x -= 1.0f;
                } else {
                    from.x += 1.0f;
                }
                Struct_80007C74 d = ball - from;
                if (fn_length(d) > 1e-6f) {
                    fn_unit(d);
                    d *= 2.0f;
                    d += goal;
                    if (unk204.unk32 && k != unk204.unk2C) {
                        d = ball;
                    }
                    Struct_80007C74 to(d.x - keeper->unk6C->unk10.pos.x, 0.0f,
                                       d.z - keeper->unk6C->unk10.pos.z);
                    if (fn_length(to) > 0.25f) {
                        mover->fn_vt8C(&d);
                        mover->fn_vt68(2);
                        mover->fn_vt54(1);
                    }
                }
            }
        }
    } else {
        Struct_80007C74 ball = Struct_80023F8C::unk4->unk6C->unk10.pos;
        for (int k = 0; k < 2; k++) {
            Struct_80021F3C* keeper = fn_getObject(unk30.unk13C[k]);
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
        unk204.unk28 = 0;
        unk204.unk32 = false;
        unk204.unk33 = false;
        Struct_80007C74 d = Struct_80023F8C::unk4->unk6C->unk10.pos;
        d -= *pos;
        float len = fn_length(d);
        if (len < 1e-6f) {
            d.x = 0.0f;
            d.y = 0.0f;
            d.z = 1.0f;
            len = 1.0f;
        }
        d *= 1.0f / len;
        unk204.unkC += d * unk30.unk16C;
        unk204.unkC.y = unk1A0;
    }
}

// 0x8029E108
void Struct_8029A7D0::fn_8029E108(Struct_80007C74* v) {
    if (!unk204.unk30 && !unk30.unk166) {
        unk204.unk18 += *v;
        unk204.unk24 += 1.0f;
    }
}

// 0x8029E164
bool Struct_8029A7D0::fn_8029E164(Struct_80007C74* pos, float r) {
    Struct_80007C74 d = Struct_80023F8C::unk4->unk6C->unk10.pos;
    d -= *pos;
    return fn_length(d) < unk1F0 + r;
}

// 0x8029E294
// Passes to the team mate it faces (or just kicks it the way it's from the passer)
void Struct_8029A7D0::fn_8029E294(Struct_80021F3C* o, int team, float cosAngle, float x) {
    unk204.unk28 = 0;
    unk204.unk32 = false;
    unk204.unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk204.unk18 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk204.unk24 = 0.0f;
    unk204.unk30 = true;
    bool kick = true;
    Struct_80007C74 from = o->unk6C->unk10.pos;
    Struct_80021F3C* mate = fn_8029B498(o, team);
    if (mate != 0) {
        Struct_80007C74 to = mate->unk6C->unk10.pos;
        Struct_80007C74 heading = mate->unk6C->unk10.at;
        Struct_802A07D8* part = static_cast<Struct_802A07D8*>(mate->unk34);
        fn_unit(heading);
        to += heading * part->unk3A0.unk10;
        Struct_80007C74 d(to.x - from.x, 0.0f, to.z - from.z);
        float len = fn_length(d);
        float inv = 1.0f / len;
        d *= inv;
        Struct_80007C74 facing = o->unk6C->unk10.at;
        fn_unit(facing);
        if (fn_dot(facing, d) > cosAngle) {
            kick = false;
            if (len > 1e-6f) {
                d *= inv;
                d.y = 0.0f;
                fn_unit(d);
                d *= unk1A4;
                d.y = unk1A8;
                unk204.unk0 = d;
                unk204.unk28 = mate;
            } else {
                kick = true;
            }
        }
    }
    if (kick) {
        Struct_80007C74 ball = Struct_80023F8C::unk4->unk6C->unk10.pos;
        Struct_80007C74 d = ball;
        d -= from;
        d.y = 0.0f;
        fn_unit(d);
        d *= unk1AC;
        d.y = unk1B0;
        unk204.unk0 = d;
    }
    unk30.unk168 = o;
    unk204.unk2C = fn_8029F064(o);
    fn_8029FB48("OnPass", o, kick ? 0 : 1);
}

// 0x8029EA0C
// Shoots at a team's goal, aimed across it by aim
void Struct_8029A7D0::fn_8029EA0C(float aim, Struct_80021F3C* o, int team) {
    unk204.unk28 = 0;
    unk204.unk32 = true;
    unk204.unkC = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk204.unk18 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk204.unk24 = 0.0f;
    unk204.unk30 = true;
    Struct_80007C74 from = o->unk6C->unk10.pos;
    float w = (1.0f - unk1F0) * aim;
    if (from.x > unk30.unk30[team].pos.x) {
        w *= -1.0f;
    }
    Struct_80007C74 to = fn_toWorld(unk30.unk30[team], Struct_80007C74(w, 0.0f, 0.0f));
    Struct_80007C74 d = to;
    d -= from;
    d.y = 0.0f;
    fn_normalize(d);
    d *= unk1B4;
    d.y = unk1B8;
    unk204.unk0 = d;
    unk204.unk2C = team;
    unk30.unk14C = 1.0f + unk1E0;
    unk30.unk168 = o;
    fn_8029F888("OnGoalShot", o);
}

// 0x8029EC74
void Struct_8029A7D0::fn_8029EC74(Struct_80021F3C* o, bool has) {
    bool had = false;
    bool caught = false;
    bool intercepted = false;
    if (has) {
        Struct_80021F3C* holder = fn_getObject(unk204.unk28);
        if (holder != 0) {
            if (o == holder) {
                caught = true;
            } else {
                intercepted = true;
            }
        }
        unk204.unk28 = 0;
        unk204.unk32 = false;
        unk204.unk33 = false;
        had = fn_8029EE50(o);
    }
    for (int i = 0; i < unk30.unk0; i++) {
        if (fn_getObject(unk30.unk4[i]) == o) {
            unk30.unk160[i] = has;
        }
    }
    if (has) {
        unk30.unk168 = o;
        unk204.unk2C = fn_8029F064(o);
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
    for (int i = 0; i < unk30.unk0; i++) {
        if (fn_getObject(unk30.unk4[i]) == o) {
            return unk30.unk160[i];
        }
    }
    return false;
}

// 0x8029EEC0
bool Struct_8029A7D0::fn_8029EEC0(Struct_80021F3C* o) {
    for (int i = 0; i < unk30.unk0; i++) {
        if (fn_getObject(unk30.unk4[i]) == o) {
            return unk30.unk150[i] <= 0.0f;
        }
    }
    return true;
}

// 0x8029EF48
int Struct_8029A7D0::fn_8029EF48() {
    int n = 0;
    for (int i = 0; i < unk30.unk0; i++) {
        if (unk30.unk160[i]) {
            n++;
        }
    }
    return n;
}

// 0x8029EF84
bool Struct_8029A7D0::fn_8029EF84() {
    for (int i = 0; i < unk30.unk0; i++) {
        if (fn_getObject(unk30.unk4[i]) != 0 && unk30.unk160[i]) {
            return true;
        }
    }
    return false;
}

// 0x8029F000
void Struct_8029A7D0::fn_8029F000(Struct_80021F3C* o, int team) {
    for (int i = 0; i < unk30.unk0; i++) {
        if (fn_getObject(unk30.unk4[i]) == o) {
            unk30.unk14[i] = team;
        }
    }
}

// 0x8029F064
int Struct_8029A7D0::fn_8029F064(Struct_80021F3C* o) {
    for (int i = 0; i < unk30.unk0; i++) {
        if (fn_getObject(unk30.unk4[i]) == o) {
            return unk30.unk14[i];
        }
    }
    return 0;
}

// 0x8029F0D8
bool Struct_8029A7D0::fn_8029F0D8(Struct_80021F3C* o) {
    return fn_getObject(unk204.unk28) == o;
}

// 0x8029F11C
void Struct_8029A7D0::fn_8029F11C(int goal, RwV3d* out) {
    *out = unk30.unk30[goal].pos;
}

static inline void fn_sub(Struct_80007C74& d, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(d, a.x - b.x, a.y - b.y, a.z - b.z);
}

// The way from one place to another
static inline void fn_between(Struct_80007C74& d, const Struct_80007C74& from, const Struct_80007C74& to) {
    fn_sub(d, to, from);
}

// 0x8029F140
bool Struct_8029A7D0::fn_8029F140(float width, int team, const Struct_80007C74* from,
                                  const Struct_80007C74* to, float* out) {
    bool found = false;
    float sum = 0.0f;
    Struct_80007C74 dir = fn_normalized(*to - *from);
    Struct_80007C74 up(0.0f, 1.0f, 0.0f);
    Struct_80007C74 right = fn_cross(dir, up);
    for (int i = 0; i < unk30.unk0; i++) {
        if (unk30.unk14[i] != team) {
            Struct_80021F3C* o = fn_getObject(unk30.unk4[i]);
            if (o != 0) {
                Struct_80007C74 p = o->unk6C->unk10.pos;
                if (fn_dot(dir, p - *to) < 0.0f) {
                    Struct_80007C74 d;
                    fn_between(d, *from, p);
                    if (fn_dot(dir, d) > 0.0f) {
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
    if (script != 0) {
        gmCallScript::AddParamUser(script->fn_8004724C());
    } else {
        gmCallScript::AddParamNull();
    }
}

// 0x8029F3B8
void Struct_8029A7D0::fn_8029F3B8(const char* name, int v) {
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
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
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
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
    Struct_8004729C* otherScript = other->unk24;
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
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
    Struct_8004729C* otherScript = other->unk24;
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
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
    Struct_8004729C* scriptA = a->unk24;
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
    Struct_8004729C* scriptB = b->unk24;
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            fn_addParamObject(scriptA);
            fn_addParamObject(scriptB);
            gmCallScript::End();
        }
    }
}

// The object a script thread belongs to
static inline Struct_80021F3C* fn_thisObject(gmThread* a_thread) {
    return (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
}

// The game of the object a script's function was called on (0 if it isn't the ball)
static inline Struct_8029A7D0* fn_ballOf(gmThread* a_thread) {
    Struct_80021F3C* o = fn_thisObject(a_thread);
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x89) {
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
    fn_setV3d(&m.pos, ball->unk30.unk130);
    m.flags &= ~0x20000;
    RwFrameTransform(ball->Struct_80023F8C::unk4->unk6C, &m, 0);
    ball->unk30.unk166 = false;
    return GM_OK;
}

// 0x802A0350
int fn_802A0350(gmThread* a_thread) {
    Struct_8029A7D0* ball = fn_ballOf(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    ball->unk30.unk167 = true;
    return GM_OK;
}

// 0x802A03E4
int fn_802A03E4(gmThread* a_thread) {
    Struct_8029A7D0* ball = fn_ballOf(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    ball->unk30.unk167 = false;
    return GM_OK;
}

// 0x802A0478
// TipBall(team, power, up): tips it towards the other team's goal
int fn_802A0478(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_INT_PARAM(team, 0);
    GM_CHECK_FLOAT_PARAM(power, 1);
    GM_CHECK_FLOAT_PARAM(up, 2);
    Struct_8029A7D0* ball = fn_ballOf(a_thread);
    if (ball == 0) {
        return GM_EXCEPTION;
    }
    Struct_80007C74 d = ball->unk30.unk30[team ^ 1].pos - ball->Struct_80023F8C::unk4->unk6C->unk10.pos;
    ball->unk204.unk0 = d * power;
    ball->unk204.unk0.y = up;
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
    ball->unk204.unk31 = suspend != 1;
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

// 0x802A07B4
// Only clears the matrix's flags (its base does)
Struct_802A07B4::Struct_802A07B4() {
}
