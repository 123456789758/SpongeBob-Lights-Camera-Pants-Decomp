// The Bouncers: The tray path part: it keeps its points in order, its spawner and its two players,
// calls the path object's script, and has the team manager's script functions. The file name and
// the names in it are made up.

#include "game/minigames/krustykrab/thebouncers/unk_801DFF1C.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DFD70.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D7BC4.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/util/unk_8005CC4C.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DDCD0.h"
#include "engine/memory/unk_8009597C.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DC55C.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "gmCallScript.h"
#include "game/ui/unk_801E1008.h"
#include "engine/world/unk_8005C3B0.h"

// A point being sorted: which one it is, and its x
struct Struct_801E0808_Point {
    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
};

extern gmFunctionEntry lbl_8039E8E8[3];

bool lbl_804E6A48;

// 0x801DFF1C
// Orders points by x, backwards if lbl_804E6A48 is set
int fn_801DFF1C(const void* a, const void* b)
{
    const float* pa = (const float*)a;
    const float* pb = (const float*)b;
    if (pa[1] < pb[1]) {
        return lbl_804E6A48 ? 1 : -1;
    }
    if (pa[1] > pb[1]) {
        return lbl_804E6A48 ? -1 : 1;
    }
    return 0;
}

// 0x801DFF68
Struct_801E00A8::~Struct_801E00A8()
{
}

// 0x801DFFE4
// Makes a path part and registers the team manager's script functions
Struct_801E00A8* fn_801DFFE4(Struct_80021F3C* o, Struct_80022270* data)
{
    Struct_801E00A8* p = new (fn_800959F4(sizeof(Struct_801E00A8), 0)) Struct_801E00A8();
    p->fn_vt10(o);
    fn_801E0FB8(lbl_804E6770);
    return p;
}

// The part of an object's mode (0 if it's gone)
static inline Struct_801DDCD0* fn_playerPart(const Struct_80026CAC& h)
{
    Struct_80021F3C* o = fn_getObject(h);
    return o != 0 ? static_cast<Struct_801DDCD0*>(o->unk34) : 0;
}

// 0x801E00A8
// Releases it
void Struct_801E00A8::fn_vt0C()
{
    this->~Struct_801E00A8();
    fn_80095A24(this);
}

// 0x801E00EC
// Steps the players and the spawner on once both players are there
void Struct_801E00A8::fn_vt2C(float dt)
{
    if (fn_801E0584(0) != 0 && fn_801E0584(1) != 0) {
        fn_801E05D0(0)->fn_vt2C(dt);
        fn_801E05D0(1)->fn_vt2C(dt);
        fn_801E0538()->fn_vt2C(dt);
    }
}

// 0x801E01A0
// Finds its spawner, tells it the path, and fills the points
bool Struct_801E00A8::fn_vt14()
{
    Struct_801DFD70* o = static_cast<Struct_801DFD70*>(Struct_80023F8C::unk4);
    unk28 = o->unk50->fn_8005E4E0(o->unk70.unk0);
    fn_801E0538()->fn_801DCF90(Struct_80026CAC(o));
    fn_801E0808();
    return true;
}

// 0x801E0218
void Struct_801E00A8::fn_vt18()
{
}

// 0x801E021C
// Runs the path object's script function with the given name, with up to two objects
void Struct_801E00A8::fn_801E021C(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b)
{
    Struct_8004729C* script = Struct_80023F8C::unk4->unk24;
    if (gmCallScript::BeginObject(name.unk0, &script->unk18, script->fn_8004724C())) {
        if (a != 0) {
            gmCallScript::AddParamUser(a->fn_80022D64()->fn_8004724C());
        }
        if (b != 0) {
            gmCallScript::AddParamUser(b->fn_80022D64()->fn_8004724C());
        }
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x801E0500
// The spawner object
Struct_80021F3C* Struct_801E00A8::fn_801E0500() const
{
    return fn_getObject(unk28);
}

// 0x801E0538
// The spawner's part (0 if the spawner's gone)
Struct_801DC5E8* Struct_801E00A8::fn_801E0538() const
{
    Struct_80021F3C* o = fn_getObject(unk28);
    if (!o) {
        return 0;
    } else {
        return static_cast<Struct_801DC5E8*>(o->unk34);
    }
}

// 0x801E0584
// A player
Struct_80021F3C* Struct_801E00A8::fn_801E0584(int i) const
{
    const Struct_80026CAC& h = i == 0 ? unk2C : unk30;
    return fn_getObject(h);
}

// 0x801E05D0
// A player's part (0 if the player's gone)
Struct_801DDCD0* Struct_801E00A8::fn_801E05D0(int i) const
{
    const Struct_80026CAC& h = i == 0 ? unk2C : unk30;
    Struct_80021F3C* o = fn_getObject(h);
    if (!o) {
        return 0;
    } else {
        return static_cast<Struct_801DDCD0*>(o->unk34);
    }
}

// 0x801E0630
// Takes on a player
void Struct_801E00A8::fn_801E0630(Struct_80021F3C* o)
{
    if (unk2C.unk0 == 0) {
        unk2C = o;
    } else {
        unk30 = o;
    }
}

// 0x801E066C
// Where the i'th point is
Struct_80007C74 Struct_801E00A8::fn_801E066C(int i)
{
    Struct_80007C74 p(RwFrameGetLTM(fn_getObject(unk3C.unk0[i])->unk6C)->pos);
    return p;
}

// 0x801E06F0
// Which player is at the given point (-1 if neither)
int Struct_801E00A8::fn_801E06F0(int id) const
{
    if (id == fn_playerPart(unk2C)->unk460) {
        return 0;
    }
    if (id == fn_playerPart(unk30)->unk460) {
        return 1;
    }
    return -1;
}

// 0x801E07A0
// Whether the first player is on side 'a'
bool Struct_801E00A8::fn_801E07A0() const
{
    if (fn_playerPart(unk2C)->unk338[0] == 'a') {
        return true;
    }
    return false;
}

// Adds an object's handle to the points
static inline void fn_addPoint(Struct_8005CC4C<Struct_80026CAC>& points, Struct_80021F3C* const& o)
{
    if (points.unk4 >= points.unk8) {
        points.fn_grow(points.unk4 + 1, false);
    }
    new (&points.unk0[points.unk4]) Struct_80026CAC(o);
    points.unk4++;
}

// 0x801E0808
// Fills the points from the path's group, in order of x
void Struct_801E00A8::fn_801E0808()
{
    Struct_801DFD70* o = static_cast<Struct_801DFD70*>(Struct_80023F8C::unk4);
    Struct_80021D14* group = o->unk50->fn_8005F140(o->unk74.unk0);
    Struct_80009A94<Struct_80021F3C*> list(group->unk8);
    Struct_801E0808_Point* points =
        (Struct_801E0808_Point*)__alloca(list.unk4 * sizeof(Struct_801E0808_Point));
    for (int i = 0; i < (int)list.unk4; i++) {
        float x = RwFrameGetLTM(list[i]->unk6C)->pos.x;
        points[i].unk0 = i;
        points[i].unk4 = x;
    }
    lbl_804E6A48 = o->unk78;
    qsort(points, list.unk4, sizeof(Struct_801E0808_Point), fn_801DFF1C);
    for (int i = 0; i < (int)list.unk4; i++) {
        fn_addPoint(unk3C, list[points[i].unk0]);
    }
}

// 0x801E0994
// TB_TeamManager_SetGameSpeedMultiplier (the path's script function): sets the speed, unless the
// spawner is busy
int fn_801E0994(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(speed, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_801E00A8* path = static_cast<Struct_801E00A8*>(o->unk34);
    if (path == 0) {
        return GM_EXCEPTION;
    }
    if (static_cast<Struct_801D7BC4*>(fn_getObject(path->unk28))->fn_801D81F8() != 0) {
        return GM_EXCEPTION;
    }
    path->unk38 = speed;
    return GM_OK;
}

// The spawner's part (0 if the spawner's gone)
static inline Struct_801DC5E8* fn_spawnerPart(const Struct_80026CAC& h)
{
    Struct_80021F3C* o = fn_getObject(h);
    return o != 0 ? static_cast<Struct_801DC5E8*>(o->unk34) : 0;
}

// The state a machine is in ("None" if there isn't one)
static inline Struct_80125D00_State* fn_stateOf(Struct_80125D00& m) {
    Struct_80125D00_State* s = m.unk10;
    if (s == 0) {
        s = m.unk8->fn_801258F4("None");
    }
    return s;
}

static inline bool fn_isInState(Struct_80125D00& m, const char* name)
{
    return fn_8012586C(fn_stateOf(m), name);
}

static inline bool fn_isIdle(const Struct_80026CAC& h)
{
    return fn_8012586C(fn_stateOf(fn_playerPart(h)->fn_machine()), "Idle");
}

static inline bool fn_playersIdle(Struct_801E00A8* team)
{
    // (the original looks at the first player twice)
    if (fn_isIdle(team->unk2C) &&
        fn_isInState(fn_playerPart(team->unk2C)->fn_machine(), "Idle")) {
        return true;
    }
    return false;
}

// 0x801E0AC4
// TB_TeamManager_CanSwapPlayerRoles: 1 if both players are idle
int fn_801E0AC4(gmThread* a_thread)
{
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_801E00A8* team = static_cast<Struct_801E00A8*>(o->unk34);
    if (team == 0) {
        return GM_EXCEPTION;
    }
    if (fn_playersIdle(team)) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x801E0CFC
// TB_TeamManager_SwapPlayerRoles: swaps the players' sides, if both are idle
int fn_801E0CFC(gmThread* a_thread)
{
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_801E00A8* team = static_cast<Struct_801E00A8*>(o->unk34);
    if (team == 0) {
        return GM_EXCEPTION;
    }
    if (!fn_playersIdle(team)) {
        return GM_EXCEPTION;
    }
    team->unk34 = !team->unk34;
    fn_playerPart(team->unk2C)->fn_801DECB8();
    fn_playerPart(team->unk30)->fn_801DECB8();
    fn_spawnerPart(team->unk28)->fn_801DD154();
    return GM_OK;
}

// 0x801E0FB8
// Registers the team manager's script functions
void fn_801E0FB8(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039E8E8, 3);
}

gmFunctionEntry lbl_8039E8E8[] = {
    { "TB_TeamManager_SetGameSpeedMultiplier", fn_801E0994 },
    { "TB_TeamManager_CanSwapPlayerRoles", fn_801E0AC4 },
    { "TB_TeamManager_SwapPlayerRoles", fn_801E0CFC },
};
