// Breakin' Out: The mode part of an inmate (a "jail fish" in the scripts), who climbs down a bed
// sheet: it jumps onto the sheet, climbs, falls, jumps off and walks to the yard. It follows a
// queue of timed moves, each relative to an object and able to send a script event when it's done.
// The file name and the names in it are made up.

#include "game/minigames/jail/breakinout/unk_8022A220.h"
#include "game/minigames/jail/breakinout/unk_8022FDDC.h"
#include "game/minigames/jail/breakinout/unk_80225C48.h"
#include "game/minigames/jail/breakinout/unk_802263E0.h"
#include "game/minigames/jail/breakinout/unk_80226574.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/system/unk_800DA790.h"
#include "game/system/unk_800DA9D0.h"
#include "game/util/unk_801B81FC.h"
#include "game/minigames/jail/breakinout/unk_802350B4.h"
#include "game/minigames/jail/breakinout/unk_802384A8.h"
#include "game/minigames/jail/breakinout/unk_8024256C.h"
#include "engine/camera/unk_8004EB88.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/animation/unk_8001BE4C.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_8009D3A8.h"
#include "game/minigames/jail/breakinout/unk_8022F8E4.h"
#include "gmMachine.h"

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
int stricmp(const char* a, const char* b);
unsigned long strlen(const char* s);
}

extern const char* lbl_804E5FC0;   // unk_8024256C.cpp

// Defined further down
Struct_80007C74 fn_8022E880(const Struct_8022A220_Node* n, Struct_80021F3C* obj, bool always);
Struct_80031DC8_Matrix fn_8022EA58(Struct_80021F3C* obj, bool ltm);

inline Struct_80007C74::Struct_80007C74() {}

static float lbl_804E5F50 = 0.01f;
static float lbl_804E5F54 = 0.01f;
static float lbl_804E5F58 = 0.01f;
static float lbl_804E5F5C = 0.01f;
static float lbl_804E5F60 = 0.01f;
static float lbl_804E5F64 = 0.1f;
static float lbl_804E5F68 = 0.05f;
#pragma explicit_zero_data on
static float lbl_804E5F6C = 0.0f;
#pragma explicit_zero_data reset
static float lbl_804E5F70 = 1.0f;

static inline Struct_800331EC* fn_getMover(Struct_80021F3C* o) {
    return static_cast<Struct_800331EC*>(o->unk28);
}

// Pushes a mover by v
static inline void fn_push(Struct_800331EC* mover, const Struct_80007C74& v) {
    mover->fn_vt118(&v, false);
}

// Makes v a unit vector (or leaves it at 0) and returns the length it had
static inline float fn_normalize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v = v * (1.0f / len);
    }
    return len;
}

// The same, not returning the length
static inline void fn_makeUnit(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

static inline bool fn_differ(const Struct_80007C74& a, const Struct_80007C74& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

// Sets out to a point
static inline void fn_set(Struct_80007C74& out, float x, float y, float z) {
    out.x = x;
    out.y = y;
    out.z = z;
}

// Sets out to a + b
static inline void fn_setSum(Struct_80007C74& out, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(out, a.x + b.x, a.y + b.y, a.z + b.z);
}

// Sets out to a cross b
static inline void fn_setCross(Struct_80007C74& out, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(out, a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

// Sets out to where m puts v
static inline void fn_setTransformed(Struct_80007C74& out, const RwMatrixTag& m, const Struct_80007C74& v) {
    out.x = m.pos.x + (v.x * m.right.x + v.y * m.up.x + v.z * m.at.x);
    out.y = m.pos.y + (v.x * m.right.y + v.y * m.up.y + v.z * m.at.y);
    out.z = m.pos.z + (v.x * m.right.z + v.y * m.up.z + v.z * m.at.z);
}

static inline Struct_80007C74 fn_transformPoint(const RwMatrixTag& m, const Struct_80007C74& v) {
    Struct_80007C74 out;
    fn_setTransformed(out, m, v);
    return out;
}

inline void Struct_8022A220::fn_setMatrix(RwMatrixTag* m) {
    RwMatrixOptimize(m, 0);
    Struct_80021F3C* o = fn_owner();
    m->flags &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// The player it's with (0 if none)
static inline Struct_802263E0* fn_player(Struct_80026CAC h) {
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return static_cast<Struct_802263E0*>(o);
    }
    return 0;
}

// The distance between two points along the ground
static inline float fn_flatDistance(const Struct_80007C74& a, const Struct_80007C74& b) {
    float x = a.x - b.x;
    float z = a.z - b.z;
    return sqrtf(x * x + z * z);
}

// Moves an animation to phase
static inline void fn_setPhase(Struct_8001C9D4* s, float phase) {
    Struct_8001E37C* a = s->unk4;
    if (a != 0) {
        a->unk18 = phase * a->unk8->unk8;
        a->unk1C = a->unk18;
    }
}

// 0x8022A220
Struct_8022A220::Struct_8022A220()
    : Struct_8002CE84(0, 4, 0) {
    unk384.fn_8001CC78(0.25f, 0.25f);
    unk384.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
    unk384.unk1C = fn_8022A66C;
    unk384.unk20 = fn_8022F8C8;
    for (int i = 0; i < 11; i++) {
        unk384.fn_8001CCD4(&unk174[i]);
    }
    unk384.fn_8001CC84();
    unk2C = 0.0f;
    unk44 = 0.0f;
    unkBA = false;
    unkB8 = false;
    unkBC = 0;
    unkC0 = 0;
    fn_identity(&unkD0.unk0);
    unk110 = false;
    unk111 = false;
    unkC4 = 3.4028235e38f;
    unkC8 = 0.0f;
    unkB9 = true;
    unkA0.x = 0.0f;
    unkA0.y = 0.0f;
    unkA0.z = 0.0f;
    unkAC.x = 0.0f;
    unkAC.y = 0.0f;
    unkAC.z = 0.0f;
    unk16C = false;
    unk16D = false;
    unk16E = false;
}

// 0x8022A478
Struct_8022A220::~Struct_8022A220() {
    Struct_80225C48* arena = fn_8022C0EC();
    if (arena != 0) {
        Struct_80026CAC h = fn_owner()->unk58;
        arena->fn_802260F4(h, false);
    }
}

// 0x8022A58C
Struct_8022A220* fn_8022A58C(Struct_80021F3C* o, Struct_8022A58C_Data* data) {
    Struct_8022A220* m = (Struct_8022A220*)fn_800959F4(sizeof(Struct_8022A220), 0);
    new (m) Struct_8022A220;
    m->fn_vt10(o);
    m->unk45C = data->unk7C;
    fn_8022F8C4(lbl_804E6770);
    return m;
}

// 0x8022A66C
void Struct_8022A220::fn_8022A66C(void* data) {
    Struct_8022A220* m = static_cast<Struct_8022A220*>(data);
    m->unk174[0].unk14 = 2;
    m->unk174[0].unk28 = "Idle";
    m->unk174[1].unk14 = 2;
    m->unk174[1].unk28 = "Run";
    m->unk174[2].unk14 = 8;
    m->unk174[2].unk1C = 0.05f;
    m->unk174[2].unk28 = "ClimbDownSheet";
    m->unk174[3].unk14 = 2;
    m->unk174[3].unk28 = "SheetIdle";
    m->unk174[3].unk18 = 0.1f;
    m->unk174[3].unk20 = 0.1f;
    m->unk174[4].unk14 = 8;
    m->unk174[4].unk1C = 0.15f;
    m->unk174[4].unk28 = "SheetJump";
    m->unk174[5].unk14 = 8;
    m->unk174[5].unk1C = 0.15f;
    m->unk174[5].unk28 = "SheetFallGround";
    m->unk174[6].unk14 = 2;
    m->unk174[6].unk28 = "FreeFall";
    m->unk174[7].unk14 = 2;
    m->unk174[7].unk28 = "ClimbUpSheet";
    m->unk174[8].unk14 = 2;
    m->unk174[8].unk28 = "TrolleyJump";
    m->unk174[9].unk14 = 2;
    m->unk174[9].unk28 = "SpringPadBounceFly";
    m->unk174[10].unk14 = 8;
    m->unk174[10].unk1C = 0.15f;
    m->unk174[10].unk28 = "LandOnGround";
}

// 0x8022A7F0
void Struct_8022A220::fn_8022A7F0(Struct_80026CAC h, Struct_80007C74 a, Struct_80007C74 b,
                                  Struct_80007C74 c) {
    if (unk28 != 2) {
        fn_800DA790(fn_owner(), "OnCollectedWhileClimbingDown");
    }
    fn_8022F828();
    a.y = a.y > lbl_804E5F50 ? a.y : lbl_804E5F50;
    b.y = b.y > lbl_804E5F54 ? b.y : lbl_804E5F54;
    c.y = c.y > lbl_804E5F58 ? c.y : lbl_804E5F58;
    unk48.unk0.fn_push(Struct_8022A220_Step(unk45C.unk18, h, a, 9, "OnWheelieContact"));
    unk48.unk0.fn_push(Struct_8022A220_Step(0.1f, h, b, 6));
    unk48.unk0.fn_push(Struct_8022A220_Step(unk45C.unk1C, h, c, 0xA2));
    unkA0 = c;
    fn_8022B754(4, false);
}

// 0x8022AB9C
void Struct_8022A220::fn_8022AB9C(Struct_80026CAC h1, Struct_80026CAC h2,
                                  const Struct_80007C74& pos, float time) {
    fn_8022F828();
    unk48.unk0.fn_push(Struct_8022A220_Step(unk45C.unk20, h1, pos, 0x82));
    unk48.unk0.fn_push(
        Struct_8022A220_Step(unk45C.unk24 + time, h2, unk45C.unk0, 9, lbl_804E5FC0, h2));
    unk48.unk0.fn_push(Struct_8022A220_Step(unk45C.unk28, h2, unk45C.unk0 + unk45C.unkC, 0x11));
    fn_deref<Struct_80226574>(h2)->fn_802267B4()->fn_80243B10(time);
    fn_8022B754(5, false);
}

// v, or lo if it's less
static inline float fn_atLeast(float v, float lo) {
    return v > lo ? v : lo;
}

// Queues a step that takes time, relative to target
static inline void fn_pushStep(Struct_8022A220_List& list, float time, Struct_80021F3C* target, const Struct_80007C74& pos,
                               unsigned int flags) {
    list.fn_push(Struct_8022A220_Step(time, Struct_80026CAC(*target), pos, flags));
}

// 0x8022AF44
void Struct_8022A220::fn_8022AF44(Struct_80021F3C* target, bool arg, bool flag) {
    fn_8022F828();
    Struct_80007C74 p = static_cast<Struct_802263E0*>(target)->fn_80226554()->fn_80239AA0();
    Struct_80007C74 dir(unkA0.x - p.x, 0.0f, unkA0.z - p.z);
    fn_normalize(dir);
    Struct_80007C74 step = dir * 0.8f;
    Struct_80007C74 pos;
    fn_setSum(pos, unkA0, step);
    pos.y = unkA0.y - 0.1f;
    pos.y = fn_atLeast(pos.y, lbl_804E5F5C);
    unsigned int flags = 0x101;
    if (flag) {
        flags |= 8;
        unkB8 = false;
    } else {
        flags |= 4;
        unkB8 = true;
    }
    fn_pushStep(unk48.unk0, unk45C.unk2C, target, pos, flags);
    fn_detach();
    fn_getMover(fn_owner())->fn_vt114(true);
    fn_8022C968(target);
    fn_8022B754(6, false);
    fn_8022F8E4(fn_owner(), "OnSpooked", arg);
}

// 0x8022B2C4
void Struct_8022A220::fn_8022B2C4(Struct_80026CAC h, Struct_80007C74 pos) {
    fn_8022F828();
    pos.y = pos.y > lbl_804E5F60 ? pos.y : lbl_804E5F60;
    unk48.unk0.fn_push(Struct_8022A220_Step(0.3f, h, pos, 0));
    float time = 0.2f * fabsf(fn_getObject(h)->unk6C->unk10.pos.y - pos.y);
    time = lbl_804E5F64 > time ? lbl_804E5F64 : time;
    unk48.unk0.fn_push(Struct_8022A220_Step(time, h, lbl_804C0F60, 0x31));
    unk48.unk0.fn_push(Struct_8022A220_Step(0.3f, h, Struct_80007C74(-2.0f, 0.0f, 0.0f), 0x31));
}

// 0x8022B64C
bool Struct_8022A220::fn_8022B64C() {
    return unk44 >= 0.6f && unk28 == 1;
}

// 0x8022B67C
bool Struct_8022A220::fn_8022B67C() {
    return unk28 == 2 || (unk44 >= 0.6f && unk28 == 1);
}

// 0x8022B6B4
void Struct_8022A220::fn_8022B6B4() {
    unk48.unk0.fn_clear();
}

// The object's collision body
static inline Struct_80030D80* fn_body(Struct_80021F3C* o) {
    return o->unk2C;
}

// 0x8022B70C
bool Struct_8022A220::fn_8022B70C() {
    Struct_80030D80* c = fn_body(fn_owner());
    Struct_80009DAC* col = c->unk14;
    Struct_800331EC* mover = fn_getMover(fn_owner());
    return c->unk18 && unkBC == col->unk58 && !(mover->unk24 & 0x10);
}

// 0x8022B754
void Struct_8022A220::fn_8022B754(int state, bool force) {
    if (unk28 != state || force) {
        Struct_80225C48* arena = fn_8022C0EC();
        switch (state) {
        case 7: {
            Struct_80007C74 pos = fn_owner()->unk6C->unk10.pos;
            unk30 = arena->fn_80225E2C()->fn_8023588C(&pos);
            unkC4 = 3.4028235e38f;
            unkC8 = 0.0f;
            break;
        }
        case 1: {
            unk384.fn_8001CE00(fn_owner()->unk30);
            unk384.fn_8001D09C(0.01f);
            unk174[2].unkC = 1.0f;
            unk384.fn_8001CE54();
            fn_setPhase(&unk174[2], unk44);
            fn_owner()->unk38->fn_80023FD4(false);
            unk384.fn_8001D71C(0.0f);
            fn_owner()->unk30->unk2C = 5;
            fn_getMover(fn_owner())->fn_vt68(0x10);
            break;
        }
        case 6:
            fn_8022C898(true);
            break;
        case 3: {
            Struct_80026CAC h = unk30.unk10;
            Struct_80007C74 pos = unk30.unk0;
            fn_8022B2C4(h, pos);
            fn_8022C4FC(false);
            fn_800DA790(fn_owner(), "OnStartClimb");
            break;
        }
        case 4:
            unk16C = true;
            unk16E = false;
            fn_800DA790(fn_owner(), "OnJumpFromSheet");
            break;
        case 2:
            fn_8022FB5C(fn_owner(), "OnReadyForCollection", unk8C.unk10.fn_get());
            break;
        case 0:
            unkD0 = fn_matrix(fn_owner());
            break;
        }
        switch (unk28) {
        case 1:
            fn_owner()->unk30->unk2C = 0;
            fn_getMover(fn_owner())->fn_vt6C(0x10);
            unk384.fn_8001D71C(1.0f);
            break;
        case 6:
            fn_8022C4FC(true);
            break;
        }
        unk2C = 0.0f;
        unk28 = state;
    }
}

// 0x8022BAAC
void Struct_8022A220::fn_8022BAAC(float dt) {
    unk384.fn_8001CE00(fn_owner()->unk30);
    switch (unk28) {
    case 4:
        if (unk16C && fn_8019B028(&unk174[4], &unk16E, 0)) {
            unk16C = false;
        }
        if (!unk16C) {
            if (unk48.unk0.fn_count() <= 1) {
                unk174[0].unkC = 1.0f;
            } else {
                unk174[6].unkC = 1.0f;
            }
        }
        break;
    case 5:
        if (unk48.unk0.fn_count() != 0) {
            unk174[8].unkC = 1.0f;
        } else {
            unk174[9].unkC = 1.0f;
        }
        break;
    case 6: {
        int i = 8;
        if (unk48.unk0.fn_count() != 0 && (unk48.unk0.unk0->unk0.unk14 & 4)) {
            i = 6;
        }
        unk174[i].unkC = 1.0f;
        break;
    }
    case 3:
        if (unk48.unk0.fn_count() <= 2) {
            unk174[7].unkC = 1.0f;
        } else {
            unk174[8].unkC = 1.0f;
        }
        break;
    case 1:
        fn_8022BCAC(dt);
        break;
    case 2:
        if (unk174[2].unk4 != 0) {
            unk384.fn_8001D09C(0.01f);
        }
        unk174[3].unkC = 1.0f;
        break;
    case 0:
        unk174[0].unkC = 1.0f;
        break;
    default:
        fn_8022BD64(dt);
        break;
    }
    unk384.fn_8001CE54();
}

// Whether the model is drawn
static inline bool fn_isShown(const Struct_80042090* m) {
    return m->unk2C_80;
}

// 0x8022BCAC
void Struct_8022A220::fn_8022BCAC(float dt) {
    unk174[2].unkC = 1.0f;
    float speed = unk44;
    if (unk174[2].unk4 != 0 && speed < 0.98f) {
        Struct_80042090* model = fn_owner()->unk38;
        if (!fn_isShown(model)) {
            model->fn_80023FD4(true);
        }
        unk44 = fn_8019B244(&unk174[2], dt, 0.98f);
    }
    if (speed < 0.6f && unk44 >= 0.6f) {
        Struct_8021F870::fn_802200A8();
    }
}

// 0x8022BD64
void Struct_8022A220::fn_8022BD64(float dt) {
    Struct_800331EC* mover = fn_getMover(fn_owner());
    if (!mover->fn_vt104()) {
        unk174[6].unkC = 1.0f;
        return;
    }
    if (unk16D) {
        int i = unkB8 ? 5 : 10;
        if (!fn_8019B028(&unk174[i], &unk16E, 0)) {
            return;
        }
        unk16D = false;
    }
    Struct_8001DA18* anim = fn_owner()->unk30;
    float len = sqrtf(unkAC.fn_lengthSq());
    len += fn_length(*mover->fn_vtFC());
    if (mover->fn_vt50() & 4) {
        unk174[0].unkC = 1.0f;
    } else if (unk384.fn_8001CF74(len, &unk174[0], &unk174[1])) {
        if (len > 0.001f) {
            unk174[1].unkC = 1.0f;
            unk174[0].unkC = -1.0f;
            anim->fn_vt64(len, 8);
        }
    } else if (unk384.fn_8001CF74(len, &unk174[1], 0)) {
        anim->fn_vt64(len, 0x10);
    }
}

// 0x8022C0EC
Struct_80225C48* Struct_8022A220::fn_8022C0EC() {
    if (unk170.unk0 == 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(unk45C.unk30);
        if (o != 0) {
            unk170 = o->unk58;
        } else {
            return 0;
        }
    }
    Struct_80026CAC h = unk170;
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return static_cast<Struct_80225C48*>(o);
    }
    return 0;
}

// 0x8022C190
void Struct_8022A220::fn_vt0C() {
    this->~Struct_8022A220();
    fn_80095A24(this);
}

// 0x8022C1D4
void Struct_8022A220::fn_vt2C(float dt) {
    if (unk384.fn_8001D6A8()) {
        unkAC = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk2C += dt;
        if (unkBA) {
            Struct_80007C74 hit(0.0f, 0.0f, 0.0f);
            if (fn_8022C7D4(fn_owner(), &hit)) {
                unkBA = false;
            } else {
                fn_8022C5A8(dt, &hit);
            }
        }
        switch (unk28) {
        case 3:
        case 4:
        case 5:
        case 6:
            fn_8022CD58(dt);
            break;
        case 7:
            fn_8022DB38(dt);
            break;
        case 1:
            if (unk174[2].unk4 != 0 && unk44 >= 0.98f) {
                fn_8022B754(2, false);
            }
            break;
        }
        fn_8022DE44();
        fn_8022BAAC(dt);
        if (unk28 == 8) {
            Struct_8005DF84* world = lbl_804E67C8;
            Struct_80026CAC h(fn_owner());
            if (world->unk100.fn_find(h) == -1) {
                world->unk100.fn_80009A94(h);
            }
        }
    }
}

// 0x8022C3C8
bool Struct_8022A220::fn_vt14() {
    if (fn_owner() != 0 && fn_owner()->unk30 != 0) {
        fn_owner()->unk30->unkB0 = &unk384;
    }
    fn_8022B754(1, true);
    fn_8022C4FC(false);
    Struct_80225C48* arena = fn_8022C0EC();
    if (arena != 0) {
        arena->fn_802260F4(Struct_80026CAC(fn_owner()->unk58), true);
    }
    Struct_80009DAC* col = fn_owner()->unk2C->unk14;
    col->unk58 = 0x100;
    col->unk5C = 0;
    col->unk60 = 0;
    unkBC = col->unk58;
    unkC0 = col->unk5C;
    return true;
}

// 0x8022C4FC
void Struct_8022A220::fn_8022C4FC(bool on) {
    Struct_800331EC* mover = fn_getMover(fn_owner());
    if (on) {
        mover->fn_vt114(true);
        if (!fn_8022C7D4(fn_owner(), 0)) {
            unkBA = true;
        }
    } else {
        unkB9 = false;
        unkBA = false;
        mover->fn_vt114(false);
        fn_owner()->unk2C->fn_vt20(false);
    }
}

// 0x8022C5A8
void Struct_8022A220::fn_8022C5A8(float dt, Struct_80007C74* p) {
    Struct_800331EC* mover = fn_getMover(fn_owner());
    Struct_80007C74 pos = fn_8019B3A8(fn_owner());
    Struct_80007C74 dir(pos.x - p->x, 0.0f, pos.z - p->z);
    if (fn_isZero(dir)) {
        dir = Struct_80007C74(1.0f, 0.0f, 0.0f);
    } else {
        fn_makeUnit(dir);
    }
    unkAC = dir * 2.5f;
    fn_push(mover, unkAC * dt);
}

// 0x8022C7D4
bool Struct_8022A220::fn_8022C7D4(Struct_80021F3C* o, Struct_80007C74* out) {
    Struct_8001ED98* world = o->unk50->unk58;
    Struct_80009DAC* col = o->unk2C->unk14;
    Struct_80009DAC* hit = 0;
    if (!world->fn_80014EEC(&col->unk30, &col->unk3C, unkBC, 0, &hit)) {
        col->unk58 = unkBC;
        col->unk5C = unkC0;
        unkB9 = true;
        return true;
    }
    unkB9 = false;
    if (out != 0) {
        *out = hit->unk30;
    }
    return false;
}

// 0x8022C898
void Struct_8022A220::fn_8022C898(bool restore) {
    fn_detach();
    Struct_800331EC* mover = fn_getMover(fn_owner());
    if (restore) {
        Struct_80009DAC* col = fn_owner()->unk2C->unk14;
        col->unk58 = 0x100;
        col->unk5C = 0;
        if (!fn_8019CD34(fn_owner(), 0)) {
            fn_owner()->unk2C->fn_vt20(true);
        }
    }
    mover->fn_vt114(true);
}

// 0x8022C968
void Struct_8022A220::fn_8022C968(Struct_80021F3C* target) {
    fn_detach();
    Struct_80009DAC* col = fn_owner()->unk2C->unk14;
    Struct_80007C74 q = fn_8019B3A8(fn_owner());
    q.y = q.y > lbl_804E5F68 ? q.y : lbl_804E5F68;
    Struct_80007C74 pos = q;
    Struct_80007C74 from = static_cast<Struct_802263E0*>(target)->fn_80226554()->fn_80239ABC();
    from.y = q.y;
    Struct_80007C74 to = pos;
    Struct_80007C74 offset(0.0f, -col->unk3C.y, 0.0f);
    from -= offset;
    to -= offset;
    Struct_8005DF84* const world = lbl_804E67C8;
    Struct_8000A870 hit;
    bool blocked = world->unk58->fn_80014DC8(&from, &col->unk3C, 0x100, 0);
    bool crossed = false;
    if (!blocked) {
        Struct_80007C74 start = target->unk6C->unk10.pos;
        start.y = from.y;
        crossed = world->unk58->fn_800153B4(&start, &from, &col->unk3C, &hit, 0x100, 0);
    }
    if (blocked || crossed) {
        Struct_80007C74 home = fn_8022C0EC()->fn_80225E2C()->fn_80235F74();
        from.x = home.x;
        from.z = home.z;
    }
    if (world->unk58->fn_800153B4(&from, &to, &col->unk3C, &hit, 0x100, 0)) {
        Struct_80007C74 d = to - from;
        pos = from + d * (0.95f * hit.unk18);
        pos += offset;
    }
    if (fn_differ(pos, q)) {
        Struct_80031DC8_Matrix m = fn_owner()->unk6C->unk10;
        m.pos.x = pos.x;
        m.pos.y = pos.y;
        m.pos.z = pos.z;
        world->fn_8005F8B8(fn_owner(), fn_owner()->unk60[0], &m);
    }
}

static inline bool fn_turnTo(Struct_80031DC8_Matrix* m, Struct_80007C74 dir, float angle) {
    return fn_801B8720(m, &dir, angle);
}

// v, or hi if it's more
static inline float fn_atMost(float v, float hi) {
    return v < hi ? v : hi;
}

// 0x8022CD58
void Struct_8022A220::fn_8022CD58(float dt) {
    if (unk28 == 4 && unk16C) {
        float phase = unk174[4].unk4 != 0 ? unk174[4].unk4->fn_phase() : 0.0f;
        if (phase < 0.4f) {
            return;
        }
    }
    Struct_8022A220_Node* n = unk48.unk0.unk0;
    Struct_800331EC* mover = fn_getMover(fn_owner());
    if (n != 0) {
        Struct_80021F3C* obj = fn_findObject(n->unk0.unk4);
        if (unk48.unk40) {
            fn_8022EB98(n, obj);
            unk48.unk40 = false;
        }
        if (unk48.unk38 > 0.0f) {
            Struct_80031DC8_Matrix m = fn_owner()->unk6C->unk10;
            if (fn_turnTo(&m, unk48.unk2C, unk48.unk38 * dt)) {
                unk48.unk38 = 0.0f;
            }
            fn_setMatrix(&m);
        }
        Struct_80007C74 p = fn_owner()->unk6C->unk10.pos;
        if (!(n->unk0.unk14 & 0x20)) {
            unk48.unk20 += fn_8022E4A0() * dt;
        }
        float t = unk48.unk3C;
        bool done = false;
        unk48.unk3C += dt;
        if (unk48.unk3C >= n->unk0.unk0 && (n->unk0.unk14 & 0x20)) {
            done = true;
            dt = fn_greater(lbl_804E5F6C, n->unk0.unk0 - t);
        }
        Struct_80007C74 move(0.0f, 0.0f, 0.0f);
        if (n->unk0.unk14 & 8) {
            Struct_80007C74 start = unk48.unk8;
            if (n->unk0.unk14 & 0x100) {
                Struct_80031DC8_Matrix m = fn_8022EA58(obj, false);
                start = fn_transformPoint(m, start);
            }
            unk48.unk14 = fn_8022E880(n, obj, false);
            float r = fn_atMost(unk48.unk3C / n->unk0.unk0, lbl_804E5F70);
            Struct_80007C74 d = unk48.unk14 - start;
            Struct_80007C74 at = start + d * r;
            move = at - p;
            move.y = unk48.unk20.y * dt;
        } else {
            move = unk48.unk20 * dt;
        }
        Struct_80007C74 toTarget = unk48.unk14 - p;
        Struct_80007C74 next = p + move;
        const Struct_80007C74& gap = unk48.unk14 - next;
        if (fn_dot(gap, move) < 0.0f) {
            float moveLen = sqrtf(fn_dot(move, move));
            float len = sqrtf(fn_dot(toTarget, toTarget));
            if (moveLen > len && next.y < unk48.unk14.y) {
                done = true;
                fn_makeUnit(move);
                move *= sqrtf(fn_dot(toTarget, toTarget));
            }
        }
        // Not used: all that's left of it in the game is a compare with 0
        float dist = fn_length(toTarget);
        float distSq = fn_dot(toTarget, toTarget);
        if ((n->unk0.unk14 & 4) && toTarget.y > 0.0f) {
            done = true;
        }
        bool falling = false;
        if (move.y < 0.0f || mover->fn_vtE8()->y < 0.0f) {
            falling = true;
        }
        if ((falling && toTarget.y > 0.0f) || sqrtf(distSq) < 0.05f || done) {
            if (unk48.unk38 > 0.0f) {
                fn_8019C114(fn_owner(), unk48.unk2C, Struct_80007C74(0.0f, 1.0f, 0.0f));
            }
            if (n->unk0.unk18 != 0 && strlen(n->unk0.unk18) != 0) {
                Struct_80021F3C* const target = fn_getObject(n->unk0.unk1C);
                if (target != 0) {
                    if (target->fn_vt44() == 0x73 &&
                        stricmp(n->unk0.unk18, lbl_804E5FC0) == 0) {
                        static_cast<Struct_80226574*>(target)->fn_802267B4()->fn_80243C34();
                    }
                    fn_8022FB5C(fn_owner(), n->unk0.unk18, target);
                } else {
                    fn_800DA790(fn_owner(), n->unk0.unk18);
                }
            }
            unk48.unk0.fn_popFront();
            unk48.unk40 = true;
        }
        if (unk28 == 6) {
            fn_8022E0E0(obj);
        }
        if (fn_owner()->unk2C->unk18) {
            Struct_80031DC8_Matrix m = fn_owner()->fn_matrix();
            m.pos.x += move.x;
            m.pos.y += move.y;
            m.pos.z += move.z;
            m.flags &= ~0x20000;
            RwFrameTransform(fn_owner()->unk6C, &m, 0);
        } else {
            fn_push(mover, move);
        }
    }
    if (unk48.unk0.unk0 == 0) {
        switch (unk28) {
        case 5:
            fn_8022E044();
            fn_8022B754(8, false);
            break;
        case 6:
            unk16D = true;
            unk16E = false;
            fn_8022B754(7, false);
            break;
        case 3:
            fn_8022B754(8, false);
            break;
        default:
            fn_8022B754(0, false);
            break;
        }
    }
}

// Whether a and b are exactly the same
static inline bool fn_same(const Struct_80007C74& a, const Struct_80007C74& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// 0x8022DB38
void Struct_8022A220::fn_8022DB38(float dt) {
    if (unk16D) {
        return;
    }
    fn_8022C0EC();
    Struct_800331EC* mover = fn_getMover(fn_owner());
    Struct_80007C74 at = fn_owner()->unk6C->unk10.pos;
    Struct_80007C74 p = unk30.unk0;
    p.x += 0.2f;
    float dist = fn_flatDistance(p, at);
    if (mover->fn_vt50() == 0 || mover->fn_vt50() == 2) {
        if ((!unk111 && fn_same(*mover->fn_vt80(), p)) || dist < 1.0f) {
            fn_8022B754(3, false);
        } else {
            mover->fn_vt54(1);
            mover->fn_vt8C(&p);
        }
    } else if (dist < 0.5f) {
        mover->fn_vt54(0);
        mover->fn_vtB0(0.0f);
        fn_8022B754(3, false);
    }
    if (unk28 == 7 && mover->fn_vt50() != 0) {
        mover->fn_vt68(2);
    }
}

// 0x8022DE44
void Struct_8022A220::fn_8022DE44() {
    if (unk28 == 0) {
        Struct_802263E0* player = fn_player(unkCC);
        if (player != 0) {
            Struct_80031DC8_Matrix offset = player->fn_80226554()->fn_80239EBC(true);
            offset.pos.x = lbl_804C0F60.x;
            offset.pos.y = lbl_804C0F60.y;
            offset.pos.z = lbl_804C0F60.z;
            Struct_80031DC8_Matrix m = unkD0.unk0;
            fn_800951F8(&m, &offset);
            fn_setMatrix(&m);
        }
    }
}

// 0x8022E044
void Struct_8022A220::fn_8022E044() {
    Struct_80021F3C* obj = fn_getObject(unkCC);
    if (obj != 0 && obj->fn_vt44() == 0x71) {
        fn_8022FB5C(obj, "OnJailFishRescued", fn_owner());
    }
}

// 0x8022E0E0
void Struct_8022A220::fn_8022E0E0(Struct_80021F3C* obj) {
    Struct_802384A8* part = static_cast<Struct_802263E0*>(obj)->fn_80226554();
    Struct_80031DC8_Matrix m = fn_owner()->unk6C->unk10;
    Struct_80007C74 old = m.pos;
    fn_800951F8(&m, &part->unk4F0.unk0);
    Struct_80007C74 pos = m.pos;
    Struct_800331EC* mover = fn_getMover(fn_owner());
    fn_push(mover, pos - old);
    Struct_80007C74 up = m.up;
    fn_makeUnit(up);
    Struct_80007C74 at = m.at;
    fn_makeUnit(at);
    fn_8019C114(fn_owner(), at, up);
}

// 0x8022E4A0
Struct_80007C74 Struct_8022A220::fn_8022E4A0() {
    return *fn_getMover(fn_owner())->fn_vtF0();
}

// 0x8022E4F8
Struct_80007C74 Struct_8022A220::fn_8022E4F8(Struct_80007C74 target, float t) {
    Struct_80007C74 pos = fn_owner()->unk6C->unk10.pos;
    Struct_80007C74 d(target.x - pos.x, target.y - pos.y, target.z - pos.z);
    Struct_80007C74 down = *fn_getMover(fn_owner())->fn_vtF0();
    float len = fn_normalize(down);
    Struct_80007C74 side;
    fn_setCross(side, down, d);
    fn_normalize(side);
    Struct_80007C74 ahead;
    fn_setCross(ahead, side, down);
    float speed = fn_dot(ahead, d) / t;
    float height = -fn_dot(down, d);
    float lift = (height - t * (0.5f * -len * t)) / t;
    Struct_80007C74 up = -down;
    Struct_80007C74 v = up * lift + ahead * speed;
    return v;
}

// 0x8022E880
// Where step n goes (relative to obj if its flags say so, or always)
Struct_80007C74 fn_8022E880(const Struct_8022A220_Node* n, Struct_80021F3C* obj, bool always) {
    if (obj == 0) {
        return n->unk0.unk8;
    }
    if (always || (n->unk0.unk14 & 1)) {
        Struct_80031DC8_Matrix m = fn_8022EA58(obj, true);
        if (n->unk0.unk14 & 0x10) {
            return n->unk0.unk8 + Struct_80007C74(m.pos);
        }
        Struct_80007C74 p;
        fn_setTransformed(p, m, n->unk0.unk8);
        return p;
    }
    return n->unk0.unk8;
}

// 0x8022EA58
// obj's matrix, in the world or local
Struct_80031DC8_Matrix fn_8022EA58(Struct_80021F3C* obj, bool ltm) {
    if (ltm) {
        const RwMatrixTag* m = RwFrameGetLTM(obj->unk6C);
        return *m;
    }
    return obj->unk6C->unk10;
}

static inline unsigned int fn_countFrom(const Struct_8022A220_Node* n) {
    unsigned int count = 0;
    for (const Struct_8022A220_Node* i = n; i != 0; i = i->unk24) {
        count++;
    }
    return count;
}

// 0x8022EB98
void Struct_8022A220::fn_8022EB98(Struct_8022A220_Node* n, Struct_80021F3C* obj) {
    Struct_8022A220_Matrix inverse;
    fn_identity(&inverse.unk0);
    if (obj != 0) {
        inverse = reinterpret_cast<const Struct_8022A220_Matrix&>(obj->fn_matrix());
        fn_80094840(&inverse.unk0);
    }
    unk48.unk3C = 0.0f;
    if (n->unk0.unk14 & 2) {
        if (fn_owner()->fn_80022E30()->fn_parent() != obj->fn_80022E30()) {
            Struct_80031DC8_Matrix m = *RwFrameGetLTM(fn_owner()->unk6C);
            fn_800951F8(&m, &inverse.unk0);
            fn_setMatrix(&m);
            obj->fn_80022E30()->fn_8002D240(fn_owner()->fn_80022E30(), 0);
        }
        fn_8022C4FC(false);
    } else {
        fn_8022C898(unk28 == 6);
    }
    const RwV3d& at = RwFrameGetLTM(fn_owner()->unk6C)->pos;
    unk48.unk8.x = at.x;
    unk48.unk8.y = at.y;
    unk48.unk8.z = at.z;
    if (n->unk0.unk14 & 0x100) {
        unk48.unk8 = fn_transformPoint(inverse.unk0, unk48.unk8);
    }
    unk48.unk14 = fn_8022E880(n, obj, false);
    if (n->unk0.unk14 & 0x20) {
        unk48.unk20 = unk48.unk14 - Struct_80007C74(fn_owner()->unk6C->unk10.pos);
        unk48.unk20 *= 1.0f / n->unk0.unk0;
    } else if (n->unk0.unk14 & 4) {
        unk48.unk20.x = unk48.unk20.z = 0.0f;
    } else {
        unk48.unk20 = fn_8022E4F8(unk48.unk14, n->unk0.unk0);
    }
    if (n->unk0.unk14 & 0x40) {
        RwFrame* frame = fn_owner()->unk6C;
        Struct_80007C74 dir(unk48.unk14.x - frame->unk10.pos.x, 0.0f,
                            unk48.unk14.z - frame->unk10.pos.z);
        fn_makeUnit(dir);
        fn_8019C114(fn_owner(), dir, Struct_80007C74(0.0f, 1.0f, 0.0f));
    }
    if (n->unk0.unk14 & 0x80) {
        Struct_80007C74 next;
        Struct_8022A220_Node* second = unk48.unk0.unk0;
        if (fn_countFrom(second) > 1) {
            if (second != 0) {
                second = second->unk24;
            }
            next = fn_8022E880(second, fn_getObject(second->unk0.unk4), true);
        } else {
            next = fn_8022E880(n, obj, true);
        }
        unk48.unk2C = next - fn_8019B3A8(fn_owner());
        unk48.unk2C.y = 0.0f;
        fn_makeUnit(unk48.unk2C);
        if (n->unk0.unk14 & 2) {
            fn_8019BD48(&inverse.unk0, &unk48.unk2C);
        }
        RwFrame* frame = fn_owner()->unk6C;
        unk48.unk38 = fabsf(fn_8018D2C8(frame->unk10.at.x, frame->unk10.at.z,
                                         unk48.unk2C.x, unk48.unk2C.z));
        unk48.unk38 /= n->unk0.unk0;
        unk48.unk38 *= 1.2f;
    } else {
        unk48.unk2C = Struct_80007C74(0.0f, 0.0f, 0.0f);
        unk48.unk38 = 0.0f;
    }
}

// Sets v to zero, x first
static inline void fn_zero(Struct_80007C74& v) {
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
}

// 0x8022F828
void Struct_8022A220::fn_8022F828() {
    unk48.unk40 = true;
    fn_zero(unk48.unk8);
    fn_zero(unk48.unk14);
    fn_zero(unk48.unk20);
    fn_zero(unk48.unk2C);
    unk48.unk38 = unk48.unk3C = 0.0f;
    unk48.unk0.fn_clear();
}

// 0x8022F8C4
// Registers its script functions (there are none)
void fn_8022F8C4(gmMachine* a_machine) {
}

// 0x8022F8C8
// An animation event (ignored)
void fn_8022F8C8(void* data, Struct_8001C9D4* s, const char* event) {
}
