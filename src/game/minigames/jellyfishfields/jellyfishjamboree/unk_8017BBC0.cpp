// Jellyfish Jamboree: The net catcher (object type 0x52), whose pole can be extended: the length is
// stepped towards a target, cut short at what the net would hit, and the net's bones are moved out
// along the pole. Also the functions other units work the pole with. The file name and the names in
// it are made up.
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017BBC0.h"
#include "game/menus/unk_80179FA4.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800FCFA0.h"
#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include <math.h>

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* m, const RwV3d* v, int combine);
}

void fn_8017BF58(Struct_80042090* model);

// The smaller one
static inline float fn_min(float a, float b) {
    return a < b ? a : b;
}

// The vector's default constructor, which leaves it unset
inline Struct_80007C74::Struct_80007C74() {}

#pragma explicit_zero_data on
// The pole's length when it's let go, its longest, the net's radius, how fast the pole extends and
// the most of a step it can fall short by
float lbl_804E5AA8 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E5AAC = 2.0f;
float lbl_804E5AB0 = 0.2f;
float lbl_804E5AB4 = 15.0f;
float lbl_804E5AB8 = 1.0f;

// 0x8017BBC0
Struct_8017BBC0::Struct_8017BBC0(const Struct_80026CAC& h) : Struct_800B73C8(h, 0) {
    unk84 = false;
    unk8C = false;
    unk94 = false;
    unk9C = -1;
    unkA0 = -1;
    unkA4 = -1;
    unk98 = false;
    unk99 = false;
    unkA8 = 0.0f;
}

// 0x8017BC38
Struct_8017BBC0::~Struct_8017BBC0() {
}

// 0x8017BCA0
// Makes the catcher's part, and has the model move the net's bones before it's drawn
bool Struct_8017BBC0::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B608C::fn_vt24(world, data);
    unk34 = fn_801873F8(this, reinterpret_cast<Struct_800BEBE8_Data*>(data));
    if (unk38 != 0) {
        unk38->unk28 = reinterpret_cast<void (*)()>(fn_8017BF58);
    }
    return true;
}

// 0x8017BD04
bool Struct_8017BBC0::fn_vt34() {
    return Struct_800B73C8::fn_vt34();
}

// 0x8017BD24
void Struct_8017BBC0::fn_vt0C() {
    Struct_800B73C8::fn_vt0C();
}

// 0x8017BD44
// Finds the net's bones and the pole's length
void Struct_8017BBC0::fn_vt10() {
    Struct_80021F3C::fn_vt10();
    const char* def = "net_pole_head";
    unk9C = fn_80022E30()->fn_8002D820(unk24->fn_800476D4("m_netPoleBone", def));
    def = "net_stretch";
    unkA0 = fn_80022E30()->fn_8002D820(unk24->fn_800476D4("m_netStretchBone", def));
    def = "bob_connect";
    unkA4 = fn_80022E30()->fn_8002D820(unk24->fn_800476D4("m_netCentreBone", def));
    if (unk9C >= 0) {
        Struct_80007C74 p = unk30->fn_8002B0CC(unk9C, true);
        unkA8 = sqrtf(p.y * p.y + p.x * p.x + p.z * p.z);
    }
    fn_8017BFB4(this)->fn_8018756C();
}

// 0x8017BF20
void Struct_8017BBC0::fn_vt28() {
    Struct_80021F3C::fn_vt28();
    fn_8017BFB4(this)->fn_8018782C();
}

// 0x8017BF58
// The model's callback
void fn_8017BF58(Struct_80042090* model) {
    if (model == 0 || model->Struct_80023F8C::unk4 == 0 || model->Struct_80023F8C::unk4->fn_vt44() != 0x52) {
        return;
    }
    static_cast<Struct_8017BBC0*>(model->Struct_80023F8C::unk4)->fn_8017C80C();
}

// 0x8017BFB4
// The net catcher's part
Struct_80187194* fn_8017BFB4(Struct_80021F3C* o) {
    return static_cast<Struct_80187194*>(o->unk34);
}

// 0x8017BFBC
// Stops the pole where it is
void fn_8017BFBC(Struct_80021F3C* o) {
    Struct_8017BBC0* catcher = static_cast<Struct_8017BBC0*>(o);
    if (catcher->unk84 && catcher->unk80 > 0.0f) {
        catcher->unk80 = catcher->fn_8017C9A0();
        catcher->unk84 = true;
    }
}

// The net catcher that o is
static inline Struct_8017BBC0* fn_catcher(Struct_80021F3C* o) {
    return static_cast<Struct_8017BBC0*>(o);
}

// Has the pole go to a length
static inline void fn_setLength(Struct_8017BBC0* catcher, float length) {
    catcher->unk99 = false;
    catcher->unk90 = fn_8017C2D4(catcher);
    catcher->unk94 = true;
    catcher->unk80 = length;
    catcher->unk84 = true;
}

// v's direction as a unit vector (0 for a zero v)
static inline Struct_80007C74 fn_unitOf(Struct_80007C74 v) {
    Struct_80007C74 r;
    r.x = v.x;
    r.y = v.y;
    r.z = v.z;
    float len = sqrtf(r.fn_lengthSq());
    if (len == 0.0f) {
        r.x = r.y = r.z = 0.0f;
    } else {
        r *= 1.0f / len;
    }
    return r;
}

// 0x8017C010
// Reaches for something dist away, if the pole points up and forwards enough
void fn_8017C010(Struct_80021F3C* o, float dist) {
    float length = dist - fn_catcher(o)->unkA8;
    if (length <= 0.0f) {
        return;
    }
    if (fn_catcher(o)->unk9C < 0) {
        return;
    }
    Struct_80007C74 dir = fn_unitOf(fn_catcher(o)->unk30->fn_8002B0CC(fn_catcher(o)->unk9C, true));
    Struct_80007C74 aim(0.0f, 0.2f, 0.8f);
    fn_normalize(aim);
    if (fn_dot(dir, aim) <= 0.7f || aim.y <= 0.0f) {
        fn_catcher(o)->unk84 = false;
        return;
    }
    if (fn_catcher(o)->unk84 && fn_catcher(o)->unk80 < length) {
        return;
    }
    fn_setLength(fn_catcher(o), length);
}

// 0x8017C288
// Lets the pole go back
void fn_8017C288(Struct_80021F3C* o) {
    Struct_8017BBC0* catcher = static_cast<Struct_8017BBC0*>(o);
    catcher->unk99 = false;
    catcher->unk90 = fn_8017C2D4(catcher);
    catcher->unk94 = true;
    catcher->unk80 = lbl_804E5AA8;
    catcher->unk84 = true;
}

// 0x8017C2D4
// How far out the pole is going
float fn_8017C2D4(Struct_80021F3C* o) {
    Struct_8017BBC0* catcher = static_cast<Struct_8017BBC0*>(o);
    return catcher->unk84 ? catcher->unk80 : 0.0f;
}

// 0x8017C2F0
void fn_8017C2F0(Struct_80021F3C* o) {
    static_cast<Struct_8017BBC0*>(o)->unk84 = false;
}

// 0x8017C2FC
// The pole's longest
float fn_8017C2FC(const Struct_80021F3C* o) {
    return fn_scriptFloat(o, "m_maxTelescopicPoleLength", lbl_804E5AAC);
}

// Not in the game (inlined into its callers, so the linker stripped it): the net's radius. Its
// string comes before fn_8017C330's in the pool.
float Struct_8017BBC0::fn_netRadius() const {
    return fn_scriptFloat(this, "m_netRadiusActual", lbl_804E5AB0);
}

// 0x8017C330
// Moves the bones towards the pole's length (cut short at what the net hits), slowing *speed while
// the pole moves
void fn_8017C330(Struct_80021F3C* o, float dt, float* speed) {
    if (fn_catcher(o)->unk84) {
        float step = dt * fn_scriptFloat(fn_catcher(o), "m_telescopicPoleExtensionRate", lbl_804E5AB4);
        if (fn_catcher(o)->unk80 > 0.0f) {
            fn_catcher(o)->fn_8017C4BC(step);
            if (fn_catcher(o)->unk80 >= fn_8017C2FC(fn_catcher(o))) {
                fn_catcher(o)->unk80 = fn_8017C2FC(fn_catcher(o));
                fn_catcher(o)->unk84 = true;
            }
        }
        float diff = fn_catcher(o)->unk80 - fn_catcher(o)->fn_8017C9A0();
        if (diff != 0.0f) {
            float t = fn_min(lbl_804E5AB8, fabsf(diff / step));
            float slow = 1.0f - fabsf(t);
            float length = fn_catcher(o)->fn_8017C9A0();
            if (fn_800FCFA0(&length, fn_catcher(o)->unk80, step)) {
                fn_catcher(o)->unk94 = false;
            } else {
                fn_catcher(o)->unk90 = length;
                fn_catcher(o)->unk94 = true;
            }
            *speed *= slow;
        } else {
            fn_catcher(o)->unk94 = false;
        }
    }
}

// 0x8017C4BC
// Sweeps the net on from the pole's end, and stops the pole where it would hit
void Struct_8017BBC0::fn_8017C4BC(float step) {
    float length = fn_8017C9A0();
    if (unk30->Struct_8001BF64::unk4 != 0 && unk9C >= 0) {
        float moveY;
        float posX = unk6C->unk10.pos.x;
        float posY = unk6C->unk10.pos.y;
        float posZ = unk6C->unk10.pos.z;
        RwMatrixTag* m = reinterpret_cast<RwMatrixTag*>(&fn_8032C22C(unk30->Struct_8001BF64::unk4)[unk9C]);
        RwV3d along = m->at;
        const Struct_80007C74 net = unk30->fn_8002B0CC(unk9C, false);
        float netX;
        float netZ;
        moveY = along.y * step;
        float moveX = along.x * step;
        float moveZ = along.z * step;
        float dist = 0.0f;
        netX = net.x;
        netZ = net.z;
        float y = 2.0f * fn_netRadius() + posY;
        if (length == 0.0f) {
            moveX += netX - posX;
            moveZ += netZ - posZ;
            netX = posX;
            netZ = posZ;
        }
        Struct_80009DAC* body = 0;
        if (unk2C != 0) {
            body = unk2C->unk14;
        }
        unsigned int mask = 0;
        if (body != 0) {
            mask = body->unk5C;
            body->unk5C = 0;
        }
        if (fn_8017C6F0(&Struct_80007C74(netX, y, netZ), &Struct_80007C74(moveX, moveY, moveZ), &dist)) {
            unk80 = dist * step + length;
            unk84 = true;
        }
        if (body != 0) {
            body->unk5C = mask;
        }
    }
}

// 0x8017C6F0
// Whether the net, swept along move (kept level), hits something, and how far along
bool Struct_8017BBC0::fn_8017C6F0(const Struct_80007C74* start, const Struct_80007C74* move,
                                  float* dist) {
    Struct_8001ED98* world = unk50->unk58;
    if (world == 0) {
        return false;
    }
    Struct_8004729C* script = unk24;
    // The original writes to move although it's handed over as const
    const_cast<Struct_80007C74*>(move)->y = 0.0f;
    if (world->fn_80014B50(script->fn_8004766C("m_netRadiusActual", lbl_804E5AB0), start, 7, 0)) {
        *dist = 0.0f;
        return true;
    }
    unsigned int self = (unsigned int)unk60[0];
    float radius = fn_netRadius();
    Struct_80007C74 end(start->x + move->x, start->y + move->y, start->z + move->z);
    Struct_8000A870 hit;
    if (world->fn_80015144(radius, start, &end, &hit, 7, self)) {
        *dist = hit.unk18;
        return true;
    }
    return false;
}

// The clump's bones
static inline RpHAnimHierarchy* fn_hierarchy(const Struct_8001DA18* c) {
    return c->Struct_8001BF64::unk4;
}

// 0x8017C80C
void Struct_8017BBC0::fn_8017C80C() {
    if (unk98) {
        return;
    }
    unk98 = true;
    unk8C = false;
    if (unk84 && unk30 != 0 && unk9C >= 0) {
        RpHAnimHierarchy* h = fn_hierarchy(unk30);
        if (h != 0) {
            RwMatrixTag* m = reinterpret_cast<RwMatrixTag*>(&fn_8032C22C(h)[unk9C]);
            RwV3d v = m->at;
            float length = unk80;
            if (unk94) {
                length = unk90;
            } else {
                unk99 = true;
            }
            v.x *= length;
            v.y *= length;
            v.z *= length;
            unk88 = length;
            unk8C = true;
            RwMatrixTranslate(m, &v, 2);
            RwMatrixOptimize(m, 0);
            if (unkA0 >= 0) {
                m = reinterpret_cast<RwMatrixTag*>(&fn_8032C22C(h)[unkA0]);
                RwMatrixTranslate(m, &v, 2);
                RwMatrixOptimize(m, 0);
            }
            if (unkA4 >= 0) {
                m = reinterpret_cast<RwMatrixTag*>(&fn_8032C22C(h)[unkA4]);
                RwMatrixTranslate(m, &v, 2);
                RwMatrixOptimize(m, 0);
            }
        }
    }
}

// 0x8017C9A0
float Struct_8017BBC0::fn_8017C9A0() {
    return unk8C ? unk88 : 0.0f;
}
