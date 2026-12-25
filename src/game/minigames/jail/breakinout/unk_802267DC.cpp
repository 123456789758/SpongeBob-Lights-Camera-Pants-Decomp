// Breakin' Out: The mode part of the police claw, which takes a player the watch light has caught
// to the containment: it waits, flies to a point over the player (catching them, or following
// them), turns to face them, comes down onto them, drops them in and frees itself. Its hands turn
// as it goes, a beam is drawn to it, and it is kept in front of a set of planes. The file name and
// the names in it are made up.
// NON-MATCHING: 12 functions

#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/jail/breakinout/unk_802267DC.h"
#include "game/effects/unk_800A6FC4.h"
#include "game/objects/unk_800DC2D4.h"
#include "game/util/unk_801B81FC.h"
#include "game/util/unk_8019B028.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "game/minigames/jail/breakinout/unk_802263E0.h"
#include "game/minigames/jail/breakinout/unk_8022FDDC.h"
#include "game/minigames/jail/breakinout/unk_802350B4.h"
#include "game/minigames/jail/breakinout/unk_802384A8.h"
#include "game/minigames/jail/breakinout/unk_8024256C.h"
#include "engine/math/unk_80007C74.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_8003CA18.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "engine/math/unk_8009D3A8.h"
#include "gmMachine.h"

extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

// The object a mode part carries: it has a beam drawn to it
class Struct_802267DC_Owner : public Struct_80021F3C {
public:
    /* 0x70 */ Struct_800A76D8* unk70;
};

// The values a mode part is made with
struct Struct_80226988_Data {
    /* 0x00 */ char unk0[0x7C];
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
};

extern signed char lbl_804E6938;

void fn_8022A1FC(gmMachine* a_machine);

#pragma explicit_zero_data on
static float lbl_804E5F48 = 0.8f - 0.000001f;
#pragma explicit_zero_data reset

inline Struct_80007C74::Struct_80007C74() {}

// The player object handle is for, when it's known to be one (0 if it has been freed)
static inline Struct_802263E0* fn_lookup(const Struct_80026CAC& handle) {
    // NON-MATCHING: first draft
    Struct_80026CAC h = handle;
    Struct_802263E0* o = static_cast<Struct_802263E0*>(fn_getObject(h));
    if (o != 0) {
        return o;
    }
    return 0;
}

// The player object h is a handle to (0 if none, or freed)
static inline Struct_802263E0* fn_getTarget(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    if (h.unk0 == 0) {
        return 0;
    }
    return fn_lookup(h);
}

// Whatever h is a handle to, a player object or not (0 if none, or freed)
static inline Struct_80021F3C* fn_getAny(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    if (h.unk0 == 0) {
        return 0;
    }
    return fn_getObject(h);
}

// The movement part of the object h is a handle to (0 if none, or freed)
static inline Struct_80031DC8* fn_getMover(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getTarget(h);
    return o != 0 ? o->unk28 : 0;
}

// The position of h's object (0 if it has been freed)
static inline Struct_80007C74 fn_objectPos(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return Struct_80007C74(o->unk6C->unk10.unk30);
    }
    return lbl_804C0F60;
}

// Whether o's model has been drawn in the world's last frame
static inline bool fn_isDrawn(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    unsigned int frame = o->unk50->unk8;
    return o->unk38->unk30 == frame;
}

// Finds how far along dir from pos the plane is (false if dir runs along it)
static inline bool fn_hitPlane(const Struct_80007C74& pos, const Struct_80007C74& dir,
                               const Struct_8000DCDC& plane,
                               float* t) {
    // NON-MATCHING: first draft
    float into = fn_dot(plane.unk0, dir);
    if (fabsf(into) < 0.000001f) {
        return false;
    }
    *t = -((fn_dot(plane.unk0, pos) - plane.unkC) / into);
    return true;
}

// v scaled to length 1 (zero if it has no length)
static inline Struct_80007C74 fn_unit(const Struct_80007C74& v) {
    // NON-MATCHING: first draft
    float len = sqrtf(v.fn_lengthSq());
    Struct_80007C74 r = v;
    if (len == 0.0f) {
        r.x = r.y = r.z = 0.0f;
    } else {
        r *= 1.0f / len;
    }
    return r;
}

// Turns each row of m about the x axis by the given angle
static inline void fn_rotateRowX(RwV3d& v, float s, float c) {
    // NON-MATCHING: first draft
    float y = v.y;
    float z = v.z;
    v.y = y * c + z * -s;
    v.z = y * s + z * c;
}

static inline void fn_rotateRowsX(RwMatrix* m, float degrees) {
    // NON-MATCHING: first draft
    float s = sin(0.017453292f * degrees);
    float c = cos(0.017453292f * degrees);
    fn_rotateRowX(m->unk0, s, c);
    fn_rotateRowX(m->unk10, s, c);
    fn_rotateRowX(m->unk20, s, c);
    fn_rotateRowX(m->unk30, s, c);
}

// Cleans m up, for a frame to be set to it
static inline void fn_cleanUp(RwMatrix* m) {
    // NON-MATCHING: first draft
    RwMatrixOptimize(m, 0);
    m->unkC &= ~0x20000;
}

// 0x802267DC
Struct_802267DC::Struct_802267DC() : Struct_8002CE84(0, 4, 0) {
    unkB4 = false;
    unk80 = false;
    unk31 = false;
    unk32 = false;
    unk70 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk34 = 3.4028235e38f;
    unk38 = 6.2831855f;
    unk88.unk0 = 0;
    unk28.unk0 = 0;
    unk2C = 1;
    unk4C = 0.0f;
    unk50 = 0.0f;
    unk54 = 0.0f;
    unk58 = 0.0f;
    unk5C = 7.0f;
    unk60 = 0.0f;
    unk64 = 0.0f;
    unk68 = 0.0f;
    unk6C = 0.0f;
    unk7C = 0.0f;
    unk3C = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk48 = 0.0f;
    unk8C = 0.0f;
    unk30 = false;
    unk84 = 0;
    unk81 = false;
}

// 0x802268F4
Struct_802267DC::~Struct_802267DC() {
    if (unk28.unk0 != 0) {
        fn_80227420();
    }
}

// 0x80226988
// Makes one for o from its data
Struct_802267DC* fn_80226988(Struct_80021F3C* o, Struct_80226988_Data* data) {
    Struct_802267DC* m = (Struct_802267DC*)fn_800959F4(sizeof(Struct_802267DC), 0);
    new (m) Struct_802267DC;
    m->fn_vt10(o);
    m->unk4C = data->unk7C;
    m->unk50 = data->unk80;
    m->unk54 = data->unk84;
    m->unk58 = data->unk88;
    m->unk5C = data->unk8C;
    m->unk60 = data->unk90;
    m->unk64 = data->unk94;
    m->unk6C = data->unk98;
    fn_8022A1FC(lbl_804E6770);
    return m;
}

// 0x80226A40
// Releases it
void Struct_802267DC::fn_vt0C() {
    this->~Struct_802267DC();
    fn_80095A24(this);
}

// 0x80226A84
// Steps it on by dt
void Struct_802267DC::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    if (!unk81) {
        if (fn_802270E8() == 0) {
            fn_802273DC();
        }
        switch (unk2C) {
        case 2:
            fn_80227A60(dt);
            break;
        case 4:
            fn_80227DF0(dt);
            break;
        case 5:
            fn_802294E0();
            break;
        case 6:
            fn_80229824(dt);
            break;
        case 7:
            fn_80229A24(dt);
            break;
        case 8:
            fn_80229F58(dt);
            break;
        case 3:
            fn_80227FE4(dt);
            break;
        case 9:
            break;
        }
        bool move = false;
        Struct_802384A8* part = fn_80227134();
        if (part != 0 && part->fn_8023A3EC(&fn_owner()->unk58)) {
            if (unk2C != 4) {
                move = true;
            }
        } else if (unk2C == 5) {
            move = true;
        }
        if (move) {
            Struct_80007C74 pos = fn_owner()->unk6C->unk10.unk30;
            Struct_80007C74 goal = fn_80227BEC();
            Struct_80007C74 offset = unk3C;
            fn_8019BD48(&fn_owner()->unk6C->unk10, &offset);
            fn_8022767C(pos - goal - offset);
        }
        unk30 = false;
    }
}

// 0x80226CC0
// Turns hand i to angle
void Struct_802267DC::fn_80226CC0(int i, float angle) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getObject(unk90[i]);
    if (o != 0) {
        Struct_80007C74 pos = o->unk6C->unk10.unk30;
        Struct_80104D88_Matrix m;
        fn_identity(&m.unk0);
        float s = sin(angle);
        float c = cos(angle);
        m.unk0.unk0.x = c;
        m.unk0.unk0.y = s;
        m.unk0.unk10.x = -s;
        m.unk0.unk10.y = c;
        fn_rotateRowsX(&m.unk0, -30.0f);
        m.unk0.unk30.x = pos.x;
        m.unk0.unk30.y = pos.y;
        m.unk0.unk30.z = pos.z;
        fn_cleanUp(&m.unk0);
        RwFrameTransform(o->unk6C, &m.unk0, 0);
    }
}

// 0x80226EE4
// Turns the two hands to angle, one each way
void Struct_802267DC::fn_80226EE4(float angle) {
    unk8C = angle;
    fn_80226CC0(0, angle);
    fn_80226CC0(1, -angle);
}

// 0x80226F34
// The object's model calls this before drawing (unk_802256E0.cpp sets it): draws the beam from the
// object down to the floor
extern "C" void fn_80226F34(Struct_80042090* model) {
    Struct_802267DC_Owner* owner = static_cast<Struct_802267DC_Owner*>(model->Struct_80023F8C::unk4);
    Struct_800A76D8* beam = owner->unk70;
    lbl_804E6938 = -1;
    Struct_80007C74 pos = owner->unk6C->unk10.unk30;
    beam->fn_800A76D8((RwV3d*)&pos);
    const Struct_80007C74& end = fn_80237794(pos);
    beam->fn_800A7704((RwV3d*)&end);
    beam->fn_vt14(0.01f);
    beam->fn_vt18();
    lbl_804E6938 = 0;
}

// 0x80226FDC
// Switches it on: finds the object's seat and hands
bool Struct_802267DC::fn_vt14() {
    Struct_80021F3C* owner = fn_owner();
    for (Struct_8002CF54* c = owner->unk3C->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
        Struct_80021F3C* o = c->fn_80023F9C();
        if (o->unk38 == 0) {
            unk88 = o->unk58;
        } else if (o->unk6C->unk10.unk10.x < 0.0f) {
            unk90[0] = o->unk58;
        } else {
            unk90[1] = o->unk58;
        }
    }
    static_cast<Struct_800DC534*>(owner->unk28)->fn_vt68(0x200);
    unk68 = static_cast<Struct_800DC534*>(owner->unk28)->fn_vt90();
    if (fn_owner()->unk38 != 0) {
        fn_owner()->fn_80023934(false);
    }
    fn_80226EE4(0.5235988f);
    return true;
}

// 0x802270E4
void Struct_802267DC::fn_vt18() {
}

// 0x802270E8
// The player it's after (0 if none)
Struct_80021F3C* Struct_802267DC::fn_802270E8() {
    if (unk28.unk0 == 0) {
        return 0;
    }
    return fn_getObject(unk28);
}

// 0x80227134
// The player's mode part (0 if there's no player)
Struct_802384A8* Struct_802267DC::fn_80227134() {
    Struct_802263E0* target = fn_getTarget(unk28);
    if (target == 0) {
        return 0;
    }
    return target->fn_80226554();
}

// 0x802271BC
// Takes h as the player to go after (false if it can't just now)
bool Struct_802267DC::fn_802271BC(const Struct_80026CAC& h) {
    if (unk32 || (unk2C > 4 && unk2C != 8)) {
        return false;
    }
    if (unk8C < 0.5235988f) {
        return false;
    }
    if (unk2C == 8 && unk31 && fn_owner()->unk6C->unk10.unk30.y < 4.0f) {
        return false;
    }
    unk31 = false;
    Struct_802263E0* target = fn_lookup(h);
    if (target != 0) {
        if (target->fn_80226554()->unk428) {
            fn_80227420();
            return false;
        }
        Struct_802384A8* part = target->fn_80226554();
        part->unk428 = true;
    }
    unk34 = 3.4028235e38f;
    unk38 = 6.2831855f;
    fn_80227420();
    unk28 = h;
    if (!fn_owner()->unk38->unk2C_80) {
        fn_802274DC(2);
    } else {
        fn_802274DC(3);
    }
    return true;
}

// 0x8022734C
// Pauses and unpauses it
void Struct_802267DC::fn_8022734C(bool pause) {
    unk81 = pause;
    Struct_80031DC8* mover = fn_owner()->unk28;
    if (pause) {
        unk84 = mover->fn_vt50();
        mover->fn_vt54(0);
    } else {
        mover->fn_vt54(unk84);
    }
}

// 0x802273DC
// The player has gone: lets go of them
void Struct_802267DC::fn_802273DC() {
    fn_80227420();
    if (unk28.unk0 == 0) {
        fn_802274DC(8);
    }
}

// 0x80227420
// Lets go of the player (keeping them if they're still carried)
void Struct_802267DC::fn_80227420() {
    Struct_802263E0* target = fn_lookup(unk28);
    if (target != 0) {
        Struct_802384A8* part = target->fn_80226554();
        part->unk428 = false;
        if (!target->fn_80226554()->fn_8023A3EC(&fn_owner()->unk58)) {
            unk28.unk0 = 0;
        }
    }
    unkB4 = false;
}

// 0x802274DC
// Changes the state
void Struct_802267DC::fn_802274DC(int state) {
    unk30 = true;
    if (unk2C != state) {
        int old = unk2C;
        unk2C = state;
        switch (old) {
        case 4:
            unk70 = Struct_80007C74(0.0f, 0.0f, 0.0f);
            unk48 = 0.0f;
            break;
        case 7: {
            Struct_802263E0* target = fn_getTarget(unk28);
            Struct_802384A8* part = target != 0 ? target->fn_80226554() : 0;
            if (part != 0) {
                part->fn_8023944C(0, unk58);
                part->unk428 = false;
            }
            break;
        }
        }
        switch (state) {
        case 3:
            fn_owner()->unk28->fn_vt54(0);
            break;
        case 2:
            fn_80227A60(0.0f);
            break;
        case 5:
            fn_80228F80();
            break;
        case 6:
            fn_802295AC();
            break;
        case 7:
            fn_802299EC();
            break;
        case 8:
            fn_80229E84();
            break;
        default:
            break;
        }
        unk34 = 3.4028235e38f;
        unk38 = 6.2831855f;
    }
}

// 0x8022767C
// Moves the player by delta
void Struct_802267DC::fn_8022767C(const Struct_80007C74& delta) {
    // NON-MATCHING: first draft
    if (fn_getTarget(unk28) != 0) {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_getMover(unk28));
        mover->fn_vt118(&delta, false);
        Struct_80021F3C* t = fn_getTarget(unk28);
        const RwV3d& at = fn_owner()->unk6C->unk10.unk20;
        Struct_80007C74 dir = fn_unit(Struct_80007C74(at.x, 0.0f, at.z));
        fn_8019C114(t, dir, Struct_80007C74(0.0f, 1.0f, 0.0f));
    } else {
        Struct_80021F3C* o = fn_getAny(unk28);
        if (o != 0 && o->unk50 != 0 && o->unk60[0] != 0) {
            Struct_80031DC8_Matrix m = o->unk6C->unk10;
            m.unk30.x += delta.x;
            m.unk30.y += delta.y;
            m.unk30.z += delta.z;
            o->unk50->fn_8005F8B8(o, o->unk60[0], &m);
        }
    }
}

// 0x80227A60
// State 2: waits, then appears over the floor under the goal
void Struct_802267DC::fn_80227A60(float dt) {
    if (unk7C < unk4C) {
        unk7C += dt;
    } else {
        Struct_80042090_Sphere sphere;
        if (fn_owner()->unk38->fn_vt48(&sphere)) {
            Struct_80007C74 goal = fn_80227BEC();
            Struct_80007C74 floor = fn_80237794(goal);
            Struct_80031DC8_Matrix m = fn_owner()->fn_matrix();
            floor.y += 0.05f;
            m.unk30.x = floor.x;
            m.unk30.y = floor.y;
            m.unk30.z = floor.z;
            m.unkC &= ~0x20000;
            RwFrameTransform(fn_owner()->unk6C, &m, 0);
            if (fn_owner()->unk38 != 0) {
                fn_owner()->fn_80023934(true);
            }
            fn_802274DC(4);
        }
    }
}

// 0x80227BEC
// Where the player is (relative to the seat), or over a collision box if there's no player
Struct_80007C74 Struct_802267DC::fn_80227BEC() {
    // NON-MATCHING: first draft
    if (fn_getTarget(unk28) != 0) {
        Struct_80007C74 p = fn_lookup(unk28)->fn_80226554()->fn_80239548();
        return p - fn_objectPos(unk88);
    } else {
        Struct_80021F3C* o = fn_getAny(unk28);
        Struct_80007C74 pos(0.0f, 0.0f, 0.0f);
        if (o != 0 && o->unk2C != 0) {
            Struct_80009DAC* box = o->unk2C->unk14;
            if (box != 0) {
                pos = box->unk30;
                pos.y += 0.8f * box->unk3C.y;
            }
        }
        return pos;
    }
}

// 0x80227DF0
// State 4: flies to the goal
void Struct_802267DC::fn_80227DF0(float dt) {
    if (fn_getTarget(unk28) != 0) {
        fn_80228054(dt);
    } else {
        Struct_80021F3C* o = fn_getAny(unk28);
        if (o != 0) {
            Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
            if (mover != 0) {
                switch (mover->fn_vt4C()) {
                case 5:
                    mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
                    if (mover != 0) {
                        if (unk30) {
                            Struct_80007C74 goal = fn_80227BEC();
                            float speed = unk50;
                            mover->fn_vt54(1);
                            mover->fn_vt68(2);
                            mover->fn_vt84(&goal);
                            mover->fn_vt8C(speed);
                        } else if (mover->fn_vt50() != 1) {
                            fn_802274DC(5);
                        }
                    }
                    break;
                }
            }
        }
    }
}

// 0x80227FE4
// State 3: comes over the player, facing their way
void Struct_802267DC::fn_80227FE4(float dt) {
    bool turned = fn_802284F8(dt);
    bool there = fn_80228918(dt, false);
    if (there && turned) {
        fn_802274DC(4);
    }
}

// 0x80228054
void Struct_802267DC::fn_80228054(float dt) {
    // NON-MATCHING: first draft
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    Struct_80007C74 pos = fn_owner()->unk6C->unk10.unk30;
    mover->fn_vt80();
    unk7C += dt;
    Struct_80007C74 p = fn_lookup(unk28)->fn_80226554()->fn_80239548();
    Struct_80007C74 goal = p - fn_objectPos(unk88);
    bool there = false;
    bool closed = false;
    if (unk32) {
        there = fn_80228918(5.0f * dt, true);
        closed = fn_800FCFA0(&unk8C, 0.0f, 3.1415927f * dt);
        fn_80226EE4(unk8C);
    } else {
        fn_80230260(&unk70, &pos, &goal, 55.0f, 10.0f, 6.0f, dt);
        fn_80228E00(unk70 * dt);
        if (unk34 >= 0.8f) {
            float height = fabsf(pos.y - goal.y);
            if (height < unk34) {
                unk34 = height;
            }
            float rise = dt * unk50;
            if (!fn_isDrawn(fn_owner())) {
                Struct_8000DCDC plane = fn_8023774C();
                float t;
                if (fn_hitPlane(pos, Struct_80007C74(0.0f, -1.0f, 0.0f), plane, &t)) {
                    t -= 0.05f;
                    if (t > 0.0f) {
                        rise = rise > t ? rise : t;
                    }
                }
            }
            if (unk48 < 0.5f) {
                rise += 5.0f * dt;
            }
            unk48 += rise;
            float left = unk34 - rise;
            unk34 = lbl_804E5F48 > left ? lbl_804E5F48 : left;
        }
        if (unk34 < 0.8f) {
            Struct_802263E0* target = fn_lookup(unk28);
            if (target != 0 && !unk80) {
                if (target->fn_80226554()->fn_80239D08() && !unk32) {
                    target->fn_80226554()->fn_8023A440(3, false);
                    unk32 = true;
                    unk34 = 3.4028235e38f;
                }
            }
        } else {
            mover->fn_push(Struct_80007C74(0.0f, goal.y + unk34 - pos.y, 0.0f));
        }
    }
    bool faced = fn_802284F8(dt);
    if (there && faced && closed) {
        fn_802274DC(5);
    }
}

// 0x802284F8
// Turns to face the way the player faces (true once it does)
bool Struct_802267DC::fn_802284F8(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* target = fn_lookup(unk28);
    const RwV3d& theirs = target->unk6C->unk10.unk20;
    Struct_80007C74 dir(theirs.x, theirs.y, theirs.z);
    fn_normalize(dir);
    const RwV3d& mine = fn_owner()->unk6C->unk10.unk20;
    Struct_80007C74 own(mine.x, mine.y, mine.z);
    fn_normalize(own);
    float step = 6.2831855f * dt;
    float angle = fn_8018D2C8(dir.x, dir.z, own.x, own.z);
    if (angle < fabsf(unk38)) {
        unk38 = angle;
    }
    Struct_80031DC8_Matrix m = fn_owner()->unk6C->unk10;
    Struct_80007C74 to = dir;
    bool faced = fn_801B8720(&m, &to, step);
    fn_800FCFA0(&unk38, 0.0f, step);
    fn_cleanUp(&m);
    RwFrameTransform(fn_owner()->unk6C, &m, 0);
    return faced;
}

// 0x80228918
bool Struct_802267DC::fn_80228918(float dt, bool full) {
    // NON-MATCHING: first draft
    Struct_80007C74 p = fn_lookup(unk28)->fn_80226554()->fn_80239548();
    Struct_80007C74 goal = p - fn_objectPos(unk88);
    float step = unk64 * dt;
    Struct_80007C74 pos = fn_owner()->unk6C->unk10.unk30;
    float dist;
    if (full) {
        dist = sqrtf((goal - pos).fn_lengthSq());
    } else {
        float dx = goal.x - pos.x;
        float dz = goal.z - pos.z;
        dist = sqrtf(dx * dx + dz * dz);
    }
    if (dist < unk34) {
        unk34 = dist;
    }
    bool there = false;
    float left = unk34 - step;
    if (left < 0.0f) {
        there = true;
        left = 0.0f;
    }
    unk34 = left;
    Struct_80007C74 away = pos - goal;
    if (!full) {
        away.y = 0.0f;
    }
    Struct_80007C74 dir = fn_unit(away);
    Struct_80007C74 to = goal + dir * left;
    Struct_80007C74 delta = to - pos;
    if (!full) {
        delta.y = 0.0f;
    }
    fn_80228E00(delta);
    return there;
}

// 0x80228E00
// Moves by delta, sliding along the planes it mustn't cross
void Struct_802267DC::fn_80228E00(const Struct_80007C74& delta) {
    // NON-MATCHING: first draft
    bool none = false;
    if (delta.x == 0.0f && delta.y == 0.0f && delta.z == 0.0f) {
        none = true;
    }
    if (!none) {
        Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
        if (unk2C == 7) {
            mover->fn_push(delta);
            return;
        }
        Struct_80007C74 d = delta;
        Struct_80007C74 pos = fn_owner()->unk6C->unk10.unk30;
        for (int i = 0; i < unk98.unk4; i++) {
            const Struct_8000DCDC& plane = unk98.unk0[i];
            float dist = fn_dot(plane.unk0, pos) - plane.unkC;
            int side;
            if (dist > 0.2f) {
                side = 1;
            } else if (dist < -0.2f) {
                side = 2;
            } else {
                side = 0;
            }
            if (side != 1) {
                float into = fn_dot(plane.unk0, d);
                if (into < 0.0f) {
                    d -= plane.unk0 * (into - 0.000001f);
                }
            }
        }
        mover->fn_push(d);
    }
}

// 0x80228F80
// Starts state 5: drops the player in their seat and flies to over it
void Struct_802267DC::fn_80228F80() {
    // NON-MATCHING: first draft
    Struct_802263E0* target = fn_getTarget(unk28);
    Struct_802384A8* part = target != 0 ? target->fn_80226554() : 0;
    Struct_80007C74 pos = fn_owner()->unk6C->unk10.unk30;
    if (part != 0) {
        part->fn_8023944C(&fn_owner()->unk58, 0.0f);
        Struct_80021F3C* t = fn_getTarget(unk28);
        if (t != 0) {
            Struct_80031DC8_Matrix m = t->unk6C->unk10;
            Struct_802263E0* to = fn_lookup(unk28);
            Struct_80007C74 p = to->fn_80226554()->fn_80239548();
            Struct_80007C74 offset = p - fn_objectPos(unk88);
            m.unk30.x += pos.x - offset.x;
            m.unk30.y += pos.y - offset.y;
            m.unk30.z += pos.z - offset.z;
            fn_cleanUp(&m);
            RwFrameTransform(t->unk6C, &m, 0);
        }
    } else {
        Struct_80021F3C* o = fn_getAny(unk28);
        if (o != 0 && o->unk28 != 0) {
            Struct_80007C74 zero(0.0f, 0.0f, 0.0f);
            static_cast<Struct_8003D0B4*>(o->unk28)->fn_vt98(&zero);
        }
    }
    Struct_80007C74 goal = fn_80227BEC();
    Struct_80031DC8_Matrix m = fn_owner()->unk6C->unk10;
    fn_80094840(&m);
    unk3C = pos - goal;
    fn_8019BD48(&m, &unk3C);
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    Struct_80007C74 to;
    to = pos;
    if (fn_getTarget(unk28) != 0) {
        to.y = unk6C;
    } else {
        to.y = 100.0f;
    }
    mover->fn_vt54(1);
    mover->fn_vt84(&to);
    mover->fn_vt8C(unk60);
}

// 0x802294E0
// State 5: waits to be over the player
void Struct_802267DC::fn_802294E0() {
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    if (mover != 0) {
        Struct_80021F3C* target = fn_getTarget(unk28);
        if (target == 0) {
            fn_80229FBC();
        } else if (!mover->fn_vt5C(1)) {
            fn_802274DC(6);
        }
    }
}

// 0x802295AC
// Starts state 6: goes over the player
void Struct_802267DC::fn_802295AC() {
    // NON-MATCHING: first draft
    Struct_802263E0* target = fn_getTarget(unk28);
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    if (mover != 0) {
        if (!unkB4) {
            Struct_80007C74 p = target->fn_80226554()->fn_80239764();
            const RwV3d& mine = fn_owner()->unk6C->unk10.unk30;
            const RwV3d& theirs = target->unk6C->unk10.unk30;
            float dx = theirs.x - mine.x;
            float dz = theirs.z - mine.z;
            float dist = sqrtf(dx * dx + dz * dz);
            unkA8 = Struct_80007C74(p.x, p.y, p.z - dist);
            unkB4 = true;
        }
        Struct_80007C74 to(unkA8.x, unk6C, unkA8.z);
        mover->fn_vt54(1);
        mover->fn_vt68(2);
        mover->fn_vt84(&to);
        mover->fn_vt8C(unk64);
        target->fn_80226554()->fn_80239B5C(false);
    }
}

// 0x80229824
// State 6: turns to face forwards, then goes down
void Struct_802267DC::fn_80229824(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* target = fn_getTarget(unk28);
    if (target != 0) {
        Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
        Struct_80031DC8_Matrix m = fn_owner()->unk6C->unk10;
        Struct_80007C74 forward(0.0f, 0.0f, 1.0f);
        bool faced = fn_801B8720(&m, &forward, 0.5f * (3.1415927f * dt));
        fn_cleanUp(&m);
        RwFrameTransform(fn_owner()->unk6C, &m, 0);
        if (faced && !mover->fn_vt5C(1)) {
            fn_802274DC(7);
        }
    }
}

// 0x802299EC
// Starts state 7
void Struct_802267DC::fn_802299EC() {
    static_cast<Struct_800DC534*>(fn_owner()->unk28)->fn_vtA4(0.0f);
}

// 0x80229A24
// State 7: comes down onto the player
void Struct_802267DC::fn_80229A24(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* target = fn_getTarget(unk28);
    if (target != 0) {
        Struct_802263E0* t = fn_getTarget(unk28);
        if (!unkB4) {
            Struct_80007C74 p = t->fn_80226554()->fn_80239764();
            const RwV3d& theirs = t->unk6C->unk10.unk30;
            const RwV3d& mine = fn_owner()->unk6C->unk10.unk30;
            float dx = theirs.x - mine.x;
            float dz = theirs.z - mine.z;
            float dist = sqrtf(dx * dx + dz * dz);
            unkA8 = Struct_80007C74(p.x, p.y, p.z - dist);
            unkB4 = true;
        }
        bool close = false;
        const RwV3d& pos = fn_owner()->unk6C->unk10.unk30;
        float y = pos.y;
        Struct_80007C74 delta(unkA8.x - pos.x, 3.0f - y, unkA8.z - pos.z);
        float fall = -unk58 * dt;
        if (delta.y < fall) {
            delta.y = fall;
        } else if (sqrtf(delta.x * delta.x + delta.z * delta.z) < 0.01f) {
            close = true;
        }
        fn_80228E00(delta);
        if (y <= 3.0f || close) {
            unk31 = true;
            fn_802274DC(8);
            fn_80227420();
        }
    }
}

// 0x80229E84
// Starts state 8: flies back up
void Struct_802267DC::fn_80229E84() {
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(fn_owner()->unk28);
    Struct_80007C74* at = mover->fn_vt80();
    Struct_80007C74 to(*at);
    to.y = 100.0f;
    mover->fn_vt54(1);
    mover->fn_vt84(&to);
    mover->fn_vt8C(unk54);
    mover->fn_vt94(unk68);
    unk32 = false;
}

// 0x80229F58
// State 8: closes its hands while it leaves
void Struct_802267DC::fn_80229F58(float dt) {
    if (unk8C < 0.5235988f) {
        fn_800FCFA0(&unk8C, 0.5235988f, 3.1415927f * dt);
        fn_80226EE4(unk8C);
    }
    fn_80229FBC();
}

// 0x80229FBC
void Struct_802267DC::fn_80229FBC() {
    Struct_80031DC8* mover = fn_owner()->unk28;
    if (mover == 0 || fn_owner()->unk38 == 0) {
        return;
    }
    bool there = !mover->fn_vt5C(1);
    bool drawn = fn_isDrawn(fn_owner());
    if (fn_getTarget(unk28) == 0) {
        Struct_80021F3C* o = fn_getAny(unk28);
        if (o != 0 && o->unk38 != 0 && fn_isDrawn(o)) {
            drawn = true;
        }
    }
    if (there || !drawn) {
        fn_802274DC(9);
        fn_8022A138();
    }
}

// 0x8022A138
// Queues the object to be freed
void Struct_802267DC::fn_8022A138() {
    Struct_8005DF84* world = fn_owner()->unk50;
    Struct_80026CAC h(fn_owner());
    if (world->unk100.fn_find(h) == -1) {
        world->unk100.fn_80009A94(h);
    }
}

// 0x8022A1FC
void fn_8022A1FC(gmMachine* a_machine) {
}
