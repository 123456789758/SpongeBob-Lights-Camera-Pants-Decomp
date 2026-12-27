// Breakin' Out: The computer player: it collects inmates and takes them to the springpads, dodges
// the watch lights, keeps away from the other players and dashes at them, with its skill setting
// how often it gets things right. The file name and the names in it are made up.

#include "game/system/unk_800CB2A0.h"
#include "game/minigames/jail/breakinout/unk_8021F854.h"
#include "game/minigames/downtown/ropeburn/unk_8018D284.h"
#include "game/util/unk_8019B028.h"
#include "game/util/unk_8019C608.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801AB774.h"
#include "game/minigames/jail/breakinout/unk_80225A94.h"
#include "game/minigames/jail/breakinout/unk_80225C48.h"
#include "game/minigames/jail/breakinout/unk_802263E0.h"
#include "game/minigames/jail/breakinout/unk_80226574.h"
#include "game/minigames/jail/breakinout/unk_8022FDDC.h"
#include "game/minigames/jail/breakinout/unk_802384A8.h"
#include "game/minigames/jail/breakinout/unk_8024256C.h"
#include "game/players/unk_800BE874.h"

#include "engine/math/unk_80007C74.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_8009D3A8.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "engine/physics/unk_800122D4.h"

// 0x802253C8, 0x802254D0, 0x802255D8
// The object with the best score that passes the filter (other files have copies of their own)
template <class K>
Struct_80026CAC fn_802253C8(const Struct_80009A94<Struct_80026CAC>& list, K key,
                            float (*score)(const Struct_80026CAC*, K),
                            bool (*better)(const float*, const float*),
                            bool (*filter)(const Struct_80026CAC*, void*), void* arg,
                            float* best) {
    Struct_80026CAC found;
    float foundScore;
    for (unsigned int i = 0; i < list.unk4; i++) {
        Struct_80026CAC h = list[i];
        if (filter == 0 || filter(&h, arg)) {
            float s = score(&h, key);
            if (found.unk0 == 0 || better(&s, &foundScore)) {
                found = h;
                foundScore = s;
            }
        }
    }
    if (found.unk0 != 0 && best != 0) {
        *best = foundScore;
    }
    return found;
}

float fn_80224150(const Struct_80026CAC* h, Struct_8021F870* ai);
float fn_80224458(const Struct_80026CAC* h, Struct_8021F870* ai);
float fn_802246C8(const Struct_80026CAC* h, Struct_8021F870* ai);
bool fn_80224A5C(const Struct_80026CAC* h, void* arg);
bool fn_80224AD4(const Struct_80026CAC* h, void* arg);
Struct_80026CAC fn_80225330(const Struct_80009A94<Struct_80026CAC>& list,
                            const Struct_80007C74* pos,
                            bool (*filter)(const Struct_80026CAC*, void*), void* arg);
Struct_80026CAC fn_8022537C(const Struct_80009A94<Struct_80026CAC>& list, Struct_80007C74* pos,
                            bool (*filter)(const Struct_80026CAC*, void*), void* arg);

// The object handle is for, looked up by a copy of it (0 if that's been freed)
static inline Struct_80021F3C* fn_derefObject(const Struct_80026CAC& handle) {
    Struct_80026CAC h(handle);
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return o;
    }
    return 0;
}

// The player handle is for (0 if it's gone)
static inline Struct_802263E0* fn_player(const Struct_80026CAC& handle) {
    Struct_80026CAC h(handle);
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return static_cast<Struct_802263E0*>(o);
    }
    return 0;
}

// The same, looked up by handle itself
static inline Struct_80021F3C* fn_object(const Struct_80026CAC& handle) {
    Struct_80021F3C* o = fn_getObject(handle);
    if (o != 0) {
        return o;
    }
    return 0;
}

static inline float fn_flatDistanceSq(const Struct_80007C74& a, const Struct_80007C74& b) {
    float dx = a.x - b.x;
    float dz = a.z - b.z;
    return dx * dx + dz * dz;
}

// The springpads' manager
static inline Struct_802350B4* fn_docks(const Struct_8021F870* ai) {
    return ai->fn_8021FDF8()->fn_802403B4()->fn_80225E2C();
}

// Whether its player is near a dock
static inline bool fn_nearDock(const Struct_8021F870* ai) {
    return ai->fn_8021FDF8()->unk424;
}

// Sets out to the unit vector along d
static inline void fn_direction(Struct_80007C74& out, const Struct_80007C74& d) {
    out = d;
    fn_normalize(out);
}

static inline void fn_turn(Struct_80007C74& v, float angle) {
    Struct_80007C74 turned;
    fn_8018D430(&turned, &v, angle);
    v = turned;
}

// The manager that keeps the watch lights
static inline Struct_80225C48* fn_lights(const Struct_8021F870* ai) {
    return fn_docks(ai)->fn_80236630();
}

// The object's collision body
static inline Struct_80009DAC* fn_body(Struct_80021F3C* o) {
    return o->unk2C->unk14;
}

// The position of an object's frame
static inline Struct_80007C74& fn_position(Struct_80021F3C* o) {
    return reinterpret_cast<Struct_80007C74&>(o->unk6C->unk10.pos);
}

// How many inmates a player's carrying (with the ones on their way in)
static inline unsigned int fn_carried(const Struct_802384A8* part) {
    return part->unk454.unk4 + part->unk464.unk4;
}

// Which side of the plane p is on: 1 in front, 2 behind, 0 on it
static inline int fn_side(const Struct_8000DCDC& plane, const Struct_80007C74& p) {
    float d = plane.fn_distance(p);
    if (d > 1e-6f) {
        return 1;
    }
    if (d < -1e-6f) {
        return 2;
    }
    return 0;
}

// The distance between two points along the ground
static inline float fn_flatDistance(const Struct_80007C74& a, const Struct_80007C74& b) {
    float dz = a.z - b.z;
    float dx = a.x - b.x;
    return sqrtf(dx * dx + dz * dz);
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

// Sets out to a - b
static inline void fn_setDifference(Struct_80007C74& out, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(out, a.x - b.x, a.y - b.y, a.z - b.z);
}

// Sets out to the way from an object to a point
static inline void fn_setWayFrom(Struct_80007C74& out, Struct_80021F3C* o, const Struct_80007C74& at) {
    fn_setDifference(out, at, fn_position(o));
}

// Sets out to the point that's a way on from another
static inline void fn_setMoved(Struct_80007C74& out, const Struct_80007C74& from, const Struct_80007C74& way) {
    fn_setSum(out, from, way);
}

// How long a vector is on the ground
static inline float fn_flatLength(const Struct_80007C74& v) {
    return sqrtf(v.x * v.x + v.z * v.z);
}

float lbl_804E5F38 = 3.0f;
#pragma explicit_zero_data on
float lbl_804E5F3C = 0.0f;
#pragma explicit_zero_data reset
float lbl_804E5F40 = 1.0f;

// 0x8021F854
// Ready to act at once
Struct_8021F854::Struct_8021F854() {
    unk0 = -100.0f;
    unk4 = -1;
    unk8 = true;
}

// A vector starts out unset
inline Struct_80007C74::Struct_80007C74() {}

// 0x8021F870
// Starts with every timer long past
Struct_8021F870::Struct_8021F870() {
    unk1C = -100.0f;
    unk78 = 0;
    unk70 = false;
    unk58 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk18 = 0.0f;
    unk20 = -100.0f;
    unk2C = -100.0f;
    unk30 = -100.0f;
    unk28 = 0.0f;
    unk4 = 0;
    unk8 = 0;
    unk24 = 0.0f;
    unkC = -100.0f;
    unk10 = -100.0f;
    unk14 = 3.4028235e38f;
    unk64.unk0 = 0;
    unk4C = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk34 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk40 = Struct_80007C74(0.0f, 0.0f, 0.0f);
}

// 0x8021F964
// Frees its list
Struct_8021F870::~Struct_8021F870() {
}

// 0x8021F9D4
// Sets up the list of its opponents
void Struct_8021F870::fn_8021F9D4() {
    fn_80224B4C();
    const Struct_80009A94<Struct_80026CAC>& players =
        static_cast<Struct_800CB2A0*>(lbl_804E67C8)->fn_players();
    unkBC.fn_resize(players.unk4);
    memcpy(unkBC.unk0, players.unk0, unkBC.unk4 * sizeof(Struct_80026CAC));
    unkBC.fn_remove(fn_8021FDA4()->unk58);
}

// 0x8021FAE0
// Steps it on by dt
void Struct_8021F870::fn_8021FAE0(float dt) {
    unk18 += dt;
    unk74 = 0;
    if (unk18 < unk1C) {
        unk40 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    } else {
        if (fn_8021FDF8()->fn_8023A3C0()) {
            unk70 = true;
            if (unk6C.unk0 != 0) {
                Struct_80021F3C* o = fn_getObject(unk6C);
                unk34 = fn_position(o) - fn_position(fn_8021FDA4());
                fn_normalize(unk34);
                unk34 *= 3.0f;
            }
            unk2C = unk18;
        } else {
            if (unk70) {
                unk6C.unk0 = 0;
            }
            unk70 = false;
            fn_80220548(dt);
        }
        fn_8019BE64(&unk40, &unk34, 5.0f * dt);
    }
}

// 0x8021FDA4
// Its player's object
Struct_80021F3C* Struct_8021F870::fn_8021FDA4() const {
    return fn_derefObject(unkB8);
}

// 0x8021FDF8
// Its player's mode part
Struct_802384A8* Struct_8021F870::fn_8021FDF8() const {
    return static_cast<Struct_802384A8*>(fn_derefObject(unkB8)->unk34);
}

// 0x8021FE50
// How fast it moves (0.8 to 1 of full speed, by its skill)
float Struct_8021F870::fn_8021FE50() {
    float speed = fn_lerp(0.8f, 1.0f, fn_80224E18());
    return sqrtf(unk34.fn_lengthSq()) > 0.0f ? speed : 0.0f;
}

// 0x8021FF94
// Which way it moves (zero if it doesn't)
const Struct_80007C74* Struct_8021F870::fn_8021FF94() {
    if (unk40.fn_lengthSq() < 0.01f) {
        return &lbl_804C0F60;
    }
    return &unk40;
}

// 0x8021FFD4
// Tells all the computer players that a round has started
void Struct_8021F870::fn_8021FFD4() {
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    for (int i = 0; i < world->fn_players().fn_count(); i++) {
        Struct_802263E0* o = fn_player(world->fn_players()[i]);
        if (o != 0 && o->fn_80226554() != 0 && o->fn_80226554()->unk8B0 != 0) {
            o->fn_80226554()->unk8B0->fn_8022017C();
        }
    }
}

// 0x802200A8
// Tells all the computer players that a round has ended
void Struct_8021F870::fn_802200A8() {
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    for (int i = 0; i < world->fn_players().fn_count(); i++) {
        Struct_802263E0* o = fn_player(world->fn_players()[i]);
        if (o != 0 && o->fn_80226554() != 0 && o->fn_80226554()->unk8B0 != 0) {
            o->fn_80226554()->unk8B0->fn_80220188();
        }
    }
}

// 0x8022017C
// A round has started
void Struct_8021F870::fn_8022017C() {
    unkC = -100.0f;
}

// 0x80220188
// A round has ended
void Struct_8021F870::fn_80220188() {
    if (unk4 == 1) {
        unk10 = -100.0f;
    }
}

// 0x802201A0
// Its player has collected an inmate: waits a little, then thinks again
void Struct_8021F870::fn_802201A0() {
    if (unk4 == 1) {
        unk10 = -100.0f;
    }
    fn_80224CD0(1.25f);
}

// 0x802201D8
// Waits a while, then picks where to go again
void Struct_8021F870::fn_802201D8() {
    fn_80224CD0(2.0f);
    unk10 = -100.0f;
}

// 0x80220210
// Whether it may walk
bool Struct_8021F870::fn_80220210() const {
    if (fn_8021FDF8()->fn_8023A3C0() || fn_8021FDF8()->unk39C == 2) {
        return false;
    }
    return !fn_80220304();
}

// 0x80220304
// Whether it has given way in the last second
bool Struct_8021F870::fn_80220304() const {
    return fn_8022052C() < 1.0f;
}

// 0x80220334
// When two computer players are on top of each other, holds back the one that gave way longest ago
void Struct_8021F870::fn_80220334() {
    if (fn_8022052C() < 1.0f) {
        fn_80224CD0(1.0f);
        return;
    }
    Struct_802384A8* part = static_cast<Struct_802263E0*>(fn_8021FDA4())->fn_80226554();
    float r = part->unk310.unk10 + part->unk310.unk14;
    Struct_80007C74 pos;
    pos = *fn_80221A60();
    float r2 = r * r;
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    for (int i = 0; i < world->fn_players().fn_count(); i++) {
        Struct_802263E0* o = fn_player(world->fn_players()[i]);
        if (o != 0 && o->fn_80226554() != 0 && o->fn_80226554()->unk8B0 != 0) {
            Struct_8021F870* other = o->fn_80226554()->unk8B0;
            if (other != this && !(other->fn_8022052C() < 1.0f) &&
                fn_8019B578(&other->unkB8, &pos) < r2) {
                if (fn_8022052C() > other->fn_8022052C()) {
                    fn_8022053C(other);
                } else {
                    other->fn_8022053C(this);
                }
            }
        }
    }
}

// 0x8022052C
// The time since it last gave way
float Struct_8021F870::fn_8022052C() const {
    return unk18 - unk20;
}

// 0x8022053C
// Gives way to other
void Struct_8021F870::fn_8022053C(Struct_8021F870* other) {
    unk20 = unk18;
}

// 0x80220548
// Picks what to do, and does it
void Struct_8021F870::fn_80220548(float dt) {
    fn_802206C0();
    fn_80222220(dt);
    if (!fn_isZero(unk4C)) {
        unk34 = unk4C;
    } else {
        switch (unk4) {
        case 2:
            fn_80220754(dt);
            break;
        case 1:
            fn_80220C14(dt);
            break;
        }
    }
    unk24 += dt;
    if (!(unk74 & 4) && fn_8021FDF8()->unk39C == 2) {
        unk28 += dt;
        if (unk28 < 0.1f) {
            unk74 |= 4;
        }
    } else {
        unk28 = 0.0f;
    }
}

// 0x802206C0
// Starts off going for inmates, or for the springpads if it carries some
void Struct_8021F870::fn_802206C0() {
    if (unk4 == 0) {
        Struct_802384A8* part = fn_8021FDF8();
        if (part->unk454.unk4 + part->unk464.unk4 != 0) {
            fn_80224BE8(2);
        } else {
            fn_80224B4C();
        }
    }
}

// 0x80220754
// Takes its inmates to a springpad
void Struct_8021F870::fn_80220754(float dt) {
    if (fn_carried(fn_8021FDF8()) == 0) {
        fn_80224B4C();
        return;
    }
    float best;
    Struct_80026CAC next;
    Struct_80026CAC target = unk64;
    Struct_80021F3C* t = fn_object(target);
    bool drop = false;
    if (unk10 - unk18 > 0.0f) {
        if (t != 0 && static_cast<Struct_80226574*>(t)->fn_802267B4()->unk28 == 0) {
            drop = true;
        } else {
            return;
        }
    }
    if (!fn_80224EAC(dt, 0.33f + 0.5f, 0.33f + 0.5f, 0.2f, 1)) {
        drop = true;
    }
    if (!drop) {
        unk10 = 0.33f + unk18 + fn_randRange(0.0f, 0.05f);
    }
    if (t != 0) {
        if (static_cast<Struct_80226574*>(t)->fn_802267B4()->fn_80243AE0()) {
            if (fn_8021FDF8()->fn_8023CDF4(t)) {
                unk34 = Struct_80007C74(0.0f, 0.0f, 0.0f);
                fn_802215E4();
                return;
            }
        }
        fn_80221224(t);
    }
    if (!drop) {
        if (fn_carried(fn_8021FDF8()) < unk78) {
            if (fn_8021FDF8()->unk444.unk4 != 0 && fn_80224070() < 0.35f) {
                best = 0.0f;
                fn_80223E74(&best);
                if (best < 200.0f && fn_80224B4C()) {
                    return;
                }
            }
        }
        if (fn_80224D84()) {
            Struct_80225C48* manager = fn_8021FDF8()->fn_802403B4();
            unsigned int n = manager->unk80.unk4;
            next = manager->unk80.unk0[rand() % n];
        } else {
            Struct_80225C48* manager = fn_8021FDF8()->fn_802403B4();
            next = fn_802253C8<Struct_8021F870*>(manager->unk80, this, fn_80224458, fn_801B2214, 0, 0,
                                                 0);
        }
        Struct_80021F3C* o = fn_derefObject(next);
        unk64 = next;
        fn_80221224(o);
    }
}

// 0x80220C14
// Goes to collect an inmate
void Struct_8021F870::fn_80220C14(float dt) {
    if (fn_8021FDF8()->unk444.unk4 == 0) {
        fn_80224BE8(2);
        return;
    }
    if (fn_carried(fn_8021FDF8()) >= unk78) {
        fn_80224BE8(2);
        return;
    }
    if (fn_80224DAC() && fn_8021FDF8()->unk454.unk4 != 0 && fn_80224070() > 0.55f) {
        fn_80224BE8(2);
        return;
    }
    if (unk68.unk0 != 0) {
        Struct_80021F3C* t = fn_getObject(unk68);
        if (fn_802210C8(t)) {
            unk34 = Struct_80007C74(0.0f, 0.0f, 0.0f);
            if (fn_8021FDF8()->fn_80239B54() &&
                fn_docks(this)->fn_80235C6C(t) &&
                fn_80224DD4(0.2f, true)) {
                fn_802215D4();
            }
        }
    }
    if (!(unk10 - unk18 > 0.0f) && fn_80224EAC(dt, 0.33f + 0.5f, 0.33f + 0.5f, 0.2f, 2)) {
        unk10 = 0.33f + unk18 + fn_randRange(0.0f, 0.05f);
        Struct_80026CAC h = fn_80223E74(0);
        Struct_80021F3C* t = fn_getObject(h);
        unk68 = h;
        if (fn_802210C8(t)) {
            unk34 = Struct_80007C74(0.0f, 0.0f, 0.0f);
        } else {
            fn_80221324(fn_position(t));
        }
        if (!fn_docks(this)->fn_80235C6C(t) &&
            fn_8021FDF8()->unk454.unk4 != 0) {
            fn_80224BE8(2);
        }
    }
}

// 0x802210C8
// Whether the dock its player is near is the one o is at
bool Struct_8021F870::fn_802210C8(Struct_80021F3C* o) {
    if (fn_nearDock(this)) {
        float r = fn_docks(this)->fn_80236638();
        return fn_flatDistanceSq(fn_position(o), fn_8021FDF8()->unk410.unk0) < r;
    }
    return false;
}

// 0x80221224
// Heads for a springpad
void Struct_8021F870::fn_80221224(Struct_80021F3C* o) {
    if (static_cast<Struct_80226574*>(o)->fn_802267B4()->unk28 == 0) {
        fn_80221324(fn_position(o));
    } else {
        Struct_802350B4* manager = fn_docks(this);
        Struct_80007C74 p = manager->fn_802357DC(&fn_position(o));
        p.x -= 1.3f * fn_80223E04();
        fn_80221324(p);
    }
}

// 0x80221324
// Heads for a point, dashing at what's in the way if it may
void Struct_8021F870::fn_80221324(const Struct_80007C74& target) {
    Struct_80009A94<Struct_80009DAC*> ignore;
    fn_8019C94C(&ignore, fn_8021FDA4()->unk58);
    Struct_800146B8* world = lbl_804E67C8->unk58;
    Struct_80009DAC* c = fn_body(fn_8021FDA4());
    Struct_8000A870 hit;
    if (fn_80221920() && fn_80224DAC() &&
        world->fn_80015AE0(c->fn_center(), &target, c->fn_extent(), &hit, &ignore)) {
        float dz = hit.unk24->unk30.z - target.z;
        float dx = hit.unk24->unk30.x - target.x;
        if (sqrtf(dx * dx + dz * dz) < 1.5f) {
            fn_802215F4(hit.unk24->unkC->Struct_80023F8C::unk4);
        }
    }
    unk34 = target - *c->fn_center();
    unk34.y = 0.0f;
}

// 0x802215D4
// Holds the button that collects an inmate
void Struct_8021F870::fn_802215D4() {
    unk74 |= 1;
}

// 0x802215E4
// Holds the button that lets the inmates go
void Struct_8021F870::fn_802215E4() {
    unk74 |= 2;
}

// 0x802215F4
// Winds up a dash at o (or towards the first of the two objects the manager names)
void Struct_8021F870::fn_802215F4(Struct_80021F3C* o) {
    Struct_80007C74 target;
    if (o != 0) {
        target = fn_position(o);
        unk6C = o->unk58;
    } else {
        target = Struct_80007C74(fn_docks(this)->fn_80235F74());
        unk6C.unk0 = 0;
    }
    unk4C = target - *fn_80221A60();
    fn_normalize(unk4C);
    unk4C *= 3.0f;
    if (fn_8021FDF8()->fn_8023C89C() > fn_randRange(0.7f, 1.0f)) {
        unk74 = 0;
    } else {
        unk74 |= 4;
    }
}

// 0x80221920
// Whether it's been long enough since it last dashed, and its player can
bool Struct_8021F870::fn_80221920() const {
    if (unk18 - unk2C < 2.0f) {
        return false;
    }
    if (fn_8021FDF8()->unk39C == 2) {
        return true;
    }
    if (fn_8021FDF8()->unk39C == 1) {
        return !fn_8021FDF8()->fn_8023A3C0();
    }
    return false;
}

// 0x80221A60
// Where its player is
const Struct_80007C74* Struct_8021F870::fn_80221A60() const {
    return &fn_position(fn_8021FDA4());
}

// 0x80221ABC
// Puts off its next thought and restarts the clock that picks which way it dodges. The argument is
// ignored.
void Struct_8021F870::fn_80221ABC(bool) {
    fn_80224CD0(0.75f);
    unk30 = unk18;
}

// 0x80221AF4
// Deals with the watch lights its player is in: sidesteps, runs to another player or dashes away
void Struct_8021F870::fn_80221AF4(float dt) {
    if (!fn_80224EAC(dt, 1.2f, 3.4028235e38f, 0.0f, 3)) {
        if (unk8 == 1) {
            unk8 = 0;
            unk4C = Struct_80007C74(0.0f, 0.0f, 0.0f);
        }
        return;
    }
    float best;
    Struct_80026CAC h;
    Struct_802384A8* part = fn_8021FDF8();
    Struct_80026CAC first = part->unk42C.unk0[0];
    Struct_80021F3C* target = fn_object(first);
    if (!fn_80224EAC(dt, 0.5f, 3.4028235e38f, 0.0f, 4)) {
        bool flip = false;
        if ((float)fmod(unk18 - unk30, 3.0) > 1.5f) {
            flip = true;
        }
        fn_802226E8(target, flip);
        return;
    }
    fn_direction(unk58, fn_position(target) - fn_position(fn_8021FDA4()));
    best = 3.4028235e38f;
    h = fn_802253C8<Struct_8021F870*>(unkBC, this, fn_80224150, fn_801B2214, 0, 0, &best);
    bool weak = false;
    Struct_8023009C* light = static_cast<Struct_80225A94*>(target)->fn_80225C28();
    if (light->unk80 / light->unkBC.unk40 <= 1.05f) {
        weak = true;
    }
    float r = 3.5f + fn_80223E04();
    if (fn_80221920() && (weak || h.unk0 == 0 || best > r * r)) {
        fn_802215F4(0);
    } else {
        Struct_80021F3C* o = fn_getObject(h);
        fn_direction(unk4C, fn_position(o) - fn_position(fn_8021FDA4()));
        unk4C *= 3.0f;
    }
}

// 0x80222220
// Dodges the watch lights and keeps away from the players
void Struct_8021F870::fn_80222220(float dt) {
    if (fn_8021FDF8()->unk42C.unk4 != 0) {
        fn_80221AF4(dt);
        return;
    }
    if (!fn_80224EAC(dt, 0.5f, 3.4028235e38f, 0.2f, 0)) {
        unk8 = 0;
        unk4C = Struct_80007C74(0.0f, 0.0f, 0.0f);
        return;
    }
    bool retreat = true;
    const Struct_80009A94<Struct_80026CAC>& list = fn_lights(this)->unk70;
    Struct_80026CAC h = fn_8022537C(list, &fn_position(fn_8021FDA4()), 0, 0);
    Struct_80021F3C* t = fn_derefObject(h);
    if (unkC - unk18 > 0.0f) {
        float d = fn_flatDistance(fn_position(t), fn_position(fn_8021FDA4()));
        if (d < unk14 - 0.05f) {
            unk14 = d;
            retreat = false;
        } else {
            return;
        }
    }
    unkC = 0.33f + unk18 + fn_randRange(0.0f, 0.05f);
    unk14 = 3.4028235e38f;
    unk8 = 0;
    unk4C = Struct_80007C74(0.0f, 0.0f, 0.0f);
    fn_802226E8(t, false);
    if (!fn_80224DAC()) {
        return;
    }
    if (unk8 == 0) {
        if (fn_8021FDF8()->unk454.unk4 != 0 || fn_8021FDF8()->fn_80239B40()) {
            fn_80222DA0();
        }
    }
    if (unk8 == 0 && (retreat || unk6C.unk0 != 0)) {
        fn_802234B4(&unk6C);
    }
}

// Where its player is
static inline Struct_80007C74& fn_myPosition(const Struct_8021F870* ai) {
    return fn_position(ai->fn_8021FDA4());
}

// How fast a light is moving
static inline float fn_speedOf(const Struct_80021F3C* light) {
    return fn_length(static_cast<const Struct_80225A94*>(light)->fn_80225C28()->unk44);
}

// Makes v the given length
static inline void fn_setLength(Struct_80007C74& v, float length) {
    fn_normalize(v);
    v *= length;
}

// 0x802226E8
// Sidesteps a watch light that's going to reach it (flip goes the other way); whether it has to
bool Struct_8021F870::fn_802226E8(const Struct_80021F3C* light, bool flip) {
    Struct_80007C74 me(fn_myPosition(this));
    float r = static_cast<const Struct_80225A94*>(light)->fn_80225C28()->fn_802301EC();
    if (static_cast<const Struct_80225A94*>(light)->fn_80225C28()->unk44.fn_lengthSq() > 0.05f) {
        r += fn_80223E04();
    }
    float radius = lbl_804E5F38 < r ? lbl_804E5F38 : r;
    Struct_80007C74 from(light->unk6C->unk10.pos);
    const Struct_80007C74& step = static_cast<const Struct_80225A94*>(light)->fn_80225C28()->unk44 * 0.35f;
    Struct_80007C74 to = from + step * 1.5f;
    float r2 = fn_802301E4(fn_8021FDA4()->unk2C->unk14);
    Struct_80007C74 v = fn_8022511C(
        0.35f, fn_8021FDA4(), static_cast<Struct_800331EC*>(fn_8021FDA4()->unk28));
    from.y = me.y;
    to.y = me.y;
    v.y = me.y;
    if (fn_800126A8(reinterpret_cast<const Struct_800059D4*>(&light->unk6C->unk10.pos),
                    reinterpret_cast<const Struct_800059D4*>(&to),
                    reinterpret_cast<const Struct_800059D4*>(&me),
                    reinterpret_cast<const Struct_800059D4*>(&v), radius, r2)) {
        unk8 = 1;
        if (fn_speedOf(light) > 1.0f &&
            fn_dot(static_cast<const Struct_80225A94*>(light)->fn_80225C28()->unk44, me - from) > 0.0f) {
            float angle = 1.5707964f;
            unk4C = to - from;
            if (flip) {
                angle = -angle;
            }
            if (fn_8018D2C8(unk4C.x, unk4C.z, me.x - from.x, me.z - from.z) < 0.0f) {
                fn_turn(unk4C, angle);
            } else {
                fn_turn(unk4C, -angle);
            }
        } else {
            unk4C = me - from;
        }
        fn_setLength(unk4C, 3.0f);
        fn_80223864();
        return true;
    }
    return false;
}

// 0x80222DA0
// Moves away from a player in its way, to the side
void Struct_8021F870::fn_80222DA0() {
    Struct_80007C74 me(fn_position(fn_derefObject(unkB8)));
    Struct_80026CAC h = fn_80225330(unkBC, &me, fn_80224A5C, this);
    if (h.unk0 != 0) {
        Struct_80021F3C* o = fn_getObject(h);
        Struct_80007C74 d;
        fn_setWayFrom(d, o, me);
        float flat = fn_flatLength(d);
        if (flat < fn_lerp(2.0f, 4.0f, fn_8021FDF8()->fn_8023C89C())) {
            fn_normalize(d);
            Struct_80007C74 p;
            fn_setMoved(p, me, d);
            Struct_80007C74 at(o->unk6C->unk10.at);
            fn_normalize(at);
            Struct_8000DCDC plane(Struct_80007C74(-at.z, 0.0f, at.x), fn_position(o));
            if (plane.fn_distance(p) < 2.0f * fn_80223E04()) {
                if (fn_side(plane, p) == 1) {
                    d += plane.unk0;
                } else {
                    d -= plane.unk0;
                }
                fn_normalize(d);
            }
            unk4C = d;
            unk8 = 2;
            fn_80223864();
        }
    }
}

// 0x802234B4
// Dashes at what it last dashed at, or at a player carrying inmates that's near
void Struct_8021F870::fn_802234B4(const Struct_80026CAC* h) {
    if (fn_80221920()) {
        if (h->unk0 != 0 && h->unk0 == unk6C.unk0) {
            fn_802215F4(fn_getObject(*h));
        } else {
            Struct_80026CAC n = fn_80225330(unkBC, &fn_position(fn_8021FDA4()), fn_80224AD4, this);
            if (n.unk0 != 0) {
                Struct_80021F3C* o = fn_getObject(n);
                if (fn_flatDistance(fn_position(o), fn_position(fn_8021FDA4())) < 2.0f) {
                    fn_802215F4(o);
                }
            }
        }
    }
}

// 0x80223864
// Turns its dodge so that it doesn't walk out of the manager
void Struct_8021F870::fn_80223864() {
    if (!fn_isZero(unk4C)) {
        Struct_80007C74 me(fn_position(fn_8021FDA4()));
        Struct_80007C74 old = unk4C;
        float k = 1.0f + fn_80223E04();
        Struct_80007C74 to = me + unk4C * k;
        Struct_802350B4* manager = fn_docks(this);
        if (to.x < manager->unkE0 + 1.2f) {
            unk4C.x = 0.0f;
        } else if (to.x > manager->unkE4 - 1.2f) {
            unk4C.x = 0.0f;
        }
        if (!fn_isZero(unk4C)) {
            fn_normalize(unk4C);
            to = me + unk4C * k;
        }
        if (to.z < manager->unkE8 + 1.2f) {
            unk4C.z = 0.0f;
        } else if (to.z > manager->unkEC - 1.2f) {
            unk4C.z = 0.0f;
        }
        if (unk4C.fn_lengthSq() < 0.01f) {
            if (fabsf(old.x) < fabsf(old.z)) {
                if (me.x < 0.5f * (manager->unkE0 + manager->unkE4)) {
                    unk4C.x = 1.0f;
                } else {
                    unk4C.x = -1.0f;
                }
            } else {
                if (me.z < 0.5f * (manager->unkEC + manager->unkE8)) {
                    unk4C.z = 1.0f;
                } else {
                    unk4C.z = -1.0f;
                }
            }
        }
        fn_normalize(unk4C);
        unk4C *= 3.0f;
    }
}

// 0x80223E04
// The radius of its player
float Struct_8021F870::fn_80223E04() {
    return fn_8019B5FC(fn_8021FDA4()->unk2C->unk14);
}

// 0x80223E74
// The inmate to go for
Struct_80026CAC Struct_8021F870::fn_80223E74(float* best) {
    if (fn_80224D84()) {
        if (fn_8021FDF8()->fn_80239B54()) {
            return fn_8021FDF8()->unk474.unk10;
        }
        Struct_80225C48* manager = fn_8021FDF8()->fn_802403B4();
        unsigned int n = manager->unkA0.unk4;
        return manager->unkA0.unk0[rand() % n];
    }
    Struct_80225C48* manager = fn_8021FDF8()->fn_802403B4();
    return fn_802253C8<Struct_8021F870*>(manager->unkA0, this, fn_802246C8, fn_801B2214, 0, 0, best);
}

// 0x80224070
// How far along the manager its player is (0 to 1)
float Struct_8021F870::fn_80224070() const {
    Struct_802350B4* manager = fn_docks(this);
    return (fn_position(fn_8021FDA4()).x - manager->unkE0) / (manager->unkE4 - manager->unkE0);
}

// 0x80224150
// Scores a player to run to with the light behind it: nearer and more ahead is better
float fn_80224150(const Struct_80026CAC* h, Struct_8021F870* ai) {
    Struct_802263E0* o = fn_player(*h);
    if (o->fn_80226554()->unk42C.unk4 != 0) {
        return 200.0f;
    }
    Struct_80007C74 d;
    fn_setDifference(d, fn_position(ai->fn_8021FDA4()), fn_position(o));
    float ahead = fn_dot(d, ai->unk58) / sqrtf(d.fn_lengthSq());
    float behind = 0.5f * (1.0f - ahead);
    float score = (1.0f + behind) * sqrtf(d.x * d.x + d.z * d.z);
    return score * score;
}

// 0x80224458
// Scores a springpad: nearer is better, ones that can be used first
float fn_80224458(const Struct_80026CAC* h, Struct_8021F870* ai) {
    Struct_80026CAC target = *h;
    Struct_80021F3C* o = fn_object(target);
    Struct_80021F3C* me = ai->fn_8021FDA4();
    float d = fn_flatDistance(fn_position(o), fn_position(me));
    if (!static_cast<Struct_80226574*>(o)->fn_802267B4()->fn_80243AE0()) {
        return 400.0f + d;
    }
    if (fn_player(fn_8022537C(ai->unkBC, &fn_position(o), 0, 0))->fn_80226554()->fn_8023CDF4(o)) {
        return 200.0f + d;
    }
    return d;
}

// 0x802246C8
// Scores an inmate: nearer is better, ones no other player is near first
float fn_802246C8(const Struct_80026CAC* h, Struct_8021F870* ai) {
    Struct_80021F3C* o = fn_getObject(*h);
    Struct_80021F3C* me = ai->fn_8021FDA4();
    float d = fn_flatDistance(fn_position(o), fn_position(me));
    Struct_80026CAC h2 = fn_8022537C(ai->unkBC, &fn_position(o), 0, 0);
    Struct_80021F3C* near = fn_getObject(h2);
    if (fn_flatDistance(fn_position(near), fn_position(o)) < 1.5f) {
        return 400.0f + d;
    }
    if (!fn_docks(ai)->fn_80235C6C(o)) {
        return 200.0f + d;
    }
    return d;
}

// 0x80224A5C
// Whether the player is able to move
bool fn_80224A5C(const Struct_80026CAC* h, void* arg) {
    return static_cast<Struct_802263E0*>(fn_derefObject(*h))->fn_80226554()->unk39C == 2;
}

// 0x80224AD4
// Whether the player is carrying an inmate
bool fn_80224AD4(const Struct_80026CAC* h, void* arg) {
    return static_cast<Struct_802263E0*>(fn_derefObject(*h))->fn_80226554()->unk454.unk4 != 0;
}

// 0x80224B4C
// Goes for inmates, unless it already carries all it may
bool Struct_8021F870::fn_80224B4C() {
    if (unk78 != 0) {
        Struct_802384A8* part = fn_8021FDF8();
        if (part->unk454.unk4 + part->unk464.unk4 >= unk78) {
            return false;
        }
    }
    fn_80224BE8(1);
    return true;
}

// 0x80224BE8
// Changes what it's doing
void Struct_8021F870::fn_80224BE8(int state) {
    if (unk4 != state) {
        switch (unk4) {
        case 1:
            unk68.unk0 = 0;
            break;
        case 2:
            unk64.unk0 = 0;
            break;
        }
        switch (state) {
        case 1:
            if (!fn_80224DD4(0.2f, true)) {
                unk78 = 1;
            } else if (!fn_80224DD4(0.0f, true)) {
                unk78 = 2;
            } else {
                unk78 = 3;
            }
            break;
        }
        unk4 = state;
        unk24 = 0.0f;
        fn_80224CD0(1.0f);
        unk10 = -100.0f;
    }
}

// 0x80224CD0
// Puts off its next thought (less for a more skilled one)
void Struct_8021F870::fn_80224CD0(float t) {
    if (unk18 - unk1C < 2.0f) {
        return;
    }
    float delay = t * fn_randRange(0.0f, 1.0f - fn_80224E18());
    unk1C = unk18 + delay;
}

// 0x80224D84
// Whether it slips up (rarer the more skilled it is)
bool Struct_8021F870::fn_80224D84() {
    return fn_8019B71C(fn_80224E18(), 0.0f);
}

// 0x80224DAC
// Whether it gets it right (likelier the more skilled it is)
bool Struct_8021F870::fn_80224DAC() {
    return fn_8019B74C(fn_80224E18(), 0.0f);
}

// 0x80224DD4
// Flips b by chance, weighted by its skill
bool Struct_8021F870::fn_80224DD4(float y, bool b) {
    return fn_8019B770(b, fn_80224E18(), y);
}

// 0x80224E18
// Its skill (0 to 1)
float Struct_8021F870::fn_80224E18() {
    return fn_clamp(fn_8021FDF8()->fn_80239BF0(), lbl_804E5F3C, lbl_804E5F40);
}

// 0x80224EAC
// Whether it acts in this half of the i'th wave (or it's been too long since it did)
bool Struct_8021F870::fn_80224EAC(float dt, float period, float offTime, float chance, int i) {
    int half;
    if ((float)fmod(unk18, 2.0f * period) < period) {
        half = 0;
    } else {
        half = 1;
    }
    if (unk7C[i].unk4 != half) {
        unk7C[i].unk4 = half;
        unk7C[i].unk8 = fn_80224DD4(chance, true);
    }
    if (unk7C[i].unk8) {
        unk7C[i].unk0 = unk18;
    } else if (unk18 - unk7C[i].unk0 > offTime) {
        unk7C[i].unk8 = true;
    }
    return unk7C[i].unk8;
}

// 0x80225024
// Takes over the player
void Struct_8021F870::fn_80225024(const Struct_80026CAC* h) {
    unkB8 = *h;
    unk1C = fn_randRange(0.0f, fn_lerp(0.5f, 1.2f, fn_80224E18()));
}

// 0x8022511C
// Where o will be in t, going at its mover's top speed
Struct_80007C74 fn_8022511C(float t, Struct_80021F3C* o, Struct_800331EC* mover) {
    Struct_80007C74 p(0.0f, 0.0f, 0.0f);
    if (o != 0) {
        p = fn_position(o);
        if (mover != 0) {
            float speed = mover->fn_vtAC();
            Struct_80007C74 at(o->unk6C->unk10.at);
            fn_normalize(at);
            p += at * speed * t;
        }
    }
    return p;
}

// 0x80225330
// The object nearest pos that passes the filter
Struct_80026CAC fn_80225330(const Struct_80009A94<Struct_80026CAC>& list,
                            const Struct_80007C74* pos,
                            bool (*filter)(const Struct_80026CAC*, void*), void* arg) {
    return fn_802253C8<const Struct_80007C74*>(list, pos, fn_8019B4F0, fn_801B2214, filter, arg, 0);
}

// 0x8022537C
// The object nearest pos that passes the filter
Struct_80026CAC fn_8022537C(const Struct_80009A94<Struct_80026CAC>& list, Struct_80007C74* pos,
                            bool (*filter)(const Struct_80026CAC*, void*), void* arg) {
    return fn_802253C8<Struct_80007C74*>(
        list, pos,
        reinterpret_cast<float (*)(const Struct_80026CAC*, Struct_80007C74*)>(fn_8019B4F0),
        fn_801B2214, filter, arg, 0);
}
