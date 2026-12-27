// Hook, Line & Cheddar: The manager part: it keeps the players, the lines and the sea mines, turns
// screen positions into world ones, gets players onto lines and off them, keeps lines coming to
// safe places, sinks the sea mines and picks what the computer's players do, with the scripts'
// functions for the manager. The file name and the names in it are made up.
#include "game/minigames/bonus/hooklineandcheddar/unk_802840BC.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802B41DC.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/sound/unk_80071310.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <new>

extern gmType GM_VECTOR3;
inline Struct_80007C74::Struct_80007C74() {}

// The lowest index the sea mines' loop goes back to after one's taken out
#pragma explicit_zero_data on
int lbl_804E6158 = 0;
int lbl_804E615C = 0;
int lbl_804E6160 = 0;
#pragma explicit_zero_data off

// The larger of a and b
static inline int fn_max(int a, int b) {
    return a > b ? a : b;
}

// The state a machine is in ("None" before it's in one)
static inline Struct_80125D00_State* fn_currentState(Struct_80125D00& m) {
    if (m.unk10 == 0) {
        return m.unk8->fn_801258F4("None");
    }
    return m.unk10;
}

// Switches a player to the state with the given name, if it isn't in it. A macro, so the names
// are made in the function that uses it
#define fn_switchState(part, name)                                  \
    if (fn_80125898(fn_currentState((part)->fn_machine()), name)) { \
        (part)->fn_machine().fn_vt0C(name, true, 0.0f);             \
    }

// Frees o at the end of the step
static inline void fn_destroyObject(Struct_8005DF84* world, Struct_80021F3C* o) {
    Struct_80026CAC h(o);
    if (world->unk100.fn_find(h) == -1) {
        world->unk100.fn_80009A94(h);
    }
}

// A matrix that is aligned wherever it's made
struct Struct_8027FFDC_Matrix : public RwMatrixTag {
    Struct_8027FFDC_Matrix(const RwMatrixTag& m) : RwMatrixTag(m) {}
} __attribute__((aligned(16)));

// Moves o's frame to p
static inline void fn_moveTo(Struct_80021F3C* o, const Struct_80007C74& p) {
    Struct_8027FFDC_Matrix m = o->fn_matrix();
    m.pos.x = p.x;
    m.pos.y = p.y;
    m.pos.z = p.z;
    m.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

inline void Struct_8027FFDC::fn_addMine(Struct_80021F3C* mine, int mode, int lane) {
    Struct_802769A0* const manager = fn_manager();
    unk48.fn_add() = mine;
    float z = unk5C.z;
    float y = unk5C.y + manager->unkDC;
    float x;
    if (mode == 1) {
        x = fn_8028171C(lane);
    } else {
        int random;
        do {
            random = rand() % fn_80281714();
        } while (random == unk78);
        x = fn_8028171C(random);
        unk78 = random;
    }
    fn_moveTo(mine, Struct_80007C74(x, y, z));
}

// 0x8028010C
Struct_8027FFDC::~Struct_8027FFDC() {
}

// 0x802801C0
// Makes the manager's part
Struct_8002CE84* fn_802801C0(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_8027FFDC* part = new (fn_800959F4(sizeof(Struct_8027FFDC), 0)) Struct_8027FFDC;
    part->fn_vt10(o);
    fn_8028406C(lbl_804E6770);
    return part;
}

// 0x802802CC
// Releases it
void Struct_8027FFDC::fn_vt0C() {
    this->~Struct_8027FFDC();
    fn_80095A24(this);
}

// 0x80280310
// Steps the game on by dt once all four players are there
void Struct_8027FFDC::fn_vt2C(float dt) {
    if (unk28.unk4 == 4) {
        fn_80281F50();
        fn_80281770();
        fn_802822E8();
        fn_8028265C(dt);
        fn_80282B98();
        for (int i = 0; i < (int)unk28.unk4; i++) {
            fn_80280760(i)->fn_vt2C(dt);
        }
        for (int j = 0; j < (int)unk38.unk4; j++) {
            fn_802807B4(j)->fn_vt2C(dt);
        }
        for (int k = 0; k < (int)unk28.unk4; k++) {
            Struct_802B426C* holder = fn_80280760(k)->fn_80285DF4();
            if (holder != 0) {
                holder->fn_vt2C(dt);
            }
        }
    }
}

// 0x80280434
// Switches it on: finds the camera
bool Struct_8027FFDC::fn_vt14() {
    Struct_802769A0* manager = fn_manager();
    unk58 = manager->unk50->fn_8005E4E0(manager->unk70.fn_80069074());
    fn_80281040();
    return true;
}

// 0x80280484
void Struct_8027FFDC::fn_vt18() {
}

// 0x80280488
void Struct_8027FFDC::fn_80280488(Struct_8004729C* script, const Struct_8009A2A8& name, Struct_80021F3C* a,
                                  Struct_80021F3C* b) {
    if (gmCallScript::BeginObject(name.fn_80069074(), &script->unk18, script->fn_8004724C(), false)) {
        if (a != 0) {
            gmCallScript::AddParamUser(a->unk24->fn_8004724C());
        }
        if (b != 0) {
            gmCallScript::AddParamUser(b->unk24->fn_8004724C());
        }
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x80280760
Struct_802840BC* Struct_8027FFDC::fn_80280760(int i) {
    Struct_80021F3C* o = fn_getObject(unk28[i]);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_802840BC*>(o->unk34);
}

// 0x802807B4
Struct_80276FC0* Struct_8027FFDC::fn_802807B4(int i) {
    Struct_80021F3C* o = fn_getObject(unk38[i]);
    if (o == 0) {
        return 0;
    }
    return static_cast<Struct_80276FC0*>(o->unk34);
}

// 0x80280808
void Struct_8027FFDC::fn_80280808(Struct_80021F3C* player) {
    Struct_80026CAC h(player);
    if (unk28.fn_find(h) == -1) {
        unk28.fn_80009A94(h);
    }
}

// 0x802808C8
int Struct_8027FFDC::fn_802808C8() {
    return unk28.unk4;
}

// 0x802808D0
void Struct_8027FFDC::fn_802808D0(Struct_80021F3C* line) {
    Struct_80026CAC h(line);
    if (unk38.fn_find(h) == -1) {
        unk38.fn_80009A94(h);
    }
}

// 0x80280990
void Struct_8027FFDC::fn_80280990(Struct_80021F3C* line) {
    unk38.fn_remove(Struct_80026CAC(line));
}

// 0x80280A4C
// The point at a depth that's seen at p on the screen ((0.5, 0.5) is its middle)
Struct_80007C74 Struct_8027FFDC::fn_80280A4C(float depth, const Struct_80007C74& p) {
    Struct_80007C74 local;
    local.x = -(p.x - 0.5f) * depth;
    local.y = depth * (-(p.y - 0.5f) * ((float)lbl_804E562C / (float)lbl_804E5628));
    local.z = depth;
    RwMatrixTag* m = RwFrameGetLTM(fn_getObject(unk58)->unk6C);
    Struct_80007C74 out;
    fn_transform(&out, &local, reinterpret_cast<const Struct_80007BC8*>(m));
    return out;
}

// p seen through the view matrix m, in place
static inline void fn_toView(Struct_80007C74* p, const Struct_80007BC8* m) {
    float x;
    float z;
    float y;
    x = p->x * m->unk0.x + p->y * m->unk10.x + p->z * m->unk20.x + m->unk30.x;
    y = p->x * m->unk0.y + p->y * m->unk10.y + p->z * m->unk20.y + m->unk30.y;
    z = p->x * m->unk0.z + p->y * m->unk10.z + p->z * m->unk20.z + m->unk30.z;
    p->x = x;
    p->y = y;
    p->z = z;
}

// 0x80280BA8
// Where p is seen on the screen, and its depth
Struct_80007C74 Struct_8027FFDC::fn_80280BA8(const Struct_80007C74& p) {
    float width = lbl_804E5628;
    float height = lbl_804E562C;
    Struct_80007C74 s = p;
    Struct_8027FFDC_Matrix m = *RwFrameGetLTM(fn_getObject(unk58)->unk6C);
    fn_80094788(reinterpret_cast<Struct_80007BC8*>(&m));
    float aspect = height / width;
    fn_toView(&s, reinterpret_cast<Struct_80007BC8*>(&m));
    s.x = 0.5f + -s.x / s.z;
    s.y = 0.5f + (-s.y / s.z) / aspect;
    return s;
}

// 0x80280DBC
Struct_80007C74 Struct_8027FFDC::fn_80280DBC(float t, const Struct_80007C74& p,
                                             const Struct_802765C8_Wobble* w) {
    // z is never set, but it's multiplied by 0
    Struct_80007C74 s;
    s.x = sinf(t * w->unk0[0]);
    s.y = sinf(t * w->unk0[1]);
    s.x *= w->unk0[2];
    s.y *= w->unk0[3];
    s.z *= 0.0f;
    return p + s;
}

// 0x80280E8C
Struct_80007C74 Struct_8027FFDC::fn_80280E8C(const Struct_80007C74& pos, const Struct_80007C74& offset,
                                             bool useSize, Struct_80007C74* velocity, bool noBottom,
                                             bool noTop) {
    Struct_802769A0* manager = fn_manager();
    const Struct_80007C74& size = useSize ? manager->unkBC : lbl_804C0F60;
    // Half the mover's width, and its height
    Struct_8009D394 box(size.x / 2.0f, size.y);
    Struct_80007C74 d = lbl_804C0F60;
    float left = pos.x + offset.x;
    left -= box.unk0;
    if (left < unk5C.x) {
        if (velocity != 0) {
            velocity->x = 0.0f;
        }
        d.x = unk5C.x - left;
    }
    float right = pos.x + offset.x;
    right += box.unk0;
    if (right > unk68.x) {
        if (velocity != 0) {
            velocity->x = 0.0f;
        }
        d.x = unk68.x - right;
    }
    if (!noTop) {
        float top = pos.y + offset.y;
        top += box.unk4;
        if (top > unk5C.y) {
            if (velocity != 0) {
                velocity->y = 0.0f;
            }
            d.y = unk5C.y - top;
        }
    }
    if (!noBottom) {
        float bottom = pos.y + offset.y;
        if (bottom < unk68.y) {
            if (velocity != 0) {
                velocity->y = 0.0f;
            }
            d.y = unk68.y - bottom;
        }
    }
    return pos + d;
}

// 0x80280FCC
bool Struct_8027FFDC::fn_80280FCC(const Struct_80007C74& p, const Struct_8009D394& margin) {
    // Half the margin's width, and its height
    Struct_8009D394 size = margin;
    size.unk0 /= 2.0f;
    Struct_80007C74 edge;
    edge.x = p.x - size.unk0;
    if (edge.x < unk5C.x) {
        return true;
    }
    edge.x = p.x + size.unk0;
    if (edge.x > unk68.x) {
        return true;
    }
    if (p.y + size.unk4 > unk5C.y) {
        return true;
    }
    if (p.y < unk68.y) {
        return true;
    }
    return false;
}

// 0x80281040
void Struct_8027FFDC::fn_80281040() {
    Struct_802769A0* manager = fn_manager();
    unk5C = fn_80280A4C(11.5f, Struct_80007C74(manager->unkA4, manager->unkAC, 0.0f));
    unk68 = fn_80280A4C(11.5f, Struct_80007C74(manager->unkA8, manager->unkB0, 0.0f));
}

// 0x802812A4
Struct_80007C74 Struct_8027FFDC::fn_802812A4() {
    return unk5C;
}

// 0x802812C0
Struct_80007C74 Struct_8027FFDC::fn_802812C0() {
    return unk68;
}

// 0x802812DC
// The players near the mine are knocked off their lines and blown away
void Struct_8027FFDC::fn_802812DC(Struct_80021F3C* mine) {
    Struct_802769A0* manager = fn_manager();
    Struct_80007C74 p(RwFrameGetLTM(mine->unk6C)->pos);
    for (int i = 0; i < (int)unk28.unk4; i++) {
        Struct_80021F3C* player = fn_getObject(unk28[i]);
        Struct_802840BC* part = fn_partOf<Struct_802840BC>(unk28[i]);
        Struct_80007C74 at(p.x, p.y, part->fn_80286D20().z);
        const Struct_80007C74& pos = part->fn_80286D20();
        if (sqrtf((pos - at).fn_lengthSq()) <= manager->unkE8 && !part->fn_invincible() &&
            (!part->fn_80285EDC() ||
             (part->fn_80285EDC() && part->fn_80285CEC()->unk78 != 2))) {
            if (part->fn_80285EDC()) {
                part->fn_80285D24()->fn_80279648(true);
                part->fn_8028628C();
            }
            if (part->fn_8028630C()) {
                part->fn_80285D70()->fn_80279808(player);
                fn_destroyObject(fn_manager()->unk50, part->fn_80285DBC());
            }
            part->fn_80286A24(mine);
        }
    }
}

// 0x80281688
int Struct_8027FFDC::fn_80281688() {
    return unk48.unk4;
}

// 0x80281690
Struct_80007C74 Struct_8027FFDC::fn_80281690(int i) {
    Struct_80007C74 p(RwFrameGetLTM(fn_getObject(unk48[i])->unk6C)->pos);
    return p;
}

// 0x80281714
int Struct_8027FFDC::fn_80281714() {
    return 5;
}

// 0x8028171C
float Struct_8027FFDC::fn_8028171C(int i) {
    float right = unk68.x;
    float left = unk5C.x;
    float margin = 0.1f * (right - left);
    return 0.25f * i * ((right - margin) - (left + margin)) + (left + margin);
}

// The line that h is a handle to
static inline Struct_802765C8* fn_lineOf(const Struct_80026CAC& h) {
    return static_cast<Struct_802765C8*>(fn_getObject(h));
}

static inline float fn_sq(float x) {
    return x * x;
}

// d = a - b, z worked out first
static inline void fn_sub(Struct_80007C74& d, const Struct_80007C74& a, const Struct_80007C74& b) {
    float z = a.z - b.z;
    float y = a.y - b.y;
    float x = a.x - b.x;
    d.x = x;
    d.y = y;
    d.z = z;
}

// 0x80281770
// Frees the released lines that have gone, and has each player load, release, get on a line, be
// warned of one or be caught by one
void Struct_8027FFDC::fn_80281770() {
    for (int i = 0; i < (int)unk38.unk4; i++) {
        Struct_80021F3C* line = fn_getObject(unk38[i]);
        Struct_80276FC0* linePart = fn_partOf<Struct_80276FC0>(unk38[i]);
        if (linePart->fn_802798CC() && linePart->fn_80279230() && linePart->fn_802798C4() == 0) {
            fn_destroyObject(fn_manager()->unk50, line);
        }
    }
    for (int j = 0; j < (int)unk28.unk4; j++) {
        Struct_80021F3C* player = fn_getObject(unk28[j]);
        Struct_802840BC* part = fn_partOf<Struct_802840BC>(unk28[j]);
        if (part->fn_80285EDC()) {
            if (part->fn_80285EC8()) {
                if (part->fn_8028658C() && part->fn_80285D24()->fn_80279A7C()) {
                    part->fn_80286740();
                    part->fn_80285D24()->fn_80279C8C();
                }
            } else if (part->fn_80285D24()->fn_802798E0()) {
                part->fn_80285D24()->fn_80279D4C(part->fn_802868EC());
                part->fn_802867A8();
                continue;
            }
        }
        Struct_80276FC0* nearest = fn_802837A4(
            static_cast<Struct_802765C8*>(fn_getObject(unk38[0]))->unk15C, part->fn_80286D20());
        for (int k = 0; k < (int)unk38.unk4; k++) {
            Struct_802765C8* line = fn_lineOf(unk38[k]);
            Struct_80276FC0* linePart = fn_partOf<Struct_80276FC0>(unk38[k]);
            if (fn_80280FCC(linePart->fn_8027A12C(), lbl_804E68F0)) {
                continue;
            }
            Struct_80007C74 d;
            fn_sub(d, linePart->fn_8027A12C(), part->fn_80286D20());
            if (!linePart->fn_8027929C() && !part->fn_80285EDC() && !part->fn_8028630C() &&
                (nearest == 0 || nearest == linePart) && d.fn_lengthSq() < line->unk15C * line->unk15C &&
                linePart->fn_802792B0() && part->fn_80285EF0() &&
                (linePart->fn_80279184(false) != player || linePart->fn_80279740() > 1.0f)) {
                bool take = true;
                Struct_802840BC* other;
                if (!part->fn_vt48() && (other = linePart->fn_802791D0(false)) != 0 && !other->fn_vt48() &&
                    linePart->fn_80279740() < 0.5f) {
                    take = false;
                }
                if (take) {
                    linePart->fn_80279480(player, false, false);
                    part->fn_80285FF0(line, false, false);
                }
            }
            if (linePart->fn_802798CC() && !part->fn_8028630C()) {
                float catchSq = fn_sq(line->unk160);
                float distSq = d.fn_lengthSq();
                if (distSq < catchSq) {
                    if (linePart->fn_80279184(false) != player && !part->fn_invincible() &&
                        (!part->fn_80285EDC() ||
                         (part->fn_80285EDC() && part->fn_80285CEC()->unk78 != 2))) {
                        if (part->fn_80285EDC()) {
                            part->fn_80285D24()->fn_80279648(true);
                            part->fn_8028628C();
                        }
                        linePart->fn_80279748(player);
                        part->fn_80286450(line);
                    }
                } else if (d.y >= 0.0f && distSq <= line->unk164 * line->unk164 && distSq > catchSq) {
                    if (!linePart->fn_8027A468(Struct_80026CAC(player)) &&
                        linePart->fn_80279184(false) != player && !part->fn_invincible() &&
                        (!part->fn_80285EDC() ||
                         (part->fn_80285EDC() && part->fn_80285CEC()->unk78 != 2))) {
                        part->fn_802859BC("OnCloseHookingNotification", line, 0);
                        linePart->fn_8027A4C8(Struct_80026CAC(player));
                    }
                }
            }
        }
    }
}

// The world the manager's things are in
static inline Struct_8005DF84* fn_world(Struct_802769A0* manager) {
    return manager->unk50;
}

// 0x80281F50
// A player that's fallen off the screen comes back on a new line
void Struct_8027FFDC::fn_80281F50() {
    for (int i = 0; i < (int)unk28.unk4; i++) {
        Struct_80021F3C* player = fn_getObject(unk28[i]);
        Struct_802840BC* part = fn_partOf<Struct_802840BC>(unk28[i]);
        if (!part->fn_80285EDC() && part->fn_80285E40()) {
            if (part->fn_8028630C()) {
                part->fn_80285D70()->fn_80279808(player);
                fn_destroyObject(fn_world(fn_manager()), part->fn_80285DBC());
            }
            if (!part->fn_8028630C() && !part->fn_80286938()) {
                part->fn_802859BC("OnFallDownOffScreen", 0, 0);
            }
            Struct_80021F3C* line;
            Struct_80276FC0* linePart;
            fn_802836E0(&line, &linePart);
            float depth = linePart->fn_8027A19C(true);
            float x = part->fn_80286DF0();
            Struct_80007C74 p = fn_80280A4C(depth, Struct_80007C74(x, 1.0f, 0.0f));
            linePart->fn_80279FFC(p);
            linePart->fn_80279480(player, true, true);
            part->fn_80285FF0(line, true, true);
        }
    }
}

// 0x802822E8
// Keeps two plain lines coming to safe places
void Struct_8027FFDC::fn_802822E8() {
    Struct_802769A0* manager = fn_manager();
    int count = 0;
    for (int i = 0; i < (int)unk38.unk4; i++) {
        Struct_80021F3C* line = fn_findObject(unk38[i]);
        Struct_80276FC0* linePart = fn_partOf<Struct_80276FC0>(unk38[i]);
        if (static_cast<Struct_802765C8*>(line)->unk78 == 1 && linePart->fn_8027A1DC()) {
            count++;
        }
    }
    for (int j = 0; j < 2 - count; j++) {
        Struct_80276FC0* linePart;
        fn_802836E0(0, &linePart);
        float x;
        float gap = 0.18f;
        do {
            x = fn_randRange(0.25f, 0.75f);
        } while (!(x >= unk74 + gap || x <= unk74 - gap));
        float y = fn_randRange(manager->unkD0.unk0[0], manager->unkD0.unk0[1]);
        Struct_80007C74 p = fn_80280A4C(linePart->fn_8027A19C(true), Struct_80007C74(x, y, 0.0f));
        unk74 = x;
        linePart->fn_8027A320(fn_randRange(manager->unkC8.unk0[0], manager->unkC8.unk0[1]), p);
    }
}

// 0x8028265C
// Sinks the sea mines; one that touches a player is told to its script
void Struct_8027FFDC::fn_8028265C(float dt) {
    Struct_802769A0* const manager = fn_manager();
    for (int i = 0; i < (int)unk48.unk4; i++) {
        Struct_80021F3C* mine = fn_findObject(unk48[i]);
        if (mine == 0) {
            unk48.fn_removeAt(i);
            i = fn_max(i - 1, lbl_804E6158);
            continue;
        }
        Struct_80007C74 p(RwFrameGetLTM(mine->unk6C)->pos);
        Struct_8027FFDC_Matrix m = mine->fn_matrix();
        Struct_80007C74 moved = p + Struct_80007C74(0.0f, -manager->unkD8, 0.0f) * dt;
        m.pos.x = moved.x;
        m.pos.y = moved.y;
        m.pos.z = moved.z;
        m.flags &= ~0x20000;
        RwFrameTransform(mine->unk6C, &m, 0);
        if (p.y < unk68.y - manager->unkE0) {
            unk48.fn_removeAt(i);
            i = fn_max(i - 1, lbl_804E615C);
            continue;
        }
        for (int j = 0; j < (int)unk28.unk4; j++) {
            Struct_80021F3C* player = fn_getObject(unk28[j]);
            Struct_802840BC* part = fn_partOf<Struct_802840BC>(unk28[j]);
            Struct_80007C74 at(p.x, p.y, part->fn_80286D20().z);
            const Struct_80007C74& pos = part->fn_80286D6C(static_cast<Struct_80276CE4*>(player)->unkBC.unk4);
            if (sqrtf((pos - at).fn_lengthSq()) <=
                    manager->unkE4 && !part->fn_invincible() &&
                (!part->fn_80285EDC() ||
                 (part->fn_80285EDC() && part->fn_80285CEC()->unk78 != 2))) {
                fn_80280488(mine->unk24, "OnPlayerCollide", player, 0);
                unk48.fn_removeAt(i);
                i = fn_max(i - 1, lbl_804E6160);
            }
        }
    }
}

// How many cheese lines there are that haven't been used
static inline int fn_cheeseCount(Struct_8027FFDC* m) {
    int count = 0;
    for (int i = 0; i < (int)m->unk38.unk4; i++) {
        Struct_802765C8* line = static_cast<Struct_802765C8*>(fn_getObject(m->unk38[i]));
        Struct_80276FC0* linePart = fn_partOf<Struct_80276FC0>(m->unk38[i]);
        if (line->unk78 == 0 && linePart->fn_8027A1B4()) {
            count++;
        }
    }
    return count;
}

// The n'th cheese line that hasn't been used (none if there are fewer)
static inline Struct_80026CAC fn_cheeseLine(Struct_8027FFDC* m, int n) {
    int count = 0;
    for (int i = 0; i < (int)m->unk38.unk4; i++) {
        Struct_802765C8* line = static_cast<Struct_802765C8*>(fn_getObject(m->unk38[i]));
        Struct_80276FC0* linePart = fn_partOf<Struct_80276FC0>(m->unk38[i]);
        if (line->unk78 == 0 && linePart->fn_8027A1B4()) {
            if (count == n) {
                return m->unk38[i];
            }
            count++;
        }
    }
    return Struct_80026CAC();
}

// 0x80282B98
// Picks what each computer player does: knocking another off, wandering, going for the cheese, or
// dodging mines and hooks
void Struct_8027FFDC::fn_80282B98() {
    for (int i = 0; i < (int)unk28.unk4; i++) {
        Struct_80021F3C* player = fn_getObject(unk28[i]);  // not used
        Struct_802840BC* part = fn_partOf<Struct_802840BC>(unk28[i]);
        if (part->fn_vt48()) {
            continue;
        }
        if (part->fn_80285EDC()) {
            if (unk48.unk4 != 0 && part->fn_80285CEC()->unk78 != 2) {
                part->fn_80286E10(true);
            } else {
                part->fn_80286E10(false);
            }
            if (part->fn_80285CEC()->unk78 != 2) {
                for (int j = 0; j < (int)unk28.unk4; j++) {
                    if (j != i) {
                        Struct_802840BC* other = fn_partOf<Struct_802840BC>(unk28[j]);
                        if (!fn_80125898(fn_currentState(other->fn_machine()), "LineLoaded") &&
                            part->fn_80286FD4(other->fn_80286D20())) {
                            part->fn_80286F00(other);
                            break;
                        }
                    }
                }
            }
            int mode = part->fn_80287164();
            if (mode == -1) {
                mode = part->fn_8028716C();
            }
            if (mode == 0) {
                fn_switchState(part, "AILineWanderingDumb");
            } else if (mode == 1) {
                if (part->fn_802872AC()) {
                    if (part->fn_80287298() <= 0.0f) {
                        fn_switchState(part, "AILineCheeseMovement");
                        if (part->fn_802872F0()) {
                            part->fn_80285D24()->fn_80279648(false);
                            part->fn_8028628C();
                        }
                    }
                } else if (fn_cheeseCount(this) != 0) {
                    part->fn_802872A0(fn_cheeseLine(this, 0));
                    part->fn_machine().fn_vt0C("AILineCheeseReaction", true, 0.0f);
                } else {
                    fn_switchState(part, "AILineWanderingPersuingCheese");
                }
            } else if (mode == 2) {
                if (!part->fn_80287774()) {
                    part->fn_80287768(fn_802833E0(part));
                }
                if (part->fn_80287774() && part->fn_802877AC()) {
                    part->fn_80285D24()->fn_80279D4C(part->fn_802868EC());
                    part->fn_802867A8();
                }
            } else if (mode == 3) {
                fn_switchState(part, "AILineEvadeSeaMines");
            } else if (mode == 4) {
                fn_switchState(part, "AILineEvadeHooking");
            }
        } else if (!part->fn_80287CE4()) {
            part->fn_80287CD8(fn_80283588(part));
        }
    }
}

// 0x802833E0
Struct_80026CAC Struct_8027FFDC::fn_802833E0(Struct_802840BC* part) {
    Struct_80009A94<Struct_80026CAC> players;
    for (int i = 0; i < (int)unk28.unk4; i++) {
        Struct_80021F3C* player = fn_getObject(unk28[i]);
        Struct_802840BC* other = fn_partOf<Struct_802840BC>(unk28[i]);
        if (part->fn_802874F4(other) && !other->fn_invincible()) {
            players.fn_add() = player;
        }
    }
    int count = players.unk4;
    if (count != 0) {
        return players[rand() % count];
    }
    return Struct_80026CAC();
}

// 0x80283588
Struct_80026CAC Struct_8027FFDC::fn_80283588(Struct_802840BC* part) {
    Struct_80009A94<Struct_80026CAC> lines;
    for (int i = 0; i < (int)unk38.unk4; i++) {
        Struct_80021F3C* line = fn_getObject(unk38[i]);  // not used
        Struct_80276FC0* linePart = fn_partOf<Struct_80276FC0>(unk38[i]);
        if (part->fn_80287B0C(linePart)) {
            lines.fn_80009A94(unk38[i]);
        }
    }
    int count = lines.unk4;
    if (count != 0) {
        return lines[rand() % count];
    }
    return Struct_80026CAC();
}

// The name of the layer that the manager's things are made in
static inline const char* fn_layerName(Struct_802769A0* manager) {
    const char* name = manager->unk60[0]->unk2C->unk8;
    return name;
}

// 0x802836E0
bool Struct_8027FFDC::fn_802836E0(Struct_80021F3C** object, Struct_80276FC0** part) {
    Struct_802769A0* manager = fn_manager();
    const char* layer = fn_layerName(manager);
    Struct_80021F3C* line =
        manager->unk50->fn_vt48(manager->fn_80276C68().fn_80069074(), 0, layer, true);
    if (line == 0) {
        return false;
    }
    if (object != 0) {
        *object = line;
    }
    if (part != 0) {
        *part = static_cast<Struct_80276FC0*>(line->unk34);
    }
    return true;
}

// 0x802837A4
Struct_80276FC0* Struct_8027FFDC::fn_802837A4(float radius, const Struct_80007C74& p) {
    float radiusSq = radius * radius;
    for (int i = 0; i < (int)unk38.unk4; i++) {
        Struct_80021F3C* line = fn_getObject(unk38[i]);  // not used
        Struct_80276FC0* linePart = fn_partOf<Struct_80276FC0>(unk38[i]);
        const Struct_80007C74& at = linePart->fn_8027A12C();
        Struct_80007C74 d(at.x - p.x, at.y - p.y, at.z - p.z);
        if (linePart->fn_8027A1B4() && !fn_80280FCC(linePart->fn_8027A12C(), lbl_804E68F0) &&
            !linePart->fn_8027929C() && d.fn_lengthSq() < radiusSq && linePart->fn_802792B0()) {
            return linePart;
        }
    }
    return 0;
}

// Gets a player onto a line, if both can
static inline bool fn_attach(Struct_80021F3C* player, Struct_80021F3C* line) {
    Struct_802840BC* part = static_cast<Struct_802840BC*>(player->unk34);
    Struct_80276FC0* linePart = static_cast<Struct_80276FC0*>(line->unk34);
    if (!part->fn_80285EF0() || !linePart->fn_802792B0()) {
        return false;
    }
    part->fn_80285FF0(line, true, false);
    linePart->fn_80279480(player, true, false);
    return true;
}

// 0x802839C0
// HLC_Manager_AttachPlayerToLine(player, line): puts a player on a line
int fn_802839C0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, player, 0);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, line, 1);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    if (o->unk34 == 0) {
        return GM_EXCEPTION;
    }
    if (player->fn_vt44() != 0x86 || line->fn_vt44() != 0x87) {
        return GM_EXCEPTION;
    }
    if (!fn_attach(player, line)) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x80283B44
// HLC_Manager_RegisterSeaMine(mine, mode, lane): drops a sea mine
int fn_80283B44(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, mine, 0);
    GM_CHECK_INT_PARAM(mode, 1);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8027FFDC* part = static_cast<Struct_8027FFDC*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (mode == 1) {
        GM_CHECK_INT_PARAM(lane, 2);
        part->fn_addMine(mine, mode, lane);
    } else {
        part->fn_addMine(mine, mode, -1);
    }
    return GM_OK;
}

// 0x80283FCC
// HLC_Manager_AttachPlayerToLine: attaches a player to a line
int fn_80283FCC(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, line, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8027FFDC* manager = static_cast<Struct_8027FFDC*>(o->unk34);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->fn_802812DC(line);
    return GM_OK;
}

// The manager's script functions
gmFunctionEntry lbl_803A1360[] = {
    {"HLC_Manager_AttachPlayerToLine", fn_802839C0},
    {"HLC_Manager_RegisterSeaMine", fn_80283B44},
    {"HLC_Manager_SeaMineExplosion", fn_80283FCC},
};

// 0x8028406C
// Registers the manager's script functions
void fn_8028406C(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A1360, 3);
}
