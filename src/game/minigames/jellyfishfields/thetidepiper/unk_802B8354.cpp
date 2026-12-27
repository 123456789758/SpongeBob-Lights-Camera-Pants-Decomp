// The Tide Piper: King Jellyfish's part: it hovers, wanders about, zaps the best target in reach,
// saves the others near it, and flies the sentinel hover for the scripts. With the scripts'
// functions. The file name and the names in it are made up.
#include "game/minigames/jellyfishfields/thetidepiper/unk_802B8354.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800DA9D0.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_800E3B00.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"
#include "gmCallScript.h"

extern "C" RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* m, int combine);

// The part of the objects on the world's second list (only the parts used)
struct Struct_802B8994_Thing {
    /* 0x00 */ char unk0[0x50];
    /* 0x50 */ int unk50;  // its state
};

void fn_802B888C(void* data);

inline Struct_80007C74::Struct_80007C74() {}

// Copies v
static inline void fn_copy(Struct_80007C74* out, const RwV3d* v)
{
    out->x = v->x;
    out->y = v->y;
    out->z = v->z;
}

// Makes v a unit vector (0 stays 0), and returns how long it was
static inline float fn_normalize(Struct_80007C74& v)
{
    float len = fn_length(v);
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
    return len;
}

// 0x802B8354
Struct_802B83BC::~Struct_802B83BC()
{
}

inline Struct_802B83BC::Struct_802B83BC()
{
    unk34.unk1C = fn_802B888C;
    unk34.unk20 = fn_80127120;
    unk34.unk24 = (Struct_8001D32C*)this;
    unk34.fn_8001CC84();
    unk1DC = 0.0f;
    unk1E0 = 0.0f;
    unk1EC = false;
    unk1E8 = 0;
    unk1A4.z = 0.0f;
    unk1A4.y = 0.0f;
    unk1A4.x = 0.0f;
    unk1ED = false;
    unk1EE = false;
    unk1EF = true;
    unk1F0 = false;
    unk1E4 = 0.0f;
}

// 0x802B83BC
Struct_802B83BC* fn_802B83BC(Struct_80021F3C* o, Struct_80022270* data)
{
    Struct_802B83BC* part = (Struct_802B83BC*)fn_800959F4(sizeof(Struct_802B83BC), 0);
    new (part) Struct_802B83BC;
    part->fn_vt10(o);
    fn_80126E24(part, data);
    fn_802B9BA4(lbl_804E6770);
    return part;
}

// 0x802B84CC
void Struct_802B83BC::fn_vt2C(float dt)
{
    if (unk10C[0].unk0 == 0) {
        unk34.fn_8001CE00(fn_owner()->unk30);
        unk10C[0].unkC = 1.0f;
        unk34.fn_8001CE54();
    } else {
        if (unk10C[1].unk10 > 0.0f) {
            float t = unk10C[1].unk4 != 0 ? unk10C[1].unk4->fn_phase() : 0.0f;
            if (t < 0.99f) {
                fn_8012702C(-1.0f, 1.0f, -1.0f);
            } else {
                fn_8012702C(-1.0f, -1.0f, 1.0f);
                unk1F0 = false;
            }
        } else if (unk1E4 > 0.0) {
            fn_8012702C(-1.0f, -1.0f, 1.0f);
        } else {
            fn_8012702C(1.0f, -1.0f, -1.0f);
        }
        if (unk1EC) {
            fn_802B96F0(dt);
        } else {
            Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_owner()->unk28);
            fn_802B88D0(dt, mover);
            if (unk1ED) {
                fn_802B8994(dt, mover);
            } else if (unk1EE && !(mover->fn_vt50() & 1)) {
                mover->fn_vt54(0);
                fn_800DA790(fn_owner(), "OnReachedEndHoverTarget");
                unk1EE = false;
            }
            Struct_80126BF0::fn_vt2C(dt);
        }
    }
}

// 0x802B86A0
void Struct_802B83BC::fn_vt0C()
{
    this->~Struct_802B83BC();
    fn_80095A24(this);
}

// 0x802B86E4
bool Struct_802B83BC::fn_vt14()
{
    Struct_80126BF0::fn_vt14();
    Struct_802B9E6C* o = fn_owner();
    fn_802B96F4(&unk1B0, o->unkAC);
    fn_802B96F4(&unk1BC, o->unkB0);
    RwV3d v;
    if (fn_802B96F4(&v, o->unk80)) {
        unk1CC = v.x;
        unk1D4 = v.z;
    }
    RwV3d w;
    if (fn_802B96F4(&w, o->unk84)) {
        unk1C8 = w.x;
        unk1D0 = w.z;
    }
    fn_owner()->unk28->fn_vt64(2);
    Struct_80031DC8_Matrix m = o->fn_matrix();
    unk1B0.y += o->unk74;
    m.pos = unk1B0;
    m.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    unk1D8 = 0.0f;
    return true;
}

// Picks a random place in the area it hovers over
void Struct_802B83BC::fn_randomPlace(float* x, float* z)
{
    *x = fn_randRange(unk1C8, unk1CC);
    *z = fn_randRange(unk1D0, unk1D4);
}

// 0x802B888C
void fn_802B888C(void* data)
{
    fn_801270A8(data);
    Struct_802B83BC* part = (Struct_802B83BC*)data;
    part->unk10C[1].unk18 = 0.0f;
    part->unk10C[1].unk14 = 8;
    part->unk10C[1].unk1C = 0.4f;
}

// 0x802B88D0
void Struct_802B83BC::fn_802B88D0(float dt, Struct_800331EC* mover)
{
    Struct_802B9E6C* o = fn_owner();
    unk1D8 += o->unk7C * dt;
    unk1D8 = fmod(unk1D8, 6.3f);
    float y = o->unk78 * (float)cos(unk1D8);
    Struct_80007C74 v(0.0f, y, 0.0f);
    float at = fn_owner()->unk6C->unk10.pos.y;
    v.y += unk1B0.y;
    v.y -= at;
    mover->fn_vt118(&v, false);
}

// The score of a target that plays the flute, on top of score: d (made a unit vector here) goes from
// it to the king, itsDir and dir are where the two of them face
static inline float fn_fluteScore(float score, const Struct_802B9E6C* o, Struct_80007C74& d,
                                  const Struct_80007C74& itsDir, const Struct_80007C74& dir)
{
    float len = fn_normalize(d);
    score -= o->unkD0 * len;
    score += o->unkD4 * fn_dot(d, itsDir);
    score -= o->unkD8 * fn_dot(d, dir);
    return score;
}

// The same for c, one with a net: it counts more the more jellyfish it's got
static inline float fn_netScore(float score, const Struct_802B9E6C* o, const Struct_800E3B9C* c,
                                Struct_80007C74& d, const Struct_80007C74& itsDir, const Struct_80007C74& dir)
{
    if (c->unk648 > 0) {
        score += o->unkBC * c->unk648 + o->unkB8;
    }
    float len = fn_normalize(d);
    score += o->unkC0 * len;
    score += o->unkC4 * fn_dot(d, itsDir);
    score += o->unkC8 * fn_dot(d, dir);
    return score;
}

// 0x802B8994
void Struct_802B83BC::fn_802B8994(float dt, Struct_800331EC* mover)
{
    Struct_80021F3C* base = fn_owner();
    Struct_800CB2A0* world = (Struct_800CB2A0*)base->unk50;
    Struct_802B9E6C* o = (Struct_802B9E6C*)base;
    if (unk1E4 > 0.0f) {
        unk1E4 -= dt;
        o->unk28->fn_vt54(0);
        return;
    }
    Struct_80007C74 pos(o->unk6C->unk10.pos);
    Struct_80007C74 dir(o->unk6C->unk10.at);
    fn_normalize(dir);
    if (!unk1EF) {
        unk1E0 += dt;
        if (unk1E0 > o->unk90) {
            unk1E0 = 0.0f;
            unk1EF = true;
        }
    }
    if (!unk1EF || !(mover->fn_vt50() & 1)) {
        unk1DC += dt;
        if (unk1DC > o->unkA4) {
            unk1DC = 0.0f;
            float x, z;
            fn_randomPlace(&x, &z);
            unk1A4 = Struct_80007C74(x, pos.y, z);
            mover->fn_vt8C(&unk1A4);
            mover->fn_vt54(1);
        }
    } else if (mover->fn_vt50() & 1) {
        if (unk1EF) {
            Struct_80026CAC bestH;
            float best = -100000.0f;
            for (int i = 0; i < world->unk18C.unk4; i++) {
                Struct_80026CAC h = world->unk18C[i];
                Struct_80021F3C* other = fn_getObject(h);
                if (o != 0) {  // (it doesn't look at other)
                    Struct_80007C74 otherDir(other->unk6C->unk10.at);
                    Struct_80007C74 at(other->unk6C->unk10.pos);
                    fn_normalize(otherDir);
                    Struct_80007C74 d(pos.x - at.x, at.y - at.y, pos.z - at.z);
                    if (fn_length(d) <= o->unk98) {
                        Struct_800E3B9C* c = (Struct_800E3B9C*)other->unk34;
                        if (c != 0 && !c->unk651 && !c->unk652) {
                            if (fn_length(d) <= o->unk8C) {
                                mover->fn_vt54(0);
                                fn_802B9650(o, other);
                            } else {
                                float score = 0.0f;
                                if (c->unk600 != 0) {
                                    if (h == unk1A0) {
                                        score += o->unkB4;
                                    }
                                    score = fn_fluteScore(score, o, d, otherDir, dir);
                                } else {
                                    if (h == unk1A0) {
                                        score += o->unkB4;
                                    }
                                    score = fn_netScore(score, o, c, d, otherDir, dir);
                                }
                                if (score > best) {
                                    best = score;
                                    bestH = h;
                                }
                            }
                        }
                    }
                }
            }
            if (bestH.unk0 != 0) {
                unk1A0.unk0 = bestH.unk0;
                Struct_80021F3C* target = fn_getObject(unk1A0);
                if (target != 0) {
                    fn_copy(&unk1A4, &target->unk6C->unk10.pos);
                    mover->fn_vt8C(&unk1A4);
                    mover->fn_vt54(1);
                } else {
                    mover->fn_vt54(0);
                }
            }
        }
        for (int i = 0; i < world->unk19C.unk4; i++) {
            Struct_80026CAC h = world->unk19C[i];
            Struct_80021F3C* other = fn_getObject(h);
            if (other != 0) {
                Struct_802B8994_Thing* thing = (Struct_802B8994_Thing*)other->unk34;
                if (thing != 0 && (thing->unk50 == 1 || thing->unk50 == 2)) {
                    Struct_80007C74 at(other->unk6C->unk10.pos);
                    Struct_80007C74 d(pos.x - at.x, at.y - at.y, pos.z - at.z);
                    if (fn_length(d) <= o->unk88) {
                        fn_802B9BEC(o, "OnSave", other);
                        fn_800DA790(other, "OnSavedByKing");
                    }
                }
            }
        }
    }
}

// 0x802B9650
void Struct_802B83BC::fn_802B9650(Struct_802B9E6C* o, Struct_80021F3C* target)
{
    unk1F0 = true;
    fn_8012702C(-1.0f, 1.0f, -1.0f);
    unk1EF = false;
    ((Struct_800E3B9C*)target->unk34)->fn_800E581C();
    fn_802B9BEC(o, "OnZap", target);
    fn_800DA790(target, "OnZappedByKing");
    unk1E4 = fn_owner()->unkA8;
}

// 0x802B96F0
void Struct_802B83BC::fn_802B96F0(float dt)
{
}

// 0x802B96F4
bool Struct_802B83BC::fn_802B96F4(RwV3d* out, const char* name)
{
    Struct_80021F3C* o = fn_owner()->unk50->fn_8005E4E0(name);
    if (o != 0) {
        *out = o->unk6C->unk10.pos;
        return true;
    }
    return false;
}

// King Jellyfish's part of the scripts' object (0 if it isn't King Jellyfish)
static inline Struct_802B83BC* fn_getKingPart(Struct_80021F3C* o)
{
    if (o != 0 && o->fn_vt44() == 0x92) {
        return static_cast<Struct_802B83BC*>(o->unk34);
    }
    return 0;
}

// 0x802B975C
int fn_802B975C(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_802B83BC* part = fn_getKingPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if ((on != 0) != part->unk1EC) {
        part->fn_owner()->unk28->fn_vt54(0);
        part->unk1EC = on != 0;
    }
    return GM_OK;
}

// 0x802B9860
int fn_802B9860(gmThread* a_thread)
{
    Struct_802B83BC* part;
    Struct_800331EC* mover;
    Struct_80021F3C* o;
    o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    part = fn_getKingPart(o);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    float x, z;
    part->fn_randomPlace(&x, &z);
    mover = static_cast<Struct_800331EC*>(part->fn_owner()->unk28);
    Struct_80007C74 pos(x, part->fn_owner()->unk6C->unk10.pos.y, z);
    mover->fn_vt8C(&pos);
    mover->fn_vt54(1);
    part->unk1ED = true;
    return GM_OK;
}

// 0x802B9A00
int fn_802B9A00(gmThread* a_thread)
{
    Struct_802B83BC* part;
    Struct_800331EC* mover;
    Struct_80021F3C* o;
    o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    part = fn_getKingPart(o);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    mover = static_cast<Struct_800331EC*>(part->fn_owner()->unk28);
    mover->fn_vt8C((const Struct_80007C74*)&part->unk1BC);
    mover->fn_vt54(1);
    part->unk1ED = false;
    part->unk1EE = true;
    return GM_OK;
}

// 0x802B9AD4
int fn_802B9AD4(gmThread* a_thread)
{
    Struct_802B83BC* part = fn_getKingPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->unk1ED != 0);
    return GM_OK;
}

// 0x802B9BA4
void fn_802B9BA4(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A22B0, 4);
}

gmFunctionEntry lbl_803A22B0[] = {
    {"TP_KingJellyfishSetScriptedState", fn_802B975C},
    {"TP_StartSentinelHover", fn_802B9860},
    {"TP_EndSentinelHover", fn_802B9A00},
    {"TP_IsSentinel", fn_802B9AD4},
};
