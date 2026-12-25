// Surf Resc-Goo: The whirlpool part: the items that float to it and swirl round in it, casting at
// them, and the whirlpool's script functions. The file name and the names in it are made up.
// NON-MATCHING: 4 functions

#include "game/minigames/goolagoon/surfrescgoo/unk_80218D18.h"
#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/system/unk_800FD4DC.h"
#include "game/ui/unk_801E1008.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"

// The whirlpool's script functions (defined at the end)
extern gmFunctionEntry lbl_8039FAD8[];

inline Struct_80007C74::Struct_80007C74() {}

#pragma explicit_zero_data on
// The range of how hard the whirlpool swirls an item
float lbl_804E5F18 = 0.0f;
float lbl_804E5F1C = 1.0f;
// The range of how far along an item is
float lbl_804E5F20 = 0.0f;
float lbl_804E5F24 = 1.0f;
#pragma explicit_zero_data reset

// Makes v a unit long (or leaves it zero), and gives the length it had
static inline float fn_normalize(Struct_80007C74& v) {
    // NON-MATCHING: first draft
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v = v * (1.0f / len);
    }
    return len;
}

// 0x80218D18
// Destroys the whirlpool
Struct_80218D9C::~Struct_80218D9C() {
}

// Inline in the factory
inline Struct_80218D9C::Struct_80218D9C() : Struct_8002CE84(0, 4, 0) {
    unk48.fn_clear();
    unk58 = 0.0f;
}

// 0x80218D9C
// Makes a whirlpool for o from the data
Struct_80218D9C* fn_80218D9C(Struct_80021F3C* o, Struct_80218D9C_Data* data) {
    Struct_80218D9C* p = (Struct_80218D9C*)fn_800959F4(sizeof(Struct_80218D9C), 0);
    new (p) Struct_80218D9C;
    p->fn_vt10(o);
    p->unk68[0] = data->unk64[0];
    p->unk68[1] = data->unk64[1];
    p->unk68[2] = data->unk64[2];
    p->unk68[3] = data->unk64[3];
    p->unk98 = data->unk94;
    p->unk5C = data->unk98;
    p->unk60 = data->unk9C;
    p->unk64 = data->unkA0;
    fn_8021A868(lbl_804E6770);
    return p;
}

// 0x80218F1C
// Releases it
void Struct_80218D9C::fn_vt0C() {
    fn_80219974(false);
    this->~Struct_80218D9C();
    fn_80095A24(this);
}

// 0x80218F6C
// Notes where the water starts
bool Struct_80218D9C::fn_vt14() {
    unk9C = fn_object()->unk6C->unk10.unk30.z;
    return true;
}

// 0x80218F84
// Steps it on
void Struct_80218D9C::fn_vt2C(float dt) {
    unk58 += dt;
    fn_80218FB0(dt);
}

// 0x80218FB0
// Floats the items towards the whirlpool, swirls the ones in it and swallows the ones that reach
// its middle
void Struct_80218D9C::fn_80218FB0(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* pool = fn_getObject(unk28.unk0);
    Struct_80007C74 cur;
    Struct_80007C74 delta;
    if (pool != 0) {
        cur = Struct_80007C74(pool->unk6C->unk10.unk30);
        delta = cur - unk28.unk14;
    }
    for (unsigned int i = 0; i < unk48.unk4; i++) {
        Struct_80219850* item = unk48.unk0[i];
        Struct_80021F3C* o = fn_getObject(item->unk0);
        if (o != 0) {
            Struct_80031DC8_Matrix m = o->unk6C->unk10;
            Struct_80007C74 pos(m.unk30);
            if (pos.z - unk9C > unk68[item->unk4].unk8) {
                item->unk4++;
            }
            if (item->unkC) {
                if (pool != 0) {
                    Struct_80007C74 in = unk28.unk14 - pos;
                    float dist = fn_normalize(in);
                    if (dist < unk28.unk4) {
                        fn_8021AA00(fn_object(), "OnWhirlPoolSwallowItem", &pos.x);
                        unk48.fn_removeAt(i);
                        fn_80219850(item);
                        i--;
                    } else {
                        float t = fn_clamp((unk28.unk8 - dist) / unk28.unk8, lbl_804E5F18,
                                           lbl_804E5F1C);
                        Struct_80007C74 pull = in * unk28.unk10;
                        Struct_80007C74 around = fn_cross(in, Struct_80007C74(0.0f, 1.0f, 0.0f));
                        around.y = 0.0f;
                        fn_normalize(around);
                        around *= fn_lerp(1.0f, unk28.unkC, t);
                        item->unk10 = around + pull;
                        pos += item->unk10 * dt;
                        pos += delta;
                        m.unk30.x = pos.x;
                        m.unk30.y = pos.y;
                        m.unk30.z = pos.z;
                        m.unkC &= ~0x20000;
                        RwFrameTransform(o->unk6C, &m, 0);
                    }
                } else {
                    fn_8021AA00(fn_object(), "OnWhirlPoolSwallowItem", &pos.x);
                    unk48.fn_removeAt(i);
                    fn_80219850(item);
                    i--;
                }
            } else if (item->unk1D) {
                pos.z += item->unk10.x * dt;
                pos.y -= item->unk10.x * dt;
                m.unk30.x = pos.x;
                m.unk30.y = pos.y;
                m.unk30.z = pos.z;
                m.unkC &= ~0x20000;
                RwFrameTransform(o->unk6C, &m, 0);
                if (pos.y < -2.0f) {
                    unk48.fn_removeAt(i);
                    fn_80219850(item);
                    i--;
                }
            } else {
                pos.z += item->unk10.x * dt;
                pos.y = fn_8021A28C(pos.z);
                m.unk30.x = pos.x;
                m.unk30.y = pos.y;
                m.unk30.z = pos.z;
                m.unkC &= ~0x20000;
                RwFrameTransform(o->unk6C, &m, 0);
                if (item->unk4 >= 4) {
                    fn_8021AA00(fn_object(), "OnItemReachedHorizon", &pos.x);
                    item->unk1D = true;
                } else if (pool != 0) {
                    Struct_80007C74 d = cur - pos;
                    if (fn_normalize(d) < unk28.unk8) {
                        item->unkC = true;
                    }
                }
            }
        }
    }
    if (pool != 0) {
        unk28.unk14 = cur;
    }
}

// 0x80219850
// Frees an item and its object
void Struct_80218D9C::fn_80219850(Struct_80219850* item) {
    if (item != 0) {
        Struct_80021F3C* o = fn_getObject(item->unk0);
        if (o != 0) {
            o->fn_vt20();
        }
        delete item;
    }
}

// 0x802198D0
// Whether the item with the object is still floating short of the horizon
bool Struct_80218D9C::fn_802198D0(Struct_80026CAC h) {
    for (unsigned int i = 0; i < unk48.unk4; i++) {
        Struct_80219850* item = unk48.unk0[i];
        if (item->unk0 == h && !item->unk1D) {
            Struct_80021F3C* o = fn_getObject(h);
            if (o != 0 && o->unk6C->unk10.unk30.z - unk9C < unk98) {
                return true;
            }
        }
    }
    return false;
}

// 0x80219974
// Takes all the items out, or just marks them gone
void Struct_80218D9C::fn_80219974(bool keep) {
    for (unsigned int i = 0; i < unk48.unk4; i++) {
        if (keep) {
            unk48.unk0[i]->unk1D = true;
        } else {
            fn_80219850(unk48.unk0[i]);
        }
    }
    if (!keep) {
        unk48.fn_clear();
    }
}

// 0x80219A70
// Aims a cast of the strength from start, and gives the item it catches there
Struct_80026CAC Struct_80218D9C::fn_80219A70(float power, float range, Struct_80007C74& start,
                                             Struct_80007C74& target) {
    float z = fn_lerp(0.0f, unk98, power);
    target = start;
    target.y = 0.0f;
    target.z = z + unk9C;
    return fn_80219AE4(range, target, start);
}

// 0x80219AE4
// The first item in range of the target (moving the target onto it)
Struct_80026CAC Struct_80218D9C::fn_80219AE4(float range, Struct_80007C74& target,
                                             const Struct_80007C74& from) {
    for (unsigned int i = 0; i < unk48.unk4; i++) {
        Struct_80219850* item = unk48.unk0[i];
        if (!item->unk1D) {
            float d = sqrtf((from - target).fn_lengthSq());
            bool near = d < range;
            if (!item->unkC || near) {
                Struct_80021F3C* o = fn_getObject(item->unk0);
                if (o != 0) {
                    Struct_80007C74 pos(o->unk6C->unk10.unk30);
                    if (sqrtf((pos - target).fn_lengthSq()) < range) {
                        target = pos;
                        return item->unk0;
                    }
                }
            }
        }
    }
    return Struct_80026CAC();
}

// 0x80219DE4
// Takes out the item nearest p within range, giving it its points
Struct_80219850* Struct_80218D9C::fn_80219DE4(float range, const Struct_80007C74& p) {
    int best = -1;
    float bestDist = 1.0f + range;
    for (unsigned int i = 0; i < unk48.unk4; i++) {
        Struct_80219850* item = unk48.unk0[i];
        if (!item->unk1D) {
            Struct_80021F3C* o = fn_getObject(item->unk0);
            if (o != 0) {
                Struct_80007C74 pos(o->unk6C->unk10.unk30);
                float d = sqrtf((pos - p).fn_lengthSq());
                if (d < range && d < bestDist) {
                    bestDist = d;
                    best = i;
                }
            }
        }
    }
    if (best > -1) {
        Struct_80219850* item = unk48.unk0[best];
        unk48.fn_removeAt(best);
        if (item->unk1C) {
            item->unk8 = unk68[item->unk4].unk4;
        } else {
            item->unk8 = unk68[item->unk4].unk0;
        }
        return item;
    }
    return 0;
}

// 0x8021A028
// A random item for the computer (the furthest band first), other than exclude
Struct_80026CAC Struct_80218D9C::fn_8021A028(Struct_80026CAC exclude) {
    // NON-MATCHING: first draft
    if (unk48.unk4 == 0) {
        return Struct_80026CAC();
    }
    int bestBand = -1;
    unsigned int best = -1;
    int r = (int)fn_randRange(0.0f, (float)unk48.unk4);
    for (unsigned int k = 0; k < unk48.unk4; k++) {
        unsigned int i = r % unk48.unk4;
        Struct_80219850* item = unk48.unk0[i];
        if (!item->unk1D && !(exclude == item->unk0) && item->unk4 > bestBand) {
            bestBand = item->unk4;
            best = i;
        }
        r++;
    }
    if (best == -1) {
        return Struct_80026CAC();
    }
    return unk48.unk0[best]->unk0;
}

// 0x8021A158
// How far along the item with the object is (0 to 1)
float Struct_80218D9C::fn_8021A158(Struct_80026CAC h) {
    if (!fn_802198D0(h)) {
        return 0.0f;
    }
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return fn_clamp((o->unk6C->unk10.unk30.z - unk9C) / unk98, lbl_804E5F20, lbl_804E5F24);
    }
    return 0.0f;
}

// 0x8021A28C
// The water's height at z
float Struct_80218D9C::fn_8021A28C(float z) {
    // NON-MATCHING: first draft
    float along = (z - unk9C) / unk64;
    along *= unk60;
    float s = sin(6.2831855f * unk58 / unk60 + along);
    return 0.25f + (s * unk5C + unk5C);
}

// 0x8021A2F8
// SR_RegisterItem(name, speed, good)
int fn_8021A2F8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80218D9C* pool = fn_8021A898(a_thread);
    if (pool == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_FLOAT_PARAM(speed, 1);
    GM_INT_PARAM(good, 2, 0);
    Struct_80021F3C* o = pool->fn_object()->unk50->fn_8005E4E0(name);
    if (o != 0) {
        Struct_80219850* item = new Struct_80219850(speed);
        item->unk0 = o->unk58;
        item->unk1C = good == 1;
        item->unk4 = 0;
        float along = o->unk6C->unk10.unk30.z - pool->unk9C;
        for (int k = 0; k < 4; k++) {
            if (along > pool->unk68[k].unk8) {
                item->unk4++;
            }
        }
        pool->unk48.fn_80009A94(item);
    }
    return GM_OK;
}

// 0x8021A538
// SR_ActivateWhirlPool(name, inner, outer, swirl, pull)
int fn_8021A538(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(5);
    Struct_80218D9C* pool = fn_8021A898(a_thread);
    if (pool == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_FLOAT_PARAM(inner, 1);
    GM_CHECK_FLOAT_PARAM(outer, 2);
    GM_CHECK_FLOAT_PARAM(swirl, 3);
    GM_CHECK_FLOAT_PARAM(pull, 4);
    if (pool->unk28.unk0.unk0 == 0) {
        Struct_80021F3C* o = pool->fn_object()->unk50->fn_8005E4E0(name);
        if (o != 0) {
            pool->unk28.unk0 = o->unk58;
            pool->unk28.unk4 = inner;
            pool->unk28.unk8 = outer;
            pool->unk28.unkC = swirl;
            pool->unk28.unk10 = pull;
            const RwV3d& at = o->unk6C->unk10.unk30;
            pool->unk28.unk14.x = at.x;
            pool->unk28.unk14.y = at.y;
            pool->unk28.unk14.z = at.z;
        }
    }
    return GM_OK;
}

// 0x8021A7A0
// SR_RegisterItem's partner: lets go of the whirlpool's object
int fn_8021A7A0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80218D9C* part = fn_8021A898(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk28.unk0.unk0 = 0;
    return GM_OK;
}

// 0x8021A7F0
// Marks all the whirlpool's items as gone
int fn_8021A7F0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80218D9C* part = fn_8021A898(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->fn_80219974(true);
    return GM_OK;
}

// 0x8021A868
// Registers the whirlpool's script functions
void fn_8021A868(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039FAD8, 4);
}

// 0x8021A898
// The whirlpool of the script's object (0 if it isn't one)
Struct_80218D9C* fn_8021A898(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x77U) {
        return 0;
    }
    return static_cast<Struct_80218D9C*>(o->unk34);
}

// Starts a call of a function of o's script, if it has one
static inline bool fn_begin(Struct_80021F3C* o, const char* name) {
    // NON-MATCHING: first draft
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 && gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C())) {
        gmCallScript::Thread()->m_user = (int)o;
        return true;
    }
    return false;
}

// 0x8021AA00
// Calls a function of o's script, if it has one, with the position
void fn_8021AA00(Struct_80021F3C* o, const char* name, const float* pos) {
    // NON-MATCHING: first draft
    if (fn_begin(o, name)) {
        gmCallScript::AddParamUser(gmVector3_Create(gmCallScript::Thread()->GetMachine(), pos));
        gmCallScript::End();
    }
}
