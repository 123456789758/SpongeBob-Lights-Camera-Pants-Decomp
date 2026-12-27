// Loot Scootin': The mode part of the claw: it chases a player, grabs them, carries them along a
// path and drops them. The file name and the names in it are made up.
#include "game/system/unk_800CB2A0.h"
#include "game/objects/unk_800DC2D4.h"
#include "game/movies/unk_8028AE88.h"
#include "game/minigames/bonus/lootscootin/unk_8028B908.h"
#include "game/minigames/bonus/lootscootin/unk_8028BA9C.h"
#include "game/minigames/bonus/lootscootin/unk_802938FC.h"
#include "game/minigames/bonus/lootscootin/unk_8028FAF4.h"
#include "game/minigames/bonus/lootscootin/unk_802695B0.h"
#include "game/minigames/bonus/lootscootin/unk_80263950.h"
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800C5BDC.h"
#include "game/util/unk_801B81FC.h"
#include "game/util/unk_8019B028.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801AB774.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/unk_80027BDC.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/memory/unk_8009597C.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "engine/math/unk_80093884.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/minigames/jail/breakinout/unk_802350B4.h"

extern "C" int stricmp(const char* a, const char* b);
// (declared as unk_800BE874.cpp declares them)
extern "C" RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);

inline Struct_80007C74::Struct_80007C74() {}

// The object h is a handle to, as a T (0 if it's gone)
template <class T>
static inline T* fn_cast(const Struct_80026CAC& handle)
{
    Struct_80026CAC h(handle);
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return static_cast<T*>(o);
    }
    return 0;
}

// The larger of the two
static inline float fn_max(float a, float b)
{
    return b > a ? b : a;
}

// Makes v's length one (zero stays zero)
static inline void fn_normalize(Struct_80007C74& v)
{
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

// How far a is from b on the level
template <class A, class B>
static inline float fn_flatDistance(const A& a, const B& b)
{
    float dx = a.x - b.x;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dz * dz);
}

// How far a is from o on the level
static inline float fn_flatDistanceTo(const Struct_80007C74& a, const Struct_80021F3C* o)
{
    const Struct_80007C74& b = fn_posOf(o);
    float dx = a.x - b.x;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dz * dz);
}

// The player h is a handle to (0 if it's gone or isn't one)
static inline Struct_802695B0* fn_objectOfPlayer(const Struct_80026CAC& h) {
    return fn_cast<Struct_802695B0>(h);
}

// Whether h is a handle to a player
static inline bool fn_isPlayer(const Struct_80026CAC& h) { return fn_objectOfPlayer(h) != 0; }

// The player part of the player h is a handle to (0 if they're gone)
static inline Struct_80263950* fn_playerOf(const Struct_80026CAC& h)
{
    Struct_802695B0* o = fn_cast<Struct_802695B0>(h);
    return o != 0 ? o->fn_80269728() : 0;
}

// Puts o's frame at m
static inline void fn_transformFrame(Struct_80021F3C* o, Struct_80031DC8_Matrix* m)
{
    m->flags &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// The same, straightening m out first
static inline void fn_setFrame(Struct_80021F3C* o, Struct_80031DC8_Matrix* m)
{
    RwMatrixOptimize(m, 0);
    m->flags &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

static inline Struct_800331EC* fn_moverOf(const Struct_80026CAC& h) {
    Struct_802695B0* o = fn_cast<Struct_802695B0>(h);
    return o != 0 ? static_cast<Struct_800331EC*>(o->unk28) : 0;
}

// 0x8028BA9C
Struct_8028BA9C::Struct_8028BA9C() : Struct_8002CE84(0, 4, 0)
{
    unk23C.fn_8001CC78(0.25f, 0.25f);
    unk23C.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
    unk23C.unk1C = fn_8028C630;
    unk23C.unk20 = fn_8028C770;
    for (int i = 0; i < 8; i++) {
        unk23C.fn_8001CCD4(&unkB8[i]);
    }
    unk23C.fn_8001CC84();
    unk4C.x = 0.0f;
    unk4C.y = 0.0f;
    unk4C.z = 0.0f;
    unk58 = 0;
    unk48 = 0.0f;
    unk5C.x = 0.0f;
    unk5C.y = 0.0f;
    unk5C.z = 0.0f;
    unk68.x = 0.0f;
    unk68.y = 0.0f;
    unk68.z = 0.0f;
    unk74.x = 0.0f;
    unk74.y = 0.0f;
    unk74.z = 0.0f;
    unk80 = 0.0f;
    unk34 = 3.4028235e38f;
    unk38 = 6.2831855f;
    unk88 = 0.0f;
    unk8C = 0.0f;
    unk90 = 0.0f;
    unk94 = 0.0f;
    unk98 = false;
    unkA4 = false;
    unkA8 = 0.0f;
    unk9C.unk0 = 0;
    unk28.unk0 = 0;
    unkA0 = 1.0f;
    unk2C = 0;
    unk238 = 0;
    unk3C.x = 0.0f;
    unk3C.y = 0.0f;
    unk3C.z = 0.0f;
    unk99 = false;
    unk9A = false;
}

// 0x8028BC48
Struct_8028BA9C::~Struct_8028BA9C()
{
    if (unk28.unk0 != 0) {
        fn_8028C8C4();
    }
}

// 0x8028BD00
// Makes o's claw part
Struct_8002CE84* fn_8028BD00(Struct_80021F3C* o, Struct_8028BD00_Data* data)
{
    Struct_8028BA9C* p = (Struct_8028BA9C*)fn_800959F4(sizeof(Struct_8028BA9C), 0);
    new (p) Struct_8028BA9C();
    p->fn_vt10(o);
    p->unk314 = data->unk78;
    fn_8028F8C0(lbl_804E6770);
    return p;
}

// 0x8028BDD8
void Struct_8028BA9C::fn_vt0C()
{
    this->~Struct_8028BA9C();
    fn_80095A24(this);
}

// 0x8028BE1C
// Does what its state says, keeps the player on the hook and notes which side of the camera it's on
void Struct_8028BA9C::fn_vt2C(float dt)
{
    unk68 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    if (unk9A) {
        return;
    }
    if ((unk2C == 2 || unk2C == 3) && fn_8028C38C() == 0) {
        fn_8028C87C();
    }
    switch (unk2C) {
    case 1:
        fn_8028CE88(dt);
        break;
    case 2:
        fn_8028D1BC(dt);
        break;
    case 3:
        fn_8028E7D4(dt);
        break;
    case 4:
        fn_8028E89C(dt);
        break;
    case 5:
        fn_8028EE18(dt);
        break;
    case 6:
        fn_8028F14C(dt);
        break;
    case 7:
        fn_8028F1F0(dt);
        break;
    }
    bool move = false;
    Struct_80263950* player = fn_8028C424();
    if (player != 0 && player->fn_80268394(Struct_80021F3C(fn_owner()->unk58, 0))) {
        if (unk2C != 2) {
            move = true;
        }
    } else if (unk2C == 3) {
        move = true;
    }
    if (move) {
        Struct_80007C74 pos(fn_posOf(fn_owner()));
        Struct_80007C74 grip = fn_8028D008();
        Struct_80007C74 hang = unk3C;
        fn_8019BD48(&fn_owner()->unk6C->unk10, &hang);
        Struct_80007C74 delta = pos - grip - hang;
        fn_8028CC98(&delta);
    }
    unk74 = unk68 * (1.0f / dt);
    unk88 += dt;
    if (fn_8028C4F8()) {
        if (unk90 > 0.0f) {
            fn_8028C3C4();
        }
        unk8C += dt;
        unk90 = 0.0f;
    } else {
        if (unk8C > 0.0f) {
            fn_8028C3C4();
        }
        unk90 += dt;
        unk8C = 0.0f;
    }
    fn_8028F2EC(dt);
}

// 0x8028C168
// Finds its hook, its manager and the drop points
bool Struct_8028BA9C::fn_vt14()
{
    Struct_8001DA18* anim = fn_owner()->unk30;
    if (anim != 0) {
        anim->unkB0 = &unk23C;
    }
    for (Struct_8002CF54* c = fn_owner()->unk3C->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
        if (c->fn_80023F9C()->unk38 == 0) {
            unk9C = c->fn_80023F9C()->unk58;
        }
    }
    if (fn_owner()->unk38 != 0) {
        fn_owner()->fn_80023934(false);
    }
    fn_owner()->unk28->fn_vt68(0x200);
    unkAC = fn_posOf(fn_owner());
    fn_8028CAA8(0, true);
    Struct_8028B908* manager = static_cast<Struct_8028B908*>(fn_8028F470());
    Struct_80026CAC owner = fn_owner()->unk58;
    manager->fn_8028BA7C()->unkAC = owner;
    fn_8028C3C4();
    Struct_80009A94<Struct_80021F3C*> points;
    fn_80238130(&points, unk314.unk20, 1, 2, true);
    unk344.fn_resize(points.unk4);
    unk344.fn_resize(0);
    for (unsigned int i = 0; i < points.unk4; i++) {
        unk344.fn_80009A94(points.unk0[i]->unk58);
    }
    return true;
}

// 0x8028C388
void Struct_8028BA9C::fn_vt18()
{
}

// 0x8028C38C
Struct_80021F3C* Struct_8028BA9C::fn_8028C38C()
{
    return fn_getObject(unk28);
}

// 0x8028C3C4
// Picks how long it waits before turning about
void Struct_8028BA9C::fn_8028C3C4()
{
    unk94 = fn_randRange(0.3f, 0.7f);
}

// 0x8028C424
// The player it's after (0 if none)
Struct_80263950* Struct_8028BA9C::fn_8028C424()
{
    Struct_802695B0* o = fn_cast<Struct_802695B0>(unk28);
    if (o == 0) {
        return 0;
    }
    return o->fn_80269728();
}

// 0x8028C49C
// Makes it carry the player about
void Struct_8028BA9C::fn_8028C49C()
{
    unk58 = 3;
    if (!fn_owner()->unk38->unk2C_80) {
        fn_8028CAA8(1, false);
    } else {
        fn_8028CAA8(4, false);
    }
}

// Which side of plane p is on (1 in front, 2 behind, 0 on it)
static inline int fn_sideOf(const Struct_8000DCDC& plane, const Struct_80007C74& p)
{
    float d = plane.unk0.x * p.x + plane.unk0.y * p.y + plane.unk0.z * p.z - plane.unkC;
    if (d > 1e-6f) {
        return 1;
    }
    if (d < -1e-6f) {
        return 2;
    }
    return 0;
}

// 0x8028C4F8
// Whether it's in front of the camera's near plane while it's shown
bool Struct_8028BA9C::fn_8028C4F8()
{
    const Struct_80007C74& at = fn_posOf(fn_owner());
    Struct_80007C74 up(0.0f, 3.2f, 0.0f);
    Struct_80007C74 p(at.x + up.x, at.y + up.y, at.z + up.z);
    Struct_8000DCDC plane = fn_8010CF2C(lbl_804E6A20->fn_first());
    bool front = fn_owner()->unk38->unk30 == fn_owner()->unk50->unk8;
    if (front) {
        front = fn_sideOf(plane, p) != 2;
    }
    return front;
}

// 0x8028C630
// Sets the claw's animations up
void Struct_8028BA9C::fn_8028C630(void* data)
{
    Struct_8028BA9C* claw = static_cast<Struct_8028BA9C*>(data);
    claw->unkB8[0].unk14 = 2;
    claw->unkB8[0].unk28 = "Idle";
    claw->unkB8[1].unk14 = 8;
    claw->unkB8[1].unk1C = 0.25f;
    claw->unkB8[1].unk28 = "GrabSpongeBob";
    claw->unkB8[3].unk14 = 8;
    claw->unkB8[3].unk1C = 0.25f;
    claw->unkB8[3].unk28 = "GrabSandy";
    claw->unkB8[2].unk14 = 8;
    claw->unkB8[2].unk1C = 0.25f;
    claw->unkB8[2].unk28 = "GrabSquidward";
    claw->unkB8[4].unk14 = 8;
    claw->unkB8[4].unk1C = 0.25f;
    claw->unkB8[4].unk28 = "GrabPlankton";
    claw->unkB8[5].unk14 = 8;
    claw->unkB8[5].unk1C = 0.25f;
    claw->unkB8[5].unk28 = "GrabPatrick";
    claw->unkB8[6].unk14 = 8;
    claw->unkB8[6].unk1C = 0.25f;
    claw->unkB8[6].unk28 = "GrabKrabs";
    claw->unkB8[7].unk14 = 8;
    claw->unkB8[7].unk1C = 0.25f;
    claw->unkB8[7].unk28 = "ProdDeck";
}

// 0x8028C770
// The animations' events: "grab" closes on the player, or knocks the things around down
void Struct_8028BA9C::fn_8028C770(void* data, Struct_8001C9D4* s, const char* event)
{
    Struct_8028BA9C* claw = static_cast<Struct_8028BA9C*>(data);
    if (stricmp(event, "grab") == 0) {
        if (claw->unk2C == 6) {
            claw->fn_8028C998();
        } else if (claw->unk99) {
            Struct_802695B0* o = fn_cast<Struct_802695B0>(claw->unk28);
            if (o != 0) {
                o->fn_80269728()->fn_8026839C();
                claw->unk99 = false;
            }
        }
    }
}

// 0x8028C838
void Struct_8028BA9C::fn_8028C838()
{
    unk23C.fn_8001D32C(unk314.unk24);
}

// 0x8028C860
// Its velocity
Struct_80007C74 Struct_8028BA9C::fn_8028C860()
{
    return unk74;
}

// 0x8028C87C
// Lets go of a player who's gone, and leaves
void Struct_8028BA9C::fn_8028C87C()
{
    fn_8028C8C4();
    if (unk28.unk0 == 0) {
        fn_8028CAA8(7, false);
    }
}

// 0x8028C8C4
// Lets go of the player
void Struct_8028BA9C::fn_8028C8C4()
{
    Struct_802695B0* o = fn_cast<Struct_802695B0>(unk28);
    if (o != 0) {
        o->fn_80269728()->fn_8026433C(0);
        if (!o->fn_80269728()->fn_80268394(Struct_80021F3C(fn_owner()->unk58, 0))) {
            unk28.unk0 = 0;
        }
    }
}

// The same, squared
static inline float fn_flatDistanceSq(const Struct_80007C74& a, const Struct_80007C74& b) {
    float dx = a.x - b.x;
    float dz = a.z - b.z;
    return dx * dx + dz * dz;
}

// 0x8028C998
// Knocks down the players near where it hits the deck
void Struct_8028BA9C::fn_8028C998()
{
    fn_800DA790(fn_owner(), "OnProdDeck");
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    float range = unk314.unk1C * unk314.unk1C;
    Struct_80009A94<Struct_80026CAC>& list = world->unk18C;
    for (int i = 0; i < list.unk4; i++) {
        Struct_802695B0* o = fn_cast<Struct_802695B0>(list[i]);
        if (o != 0) {
            Struct_80021F3C* self = fn_owner();
            if (fn_flatDistanceSq(fn_posOf(self), fn_posOf(o)) < range) {
                o->fn_80269728()->fn_80268334(self);
            }
        }
    }
}

// 0x8028CAA8
// Changes what it's doing
void Struct_8028BA9C::fn_8028CAA8(int state, bool force)
{
    if (unk2C == state && !force) {
        return;
    }
    int& current = unk2C;
    int old = current;
    current = state;
    switch (old) {
    case 0:
        fn_owner()->unk38->fn_80023FD4(true);
        break;
    }
    switch (state) {
    case 0:
        fn_owner()->unk38->fn_80023FD4(false);
        break;
    case 2:
        fn_owner()->unk28->fn_vt54(0);
        unk5C = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk84.unk0 = 0;
        unk80 = 0.0f;
        unk98 = false;
        unkA8 = fn_randRange(unk314.unk8, unk314.unkC);
        break;
    case 1:
        fn_8028CE88(0.0f);
        fn_800DA790(fn_owner(), "OnActivated");
        break;
    case 3:
        fn_8028E3B4();
        fn_800DA790(fn_owner(), "OnLiftPlayer");
        break;
    case 7:
        fn_8028F150();
        fn_800DA790(fn_owner(), "OnEnterStateLeaveScreen");
        break;
    case 4:
        fn_8028E7D8();
        break;
    case 5:
        fn_8028EC0C();
        break;
    case 6:
        fn_800DA790(fn_owner(), "OnEnterStateProdGround");
        break;
    }
    unk34 = 3.4028235e38f;
    unk38 = 6.2831855f;
    unk88 = 0.0f;
    unkA4 = false;
}

// 0x8028CC98
// Moves the player by delta (putting them in the room again if they aren't a player any more)
void Struct_8028BA9C::fn_8028CC98(const Struct_80007C74* delta)
{
    if (fn_cast<Struct_802695B0>(unk28) != 0) {
        fn_moverOf(unk28)->fn_vt118(delta, false);
    } else {
        Struct_80021F3C* o = fn_getObject(unk28);
        if (o != 0 && o->unk50 != 0 && o->unk60[0] != 0) {
            Struct_80031DC8_Matrix m = o->unk6C->unk10;
            Struct_80007C74 pos(m.pos.x + delta->x, m.pos.y + delta->y, m.pos.z + delta->z);
            m.pos.x = pos.x;
            m.pos.y = pos.y;
            m.pos.z = pos.z;
            o->unk50->fn_8005F8B8(o, o->unk60[0], &m);
        }
    }
}

// 0x8028CE88
// Waits above its starting point until it can be seen
void Struct_8028BA9C::fn_8028CE88(float dt)
{
    Struct_80042090_Sphere sphere;
    if (fn_owner()->unk38->fn_vt48(&sphere)) {
        unkAC = fn_80290BFC(unkAC);
        unkAC.y += 0.2f;
        unkAC.y += 5.0f;
        Struct_80031DC8_Matrix m = fn_owner()->fn_matrix();
        m.pos.x = unkAC.x;
        m.pos.y = unkAC.y;
        m.pos.z = unkAC.z;
        m.flags &= ~0x20000;
        RwFrameTransform(fn_owner()->unk6C, &m, 0);
        if (fn_owner()->unk38 != 0) {
            fn_owner()->fn_80023934(true);
        }
        fn_8028CAA8(4, false);
    }
}

// 0x8028D008
// Where the player's hands are from the hook (or the top of whatever else it holds)
Struct_80007C74 Struct_8028BA9C::fn_8028D008()
{
    if (fn_isPlayer(unk28)) {
        Struct_80007C74 hands = fn_cast<Struct_802695B0>(unk28)->fn_80269728()->fn_80267DF4();
        hands -= fn_posOf(fn_getObject(unk9C));
        return hands;
    }
    Struct_80021F3C* o = fn_getObject(unk28);
    Struct_80007C74 top(0.0f, 0.0f, 0.0f);
    if (o != 0) {
        if (o->unk2C != 0) {
            Struct_80009DAC* c = o->unk2C->unk14;
            if (c != 0) {
                top = *c->fn_center();
                top.y += 0.8f * c->fn_extent()->y;
            }
        }
    }
    return top;
}

// Its speed now
static inline float fn_speedOf(const Struct_8028BA9C* o) {
    return o->unk314.unk0 * o->unkA0;
}

// Where the hands of the player hooked are from the hook
static inline Struct_80007C74 fn_hands(Struct_8028BA9C* claw)
{
    Struct_80007C74 hands = fn_deref<Struct_802695B0>(claw->unk28)->fn_80269728()->fn_80267DF4();
    hands -= fn_posOf(fn_getObject(claw->unk9C));
    return hands;
}

// The best player ahead of the claw to grab, and how good (best)
static inline Struct_80026CAC fn_ahead(Struct_8028BA9C* claw, float* best)
{
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    return fn_80238028(world->unk18C, claw, fn_8028F630, fn_801B2214, fn_8028F5B8, claw, best);
}

// The player nearest to the claw (0 if there's none)
static inline Struct_802695B0* fn_nearest(Struct_8028BA9C* claw)
{
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    const Struct_80026CAC& nearest =
        fn_80238028(world->unk18C, &fn_posOf(claw->fn_owner()), fn_8019B578,
                    fn_801B2214, fn_8028F5B8, claw, 0);
    return fn_deref<Struct_802695B0>(nearest);
}

// 0x8028D1BC
// Chases a player: heads for them, picks the best one to grab and closes on them
void Struct_8028BA9C::fn_8028D1BC(float dt)
{
    Struct_802695B0* o = fn_deref<Struct_802695B0>(unk28);
    Struct_80007C74 pos(fn_posOf(fn_owner()));
    float speed = fn_speedOf(this);
    Struct_80007C74 target = fn_hands(this);
    float reach = unk314.unk18;
    Struct_80007C74 ahead = o->fn_80269728()->fn_80267F6C();
    ahead = ahead * reach;
    Struct_80007C74 goal(target.x + ahead.x, 0.0f, target.z + ahead.z);
    goal.y = target.y + 0.2f;
    if (o->fn_80269728()->fn_80268154()) {
        if (unk84.unk0 != 0) {
            fn_8028CAA8(7, false);
        } else {
            Struct_802695B0* p = fn_nearest(this);
            float range = unk314.unk4;
            float left = unkA8 - unk88;
            if (left > 0.0f) {
                range += left * (unk314.unk4 * unkA0);
            }
            if (p == 0 || fn_flatDistance(fn_posOf(p), pos) > 1.0f + range) {
                fn_8028CAA8(7, false);
            } else {
                const Struct_80026CAC& h = p->unk58;
                if (unk84.unk0 == 0) {  // (the original tests it again)
                    unk34 = 3.4028235e38f;
                    unk38 = 6.2831855f;
                    fn_8028DBFC(h);
                    if (!fn_owner()->unk38->unk2C_80) {
                        fn_8028CAA8(1, false);
                    } else {
                        fn_8028CAA8(2, false);
                    }
                }
            }
        }
    } else if (unk84.unk0 != 0) {
        bool arrived = fn_8028DF68(dt, unk314.unk10 * unkA0);
        bool turned = fn_8028DD6C(dt);
        if (arrived && turned) {
            fn_8028CAA8(3, false);
        }
    } else if (unk88 > unkA8 + unk314.unk18) {
        fn_800DA790(fn_owner(), "OnPlayerMissed");
        fn_8028CAA8(7, false);
    } else if (unk88 > unkA8) {
        float best = 3.4028235e38f;
        Struct_80026CAC found = fn_ahead(this, &best);
        if (found.unk0 != 0 && best < 1.0f) {
            unk84 = found;
            fn_8028DBFC(found);
        } else {
            Struct_80007C74 d = unk5C;
            fn_normalize(d);
            d *= unk80 * dt;
            d.y = -speed * dt;
            fn_8028E320(d);
        }
    } else {
        Struct_80007C74 d = goal - pos;
        unk80 = fn_max(unk314.unk10 * unkA0, sqrtf(d.fn_lengthSq()) / reach);
        fn_normalize(d);
        fn_8019BE64(&unk5C, &d, 5.0f * dt);
        d *= dt * (unk314.unk4 * unkA0);
        if (unk8C > unk94) {
            unk98 = true;
        } else if (unk90 > unk94) {
            unk98 = false;
        }
        if (unk98) {
            d.y = speed * dt;
        } else {
            d.y = -speed * dt;
        }
        fn_8028E320(d);
    }
}

// 0x8028DBFC
// Takes hold of the player h
void Struct_8028BA9C::fn_8028DBFC(const Struct_80026CAC& h)
{
    fn_8028C8C4();
    // The cast drops const, so h is read again for the object below
    unk28.unk0 = const_cast<Struct_80026CAC&>(h).unk0;
    Struct_802695B0* o = fn_cast<Struct_802695B0>(h);
    if (o != 0) {
        o->fn_80269728()->fn_8026433C(fn_owner());
        unkA0 = fn_lerp(0.9f, 1.1f, o->fn_80269728()->fn_80268114());
    } else {
        unkA0 = 1.0f;
    }
}

// 0x8028DD6C
// Turns to face the way the player does (true once it does)
bool Struct_8028BA9C::fn_8028DD6C(float dt)
{
    Struct_80007C74 facing = fn_cast<Struct_802695B0>(unk28)->unk6C->unk10.at;
    float step = 12.566371f * dt;
    const RwV3d& mine = fn_owner()->unk6C->unk10.at;
    float angle = fn_8018D2C8(facing.x, facing.z, mine.x, mine.z);
    if (angle < fabsf(unk38)) {
        unk38 = angle;
    }
    Struct_80031DC8_Matrix m = fn_owner()->unk6C->unk10;
    Struct_80007C74 dir = facing;
    bool done = fn_801B8720(&m, &dir, step);
    fn_800FCFA0(&unk38, 0.0f, step);
    RwMatrixOptimize(&m, 0);
    fn_transformFrame(fn_owner(), &m);
    return done;
}

// 0x8028DF68
// Closes on the player's hands (true once it's there)
bool Struct_8028BA9C::fn_8028DF68(float dt, float speed)
{
    Struct_80007C74 move;
    Struct_80007C74 gap;
    Struct_80007C74 target = fn_cast<Struct_802695B0>(unk28)->fn_80269728()->fn_80267DF4();
    target -= fn_posOf(fn_getObject(unk9C));
    Struct_80007C74 pos(fn_posOf(fn_owner()));
    float step = speed * dt;
    float len = sqrtf((gap = target - pos).fn_lengthSq());
    if (len < unk34) {
        unk34 = len;
    }
    bool there = false;
    float left = unk34 - step;
    if (left < 0.0f) {
        there = true;
        left = 0.0f;
    }
    unk34 = left;
    Struct_80007C74 back = fn_normalized(pos - target);
    Struct_80007C74 to = target + back * left;
    move = to - pos;
    fn_8028E320(move);
    return there;
}

// Sets to to from, number by number
static inline void fn_copy(Struct_80007C74& to, Struct_80007C74& from)
{
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

// 0x8028E320
// Moves the claw by delta
void Struct_8028BA9C::fn_8028E320(const Struct_80007C74& delta)
{
    if (!fn_isZero(delta)) {
        Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
        mover->unk114 = true;
        mover->unk108 += delta;
        // The cast drops const, so delta is read again here
        fn_copy(unk68, const_cast<Struct_80007C74&>(delta));
    }
}

// 0x8028E3B4
// Picks the player up: puts their hands on the hook and picks their animation
void Struct_8028BA9C::fn_8028E3B4()
{
    Struct_80263950* player = fn_playerOf(unk28);
    Struct_802695B0* o = fn_cast<Struct_802695B0>(unk28);
    Struct_80007C74 pos(fn_posOf(fn_owner()));
    player->fn_802683EC(&fn_owner()->unk58, 0.0f);
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    Struct_80007C74 hands = fn_hands(this);
    Struct_80007C74 move = pos - hands;
    Struct_80007C74 at(m.pos.x + move.x, m.pos.y + move.y, m.pos.z + move.z);
    m.pos.x = at.x;
    m.pos.y = at.y;
    m.pos.z = at.z;
    fn_setFrame(o, &m);
    Struct_80007C74 grip = fn_8028D008();
    Struct_80031DC8_Matrix mine = fn_owner()->unk6C->unk10;
    fn_80094840(&mine);
    unk3C = pos - grip;
    fn_8019BD48(&mine, &unk3C);
    unk99 = true;
    unk238 = 0;
    for (unsigned int i = 0; i < 6; i++) {
        if (stricmp(fn_800C5C6C(i)->unk0, o->unk48.unk0) == 0) {
            unk238 = i + 1;
            break;
        }
    }
    if (unk238 == 0) {
        unk238 = 1;
    }
}

// 0x8028E7D4
void Struct_8028BA9C::fn_8028E7D4(float dt)
{
}

// 0x8028E7D8
// Picks where on the path it starts and how long it carries the player
void Struct_8028BA9C::fn_8028E7D8()
{
    Struct_80027BDC* path = fn_8028F514();
    float length = path->unk7C;
    unk48 = fn_randRange(0.0f, length);
    unkA8 = fn_randRange(unk314.unk8, unk314.unkC);
}

// 0x8028E89C
// Carries the player along the path
void Struct_8028BA9C::fn_8028E89C(float dt)
{
    Struct_80027BDC* path = fn_8028F514();
    float step = dt * unk314.unk0;
    unk48 += step;
    if (unk48 > path->unk7C) {
        unk48 = 0.0f;
    }
    Struct_80007C74 next;
    path->fn_80028298(path->fn_80028B70(unk48), &next);
    const Struct_80007C74& p = fn_posOf(fn_owner());
    Struct_80007C74 d(next.x - p.x, next.y - p.y, next.z - p.z);
    bool level = fabsf(d.y) < 0.05f;
    if (step < fn_length(d)) {
        fn_normalize(d);
        d *= step;
    }
    fn_8028E320(d);
    if (unk88 > unkA8 && level) {
        fn_8028CAA8(5, false);
    }
}

// 0x8028EC0C
// Picks the next drop point (not the one it's at)
void Struct_8028BA9C::fn_8028EC0C()
{
    unsigned int n = unk344.unk4;
    unsigned int i = rand() % n;
    unsigned int first = i;
    Struct_80021F3C* o = fn_getObject(unk344.unk0[i]);
    while (fn_flatDistanceTo(unk4C, o) < 0.5f) {
        if (++i >= unk344.unk4) {
            i = 0;
        }
        if (i == first) {
            break;
        }
        o = fn_getObject(unk344.unk0[i]);
    }
    unk4C = fn_posOf(o);
    unk4C.y = 0.0f;
}

// 0x8028EE18
// Moves to the drop point
void Struct_8028BA9C::fn_8028EE18(float dt)
{
    float step = dt * unk314.unk4;
    const Struct_80007C74& p = fn_posOf(fn_owner());
    Struct_80007C74 d(unk4C.x - p.x, unk4C.y - p.y, unk4C.z - p.z);
    if (step < fn_length(d)) {
        fn_normalize(d);
        d *= step;
    } else {
        fn_8028CAA8(6, false);
    }
    if (unk88 > 10.0f) {
        fn_8028CAA8(6, false);
    }
    fn_8028E320(d);
}

// 0x8028F14C
void Struct_8028BA9C::fn_8028F14C(float dt)
{
}

// 0x8028F150
// Lets the player go as it leaves
void Struct_8028BA9C::fn_8028F150()
{
    Struct_80263950* player = fn_playerOf(unk28);
    if (player != 0) {
        player->fn_802683EC(0, 0.0f);
    }
    unk84.unk0 = 0;
}

// 0x8028F1F0
// Rises off the screen
void Struct_8028BA9C::fn_8028F1F0(float dt)
{
    fn_8028E320(Struct_80007C74(0.0f, 1.0f, 0.0f) * dt * unk314.unk14);
    fn_8028F2AC();
}

// 0x8028F2AC
// Puts it away once it's above where it started
void Struct_8028BA9C::fn_8028F2AC()
{
    if (fn_posOf(fn_owner()).y > unkAC.y) {
        fn_8028CAA8(0, false);
    }
}

// 0x8028F2EC
// Plays its animations, acting when one ends
void Struct_8028BA9C::fn_8028F2EC(float dt)
{
    unk23C.fn_8001CE00(fn_owner()->unk30);
    switch (unk2C) {
    case 6:
        if (fn_8019B028(&unkB8[7], &unkA4, 0)) {
            unkB8[0].unkC = 1.0f;
            if (unk58 != 0) {
                unk58--;
                fn_8028CAA8(5, false);
            } else {
                fn_8028CAA8(7, false);
            }
        }
        break;
    case 3: {
        float phase = 0.0f;
        if (fn_8019B028(&unkB8[unk238], &unkA4, &phase)) {
            unkB8[0].unkC = 1.0f;
            fn_8028CAA8(7, false);
        }
        if (unk99 && phase > 0.5f) {
            Struct_802695B0* o = fn_cast<Struct_802695B0>(unk28);
            if (o != 0) {
                o->fn_80269728()->fn_8026839C();
                unk99 = false;
            }
        }
        break;
    }
    default:
        unkB8[0].unkC = 1.0f;
        break;
    }
    unk23C.fn_8001CE54();
}

// 0x8028F470
// The manager object (looked up by name once)
Struct_80021F3C* Struct_8028BA9C::fn_8028F470()
{
    if (unk354.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unk314.unk28);
        if (o != 0) {
            unk354 = o->unk58;
        } else {
            return 0;
        }
    }
    return fn_cast<Struct_80021F3C>(unk354);
}

// 0x8028F514
// The path it carries players along (looked up by name once)
Struct_80027BDC* Struct_8028BA9C::fn_8028F514()
{
    if (unk358.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unk314.unk2C);
        if (o != 0) {
            unk358 = o->unk58;
        } else {
            return 0;
        }
    }
    return fn_cast<Struct_80027BDC>(unk358);
}

// 0x8028F5B8
bool fn_8028F5B8(const Struct_80026CAC* h, Struct_8028BA9C* claw)
{
    return !fn_cast<Struct_802695B0>(*h)->fn_80269728()->fn_80268154();
}

// Sets v
static inline void fn_set(Struct_80007C74& v, float x, float y, float z)
{
    v.x = x;
    v.y = y;
    v.z = z;
}

// Sets out to a - b
static inline void fn_sub(Struct_80007C74& out, const Struct_80007C74& a, const Struct_80007C74& b)
{
    fn_set(out, a.x - b.x, a.y - b.y, a.z - b.z);
}

// The way to one place from another
static inline void fn_wayTo(Struct_80007C74& d, const Struct_80007C74& to, const Struct_80007C74& from)
{
    fn_sub(d, to, from);
}

// 0x8028F630
float fn_8028F630(const Struct_80026CAC* h, Struct_8028BA9C* claw)
{
    Struct_80021F3C* o = fn_cast<Struct_80021F3C>(*h);
    Struct_80007C74 d;
    fn_wayTo(d, fn_posOf(o), fn_posOf(claw->fn_owner()));
    float flat = sqrtf(d.x * d.x + d.z * d.z);
    if (flat > 1e-6f) {
        Struct_80007C74 at = claw->fn_owner()->unk6C->unk10.at;
        float ahead = fn_dot(at, d) / fn_length(d);
        float k = 0.5f * (1.0f - ahead);
        return flat * (1.0f + k);
    }
    return flat;
}

// 0x8028F8C0
void fn_8028F8C0(gmMachine* a_machine)
{
}
