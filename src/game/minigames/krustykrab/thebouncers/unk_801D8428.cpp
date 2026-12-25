// The Bouncers: The part of a piece of falling food: how it flies from tray to tray, spinning,
// until it's delivered or dropped. The file name and the names in it are made up.
// NON-MATCHING: 9 functions

#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_8009D3A8.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80042014.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D8428.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D8218.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DFF1C.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D7BC4.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D7978.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DC55C.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DDCD0.h"

// The bounds of the clamps
static float lbl_804E5DC8 = 0.0f;
static float lbl_804E5DCC = 0.0f;
static float lbl_804E5DD0 = 1.0f;
static float lbl_804E5DD4 = 0.0f;
static float lbl_804E5DD8 = 1.0f;

// An angle brought between 0 and a full turn
static inline float fn_wrapAngle(float a) {
    // NON-MATCHING: first draft
    if (a >= 6.2831855f) {
        return a - 6.2831855f * (float)(int)(0.15915494f * a);
    }
    if (a < 0.0f) {
        float r = a - 6.2831855f * (float)(int)(0.15915494f * a - 1.0f);
        if (r == 6.2831855f) {
            return 0.0f;
        }
        return r;
    }
    return a;
}

// Makes m the identity
static inline void fn_identity(Struct_80031DC8_Matrix& m) {
    // NON-MATCHING: first draft
    m.unk0.x = 1.0f;
    m.unk10.x = 0.0f;
    m.unk20.x = 0.0f;
    m.unk30.x = 0.0f;
    m.unk0.y = 0.0f;
    m.unk10.y = 1.0f;
    m.unk20.y = 0.0f;
    m.unk30.y = 0.0f;
    m.unk0.z = 0.0f;
    m.unk10.z = 0.0f;
    m.unk20.z = 1.0f;
    m.unk30.z = 0.0f;
    m.unkC = 0;
    m.unk1C = 0;
    m.unk2C = 0;
    m.unk3C = 0;
}

// Turns a vector about y and about z, by an angle's sine and cosine
static inline void fn_turnY(RwV3d& v, float s, float c) {
    // NON-MATCHING: first draft
    float x = v.x;
    float z = v.z;
    v.x = x * c + z * s;
    v.z = x * -s + z * c;
}

static inline void fn_turnZ(RwV3d& v, float s, float c) {
    // NON-MATCHING: first draft
    float x = v.x;
    float y = v.y;
    v.x = x * c + y * -s;
    v.y = x * s + y * c;
}

inline Struct_801DC5E8* Struct_801D8004::fn_part() {
    // NON-MATCHING: first draft
    Struct_801D7BC4* spawner = fn_801D9210();
    return spawner != 0 ? static_cast<Struct_801DC5E8*>(spawner->unk34) : 0;
}

inline Struct_801E00A8* Struct_801D8004::fn_path() {
    // NON-MATCHING: first draft
    return fn_part()->fn_801DCF44();
}

// Where a transform puts things
static inline Struct_80007C74 fn_place(const Struct_80007BC8& m) {
    // NON-MATCHING: first draft
    return Struct_80007C74(m.unk30.x, m.unk30.y, m.unk30.z);
}

inline Struct_80007BC8 Struct_801D8004::fn_transform() const {
    // NON-MATCHING: first draft
    return *reinterpret_cast<const Struct_80007BC8*>(RwFrameGetLTM(fn_tray()->unk6C));
}

inline Struct_80007C74 Struct_801D8004::fn_position() const {
    // NON-MATCHING: first draft
    return RwFrameGetLTM(fn_tray()->unk6C)->unk30;
}

inline Struct_80007C74 Struct_801D8004::fn_extent() const {
    // NON-MATCHING: first draft
    return *fn_tray()->unk2C->unk14->fn_extent();
}

inline void Struct_801D8004::fn_moveTo(const Struct_80007C74& pos) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_80031DC8_Matrix m = o->fn_matrix();
    m.unk30.x = pos.x;
    m.unk30.y = pos.y;
    m.unk30.z = pos.z;
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// How many players a path has
static inline int fn_count(const Struct_801E00A8* path) {
    // NON-MATCHING: first draft
    return path->unk3C.unk4;
}

inline const Struct_801D7978_Bounce* Struct_801D8004::fn_bounce() {
    // NON-MATCHING: first draft
    Struct_801D7978* tray = fn_tray();
    if (unk208 == 0) {
        return &tray->unk74[0];
    }
    if (unk208 == fn_count(fn_path())) {
        return &tray->unk74[1];
    }
    return &tray->unk74[2];
}

// 0x801D8428
Struct_801D8004::Struct_801D8004()
    : Struct_8002CE84(0, 0x10, 0),
      unk1B0(lbl_804C0F60),
      unk1BC(lbl_804C0F60),
      unk1C8(lbl_804C0F60),
      unk1D4(0.0f),
      unk1D8(0.0f),
      unk1DC(0.0f),
      unk1E0(0.0f),
      unk1E4(lbl_804C0F60),
      unk1F0(lbl_804C0F60),
      unk1FC(lbl_804C0F60),
      unk208(-1),
      unk20C(false),
      unk210(-1),
      unk214(false),
      unk218(0.0f),
      unk21C(0.0f),
      unk220(0.0f),
      unk224(0.0f),
      unk228(0.0f),
      unk22C(false),
      unk22D(false) {
    unk1AC.unk0 = 0;
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def;
    if ((def = table->fn_80125CB8("IThink_TB_Object")) == 0) {
        def = table->fn_801259C8("IThink_TB_Object", 0);
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8(
            "BounceToHittingZone",
            new Struct_80125D00_State(
                "BounceToHittingZone",
                static_cast<Struct_80125D00_Begin>(&Struct_801D8004::fn_801DB3E8), 0,
                static_cast<Struct_80125D00_Step>(&Struct_801D8004::fn_801DB794)));
        def->fn_801258C8(
            "HittingZone",
            new Struct_80125D00_State(
                "HittingZone", static_cast<Struct_80125D00_Begin>(&Struct_801D8004::fn_801DB814),
                0, static_cast<Struct_80125D00_Step>(&Struct_801D8004::fn_801DB820)));
        def->fn_801258C8(
            "FallToGroundFromTray",
            new Struct_80125D00_State(
                "FallToGroundFromTray",
                static_cast<Struct_80125D00_Begin>(&Struct_801D8004::fn_801DBC60), 0,
                static_cast<Struct_80125D00_Step>(&Struct_801D8004::fn_801DBDA0)));
        def->fn_801258C8(
            "FallToGroundPastTrayHeight",
            new Struct_80125D00_State(
                "FallToGroundPastTrayHeight",
                static_cast<Struct_80125D00_Begin>(&Struct_801D8004::fn_801DBEC0), 0,
                static_cast<Struct_80125D00_Step>(&Struct_801D8004::fn_801DC0E8)));
        def->fn_801258C8(
            "FinalBounce",
            new Struct_80125D00_State(
                "FinalBounce", static_cast<Struct_80125D00_Begin>(&Struct_801D8004::fn_801DC1EC),
                0, static_cast<Struct_80125D00_Step>(&Struct_801D8004::fn_801DC410)));
        def->fn_801258C8(
            "FadeOut",
            new Struct_80125D00_State(
                "FadeOut", static_cast<Struct_80125D00_Begin>(&Struct_801D8004::fn_801DC514), 0,
                static_cast<Struct_80125D00_Step>(&Struct_801D8004::fn_801DC530)));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
    unk44.fn_8001CC78(0.1f, 0.1f);
    unk44.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
    unk44.unk1C = fn_801D915C;
    for (int i = 0; i < 3; i++) {
        unk44.fn_8001CCD4(&unk11C[i]);
    }
    unk44.fn_8001CC84();
}

// 0x801D8D40
// Lets go of the state machine's definition
Struct_801D8004::~Struct_801D8004() {
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThink_TB_Object");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThink_TB_Object");
    }
}

// 0x801D8E64
Struct_8002CE84* fn_801D8E64(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_801D8004* p = (Struct_801D8004*)fn_800959F4(sizeof(Struct_801D8004), 0);
    new (p) Struct_801D8004();
    p->fn_vt10(o);
    return p;
}

// 0x801D8EC8
// Releases it
void Struct_801D8004::fn_vt0C() {
    this->~Struct_801D8004();
    fn_80095A24(this);
}

// 0x801D8F0C
// Picks the animation for the state it's in and steps the states on
void Struct_801D8004::fn_vt2C(float dt) {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    if (!unk214) {
        fn_801DA7F0();
    }
    if (!unk22C) {
        unk44.fn_8001CE00(o->unk30);
        if (fn_8012586C(fn_state(), "FallToGroundFromTray")) {
            unk11C[1].unkC = 1.0f;
        } else if (fn_8012586C(fn_state(), "FadeOut") &&
                   fn_8012586C(fn_lastState(), "FallToGroundFromTray")) {
            unk11C[2].unkC = 1.0f;
        } else {
            unk11C[0].unkC = 1.0f;
        }
        unk44.fn_8001CE54();
        fn_80125EE0(dt);
    } else {
        unk44.fn_8001CE00(o->unk30);
        unk11C[0].unkC = 1.0f;
        unk44.fn_8001CE54();
    }
}

// 0x801D90D8
bool Struct_801D8004::fn_vt14() {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    if (o->unk30 != 0) {
        o->unk30->unkB0 = &unk44;
    }
    o->unk38->fn_80023FD4(false);
    return true;
}

// 0x801D910C
// Takes it off its spawner's list
void Struct_801D8004::fn_vt18() {
    fn_801D9210()->fn_801D8004(Struct_80026CAC(Struct_80023F8C::unk4));
}

// 0x801D915C
void fn_801D915C(void* data) {
    Struct_801D8004* p = static_cast<Struct_801D8004*>(data);
    p->unk11C[0].unk14 = 2;
    p->unk11C[0].unk28 = "Idle";
    p->unk11C[0].unk18 = 0.0f;
    p->unk11C[0].unk20 = 0.01f;
    p->unk11C[1].unk14 = 8;
    p->unk11C[1].unk28 = "FallToGround";
    p->unk11C[1].unk18 = 0.0f;
    p->unk11C[1].unk20 = 0.01f;
    p->unk11C[1].unk1C = 0.25f;
    p->unk11C[2].unk14 = 2;
    p->unk11C[2].unk28 = "FallToGroundEnd";
    p->unk11C[2].unk18 = 0.0f;
    p->unk11C[2].unk20 = 0.01f;
}

// 0x801D9210
inline Struct_801D7BC4* Struct_801D8004::fn_801D9210() {
    return static_cast<Struct_801D7BC4*>(fn_getObject(unk1AC));
}

// 0x801D9248
void Struct_801D8004::fn_801D9248(Struct_80007C74 pos, int i) {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_80031DC8_Matrix m = o->fn_matrix();
    m.unk30.x = pos.x;
    m.unk30.y = pos.y;
    m.unk30.z = pos.z;
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    unk210 = i;
    unk208 = -1;
    fn_machine().fn_vt0C("BounceToHittingZone", true, 0.0f);
}

// 0x801D9390
void Struct_801D8004::fn_801D9390(Struct_80026CAC h) {
    unk1AC = h;
}

// 0x801D939C
float Struct_801D8004::fn_801D939C() {
    if (fn_8012586C(fn_state(), "BounceToHittingZone") ||
        fn_8012586C(fn_state(), "HittingZone")) {
        float left = sqrtf((unk1BC - unk1C8).fn_lengthSq());
        float whole = sqrtf((unk1BC - unk1B0).fn_lengthSq());
        return (whole - left) / whole;
    }
    return 0.0f;
}

// 0x801D96C4
void Struct_801D8004::fn_801D96C4(float duration, float height, const Struct_80007C74& from,
                                  const Struct_80007C74& to, const Struct_80007C74& spin) {
    unk1B0 = from;
    unk1BC = to;
    unk1C8 = unk1B0;
    unk1D4 = 0.0f;
    unk1D8 = duration;
    unk1DC = 0.0f;
    unk1E0 = height;
    unk1E4 = spin;
    unk1FC = fn_801D9D20(unk1FC);
    unk1F0 = unk1FC;
}

// 0x801D97A0
float Struct_801D8004::fn_801D97A0(float dt, bool easeOut) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    unk1DC = fn_clamp(unk1DC + dt, lbl_804E5DC8, unk1D8);
    float t = unk1DC / unk1D8;
    Struct_80007C74 way = unk1BC;
    way -= unk1B0;
    unk1C8 = unk1B0 + way * t;
    unk1D4 = unk1E0 * fn_801DA2C8(t);
    float a = easeOut ? (1.0f - t) * (1.0f - t) : t * t;
    float w = 1.0f - a;
    if (unk1E4.x == 0.0f) {
        unk1FC.x = fn_801D9F30(unk1F0.x, fn_801DA15C(unk1F0.x), w);
    } else {
        float to = fn_801DA15C(6.2831855f * unk1E4.x + unk1F0.x);
        unk1FC.x = w * (to - unk1F0.x) + unk1F0.x;
    }
    if (unk1E4.y == 0.0f) {
        unk1FC.y = fn_801D9F30(unk1F0.y, fn_801DA15C(unk1F0.y), w);
    } else {
        float to = fn_801DA15C(6.2831855f * unk1E4.y + unk1F0.y);
        unk1FC.y = w * (to - unk1F0.y) + unk1F0.y;
    }
    if (unk1E4.z == 0.0f) {
        unk1FC.z = fn_801D9F30(unk1F0.z, fn_801DA15C(unk1F0.z), w);
    } else {
        float to = fn_801DA15C(6.2831855f * unk1E4.z + unk1F0.z);
        unk1FC.z = w * (to - unk1F0.z) + unk1F0.z;
    }
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    float angle = unk1FC.x;
    fn_identity(m);
    float s = sinf(angle);
    float c = cosf(angle);
    m.unk10.z = s;
    m.unk10.y = c;
    m.unk20.z = c;
    m.unk20.y = -s;
    angle = unk1FC.y;
    s = sinf(angle);
    c = cosf(angle);
    fn_turnY(m.unk0, s, c);
    fn_turnY(m.unk10, s, c);
    fn_turnY(m.unk20, s, c);
    fn_turnY(m.unk30, s, c);
    angle = unk1FC.z;
    s = sinf(angle);
    c = cosf(angle);
    fn_turnZ(m.unk0, s, c);
    fn_turnZ(m.unk10, s, c);
    fn_turnZ(m.unk20, s, c);
    fn_turnZ(m.unk30, s, c);
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    fn_moveTo(unk1C8 + Struct_80007C74(0.0f, unk1D4, 0.0f));
    return t;
}

// 0x801D9D20
Struct_80007C74 Struct_801D8004::fn_801D9D20(const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    return Struct_80007C74(fn_wrapAngle(v.x), fn_wrapAngle(v.y), fn_wrapAngle(v.z));
}

// 0x801D9F30
float Struct_801D8004::fn_801D9F30(float from, float to, float w) {
    // NON-MATCHING: first draft
    to = fn_wrapAngle(to);
    float d = to - fn_wrapAngle(from);
    if (d > 3.1415927f) {
        d -= 6.2831855f;
    } else if (d < -3.1415927f) {
        d = 6.2831855f + d;
    }
    return fn_wrapAngle(w * d + from);
}

// 0x801DA15C
float Struct_801D8004::fn_801DA15C(float a) {
    int turns = 0;
    bool negative;
    if (a < 0.0f) {
        a = fabsf(a);
        negative = true;
    } else {
        negative = false;
    }
    if (a >= 6.2831855f) {
        turns = (int)(0.15915494f * a);
    }
    a = fn_wrapAngle(a);
    float r;
    if (a <= 1.5707964f) {
        r = 0.0f;
    } else if (a > 1.5707964f && a <= 4.712389f) {
        r = 3.1415927f;
    } else {
        r = 6.2831855f;
    }
    if (turns > 0) {
        r = 6.2831855f * (float)turns + r;
    }
    if (negative) {
        r = -r;
    }
    return r;
}

// 0x801DA2C8
inline float Struct_801D8004::fn_801DA2C8(float t) {
    float u = t - 0.5f;
    return 1.0f - 4.0f * (u * u);
}

// 0x801DA2E4
bool Struct_801D8004::fn_801DA2E4() {
    if (fn_801D939C() < 0.5f) {
        return false;
    }
    float y = fn_801DB308();
    return !(fn_place(fn_transform()).y < y);
}

// 0x801DA400
bool Struct_801D8004::fn_801DA400() {
    if (fn_8012586C(fn_state(), "BounceToHittingZone") ||
        fn_8012586C(fn_state(), "HittingZone")) {
        if (fn_801D939C() <= 0.5f || (fn_801D939C() > 0.5f && fn_801DA2E4()) ||
            (!fn_801DA2E4() && (fn_8012586C(fn_state(), "HittingZone") ||
                                fn_8012586C(fn_nextState(), "BounceToHittingZone")))) {
            return true;
        }
        return false;
    }
    return false;
}

// 0x801DA5F0
float Struct_801D8004::fn_801DA5F0() {
    return unk224 * fn_path()->unk38;
}

// 0x801DA66C
float Struct_801D8004::fn_801DA66C() {
    return unk228 * fn_path()->unk38;
}

// 0x801DA6E8
float Struct_801D8004::fn_801DA6E8() {
    float t = unk208 == 0 ? unk224 * fn_path()->unk38 : unk228 * fn_path()->unk38;
    if (unk1DC > t) {
        return 0.0f;
    }
    return t - unk1DC;
}

// 0x801DA7E8
void Struct_801D8004::fn_801DA7E8(bool freeze) {
    unk22C = freeze;
}

// 0x801DA7F0
void Struct_801D8004::fn_801DA7F0() {
    // NON-MATCHING: first draft
    Struct_801D7978* tray = fn_tray();
    Struct_801DC5E8* part = fn_part();
    if (part == 0) {
        return;
    }
    Struct_801E00A8* path = part->fn_801DCF44();
    if (path == 0) {
        return;
    }
    float y = fn_801DB308();
    Struct_80007C74 a = part->fn_801DCF9C(true);
    unk218 = 1.0f / tray->unk74[0].unk4 * sqrtf((a - fn_801DB1D8(0)).fn_lengthSq());
    a = path->fn_801E066C(fn_count(path) - 1);
    a.y = y;
    unk21C = 1.0f / tray->unk74[1].unk4 * sqrtf((a - part->fn_801DCF9C(false)).fn_lengthSq());
    a = path->fn_801E066C(0);
    a.y = y;
    unk220 = 1.0f / tray->unk74[2].unk4 * sqrtf((a - fn_801DB1D8(1)).fn_lengthSq());
    if (path->fn_801E0584(0) != 0 && path->fn_801E05D0(0) != 0) {
        a = part->fn_801DCF9C(true);
        Struct_80007C74 b = fn_801DB1D8(0);
        float s = fn_801DB0B4(tray->unk74[0].unk0, y, a, b - a);
        unk224 = 1.0f / tray->unk74[0].unk4 * sqrtf((a - b).fn_lengthSq());
        unk224 *= s;
        a = path->fn_801E066C(0);
        a.y = y;
        b = fn_801DB1D8(1);
        s = fn_801DB0B4(tray->unk74[2].unk0, y, a, b - a);
        unk228 = 1.0f / tray->unk74[2].unk4 * sqrtf((a - b).fn_lengthSq());
        unk228 *= s;
        unk214 = true;
    }
}

// 0x801DB0B4
float Struct_801D8004::fn_801DB0B4(float height, float y, const Struct_80007C74& a,
                                   const Struct_80007C74& d) {
    // NON-MATCHING: first draft
    bool up = true;
    float step = 0.1f;
    float t = 0.5f;
    while (true) {
        Struct_80007C74 p = a;
        p += d * t;
        float v = height * fn_801DA2C8(t) + p.y;
        if (v < 0.01f + y && v >= y - 0.01f) {
            return t;
        }
        if (v > y) {
            if (!up) {
                step *= 0.5f;
            }
            float next = t + step;
            if (next < lbl_804E5DCC) {
                next = lbl_804E5DCC;
            } else if (next > lbl_804E5DD0) {
                next = lbl_804E5DD0;
            }
            t = next;
            up = true;
        } else if (v < y) {
            if (up) {
                step *= 0.5f;
            }
            float next = t - step;
            if (next < lbl_804E5DD4) {
                next = lbl_804E5DD4;
            } else if (next > lbl_804E5DD8) {
                next = lbl_804E5DD8;
            }
            t = next;
            up = false;
        }
    }
}

// 0x801DB1D8
inline Struct_80007C74 Struct_801D8004::fn_801DB1D8(int side) {
    // NON-MATCHING: first draft
    Struct_801D7978* tray = fn_tray();
    Struct_801E00A8* path = fn_path();
    float x = side == 0 ? tray->unk74[0].unk14 : tray->unk74[2].unk14;
    float h = 0.5f * fn_extent().y;
    if (path->fn_801E07A0()) {
        x = -x;
    }
    return path->fn_801E066C(side) + Struct_80007C74(x, h, 0.0f);
}

// 0x801DB308
float Struct_801D8004::fn_801DB308() {
    Struct_801E00A8* path = fn_path();
    return path->fn_801E05D0(0)->fn_801DEC6C().y +
           static_cast<Struct_801D8218*>(path->fn_801E0584(0))->unk90[0] +
           0.5f * fn_extent().y;
}

// 0x801DB3E8
void Struct_801D8004::fn_801DB3E8() {
    // NON-MATCHING: first draft
    Struct_801D7978* tray = fn_tray();
    unk208++;
    Struct_801E00A8* path = fn_path();
    Struct_80007C74 from = fn_position();
    float duration = unk208 == 0 ? unk218 * fn_path()->unk38 : unk220 * fn_path()->unk38;
    Struct_80007C74 to = fn_801DB1D8(unk208);
    fn_801D96C4(duration, fn_bounce()->unk0, from, to, (const Struct_80007C74&)fn_bounce()->unk8);
    tray->unk38->fn_80023FD4(true);
}

// 0x801DB794
void Struct_801D8004::fn_801DB794(float dt) {
    fn_801D97A0(dt, true);
    if (fn_801DA2E4()) {
        fn_machine().fn_vt0C("HittingZone", true, 0.0f);
    }
}

// 0x801DB814
void Struct_801D8004::fn_801DB814() {
    unk20C = false;
}

// 0x801DB820
// Sees whether a player hits it, or it goes past them
void Struct_801D8004::fn_801DB820(float dt) {
    // NON-MATCHING: first draft
    Struct_801D7978* tray = fn_tray();
    Struct_801E00A8* path = fn_path();
    int player = path->fn_801E06F0(unk208);
    float t = fn_801D97A0(dt, true);
    if (t == 1.0f) {
        fn_path()->fn_801E021C("OnDeliveryFailure", tray, 0);
        fn_machine().fn_vt0C("FadeOut", true, 0.0f);
    } else {
        float y = fn_801DB308();
        if (fn_place(fn_transform()).y < y) {
            if (player != -1) {
                Struct_801DDCD0* p = path->fn_801E05D0(player);
                if (unk20C) {
                    p->fn_801DE588("OnHitObjectBelowTray", unk208);
                    fn_machine().fn_vt0C("FallToGroundPastTrayHeight", true, 0.0f);
                } else {
                    p->fn_801DEE48();
                    p->fn_801DE7E0("OnBounceSuccess", tray, unk208);
                    if (unk208 < fn_count(path) - 1) {
                        fn_machine().fn_vt0C("BounceToHittingZone", true, 0.0f);
                    } else {
                        fn_machine().fn_vt0C("FinalBounce", true, 0.0f);
                    }
                }
            } else {
                unk20C = true;
            }
        }
    }
}

// 0x801DBC60
void Struct_801D8004::fn_801DBC60() {
    Struct_801D7978* tray = fn_tray();
    Struct_801E00A8* path = fn_path();
    int player = path->fn_801E06F0(unk208);
    if (player != -1) {
        path->fn_801E05D0(player)->fn_801DEE54();
    }
    Struct_80007C74 pos = fn_position();
    Struct_80031DC8_Matrix m;
    fn_identity(m);
    m.unk30.x = pos.x;
    m.unk30.y = pos.y;
    m.unk30.z = pos.z;
    m.unkC &= ~0x20000;
    RwFrameTransform(tray->unk6C, &m, 0);
}

// 0x801DBDA0
void Struct_801D8004::fn_801DBDA0(float dt) {
    Struct_801D7978* tray = fn_tray();
    float phase = unk11C[1].unk4 != 0 ? unk11C[1].unk4->fn_phase() : 0.0f;
    if (phase > 0.95f) {
        fn_path()->fn_801E021C("OnDeliveryFailure", tray, 0);
        fn_machine().fn_vt0C("FadeOut", true, 0.0f);
    }
}

// 0x801DBEC0
void Struct_801D8004::fn_801DBEC0() {
    Struct_801D7978* tray = fn_tray();
    Struct_80007C74 from = fn_position();
    Struct_80007C74 to = fn_part()->fn_801DD02C(unk208);
    to.y = 0.5f * fn_extent().y + to.y;
    const Struct_801D7978_Bounce* b = &tray->unk74[3];
    fn_801D96C4(1.0f / b->unk4 * sqrtf((from - to).fn_lengthSq()), b->unk0, from, to,
                (const Struct_80007C74&)b->unk8);
}

// 0x801DC0E8
void Struct_801D8004::fn_801DC0E8(float dt) {
    Struct_801D7978* tray = fn_tray();
    if (fn_801D97A0(dt, true) == 1.0f) {
        fn_path()->fn_801E021C("OnDeliveryFailure", tray, 0);
        fn_machine().fn_vt0C("FadeOut", true, 0.0f);
    }
}

// 0x801DC1EC
void Struct_801D8004::fn_801DC1EC() {
    // NON-MATCHING: first draft
    Struct_80007C74 from = fn_position();
    float duration = unk21C * fn_path()->unk38;
    fn_801D96C4(duration, fn_bounce()->unk0, from, fn_part()->fn_801DCF9C(false),
                (const Struct_80007C74&)fn_bounce()->unk8);
}

// 0x801DC410
void Struct_801D8004::fn_801DC410(float dt) {
    Struct_801D7978* tray = fn_tray();
    if (fn_801D97A0(dt, true) == 1.0f) {
        fn_path()->fn_801E021C("OnDeliverySuccess", tray, 0);
        fn_machine().fn_vt0C("FadeOut", true, 0.0f);
    }
}

// 0x801DC514
// The food's FadeOut state: hides it
void Struct_801D8004::fn_801DC514()
{
    Struct_80023F8C::unk4->unk38->fn_80023FD4(false);
}

// 0x801DC530
// The food's FadeOut state, every step
void Struct_801D8004::fn_801DC530(float dt)
{
}
