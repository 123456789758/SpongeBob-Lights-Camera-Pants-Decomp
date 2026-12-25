// Floor It: The race director's part: it keeps the racers' places, laps and times on a track of
// nodes, steers the computer racers and has the director's script functions. The file name and the
// names in it are made up.
// NON-MATCHING: 4 functions

#include "game/minigames/boatingschool/floorit/unk_80210378.h"
#include "game/minigames/boatingschool/floorit/unk_80201614.h"
#include "engine/unk_types.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/camera/unk_80200FD0.h"
#include "game/minigames/sandstadium/beatsme/unk_8020DAE8.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"

// A racer object's part
static inline Struct_80201614* fn_racerPart(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    return static_cast<Struct_80201614*>(o->unk34);
}

// Puts o at the start place node, at the height it has
static inline void fn_placeAt(Struct_80021F3C* o, Struct_80021F3C* node) {
    // NON-MATCHING: first draft
    float y = o->unk6C->unk10.unk30.y;
    Struct_80031DC8_Matrix m = node->unk6C->unk10;
    reinterpret_cast<Struct_80007C74&>(m.unk30) = Struct_80007C74(m.unk30.x, y, m.unk30.z);
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// The race director of the script's object (0 if it isn't one)
static inline Struct_802103FC* fn_raceDirector(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x6Du) {
        return 0;
    }
    return static_cast<Struct_802103FC*>(o->unk34);
}

// Scales v to a length of 1 (0 if it has none)
static inline void fn_normalize(Struct_80007C74* v) {
    // NON-MATCHING: first draft
    float length = sqrtf(v->fn_lengthSq());
    if (length == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        *v *= 1.0f / length;
    }
}

// The same, for a vector passed by value
static inline Struct_80007C74 fn_normalized(Struct_80007C74 v) {
    fn_normalize(&v);
    return v;
}

// A matrix's row as one of the game's vectors
static inline const Struct_80007C74& fn_vec(const RwV3d& v) {
    // NON-MATCHING: first draft
    return reinterpret_cast<const Struct_80007C74&>(v);
}

// The index into a ring of n
static inline int fn_wrap(int i, int n) {
    // NON-MATCHING: first draft
    int r = i % n;
    if (r < 0) {
        r = n - labs(r);
    }
    return r;
}

// How far p is past the node m (below 0 if it's before it)
static inline float fn_past(const Struct_80031DC8_Matrix& m, const Struct_80007C74& p) {
    // NON-MATCHING: first draft
    float x = p.x - m.unk30.x;
    float y = p.y - m.unk30.y;
    float z = p.z - m.unk30.z;
    return m.unk20.x * x + m.unk20.y * y + m.unk20.z * z;
}

// 0x80210378
// Destroys the race director
Struct_802103FC::~Struct_802103FC() {
}

// Inline in the factory
inline Struct_802103FC::Struct_802103FC() : Struct_8002CE84(0, 4, 0), unk10C(2.0f) {
    // NON-MATCHING: first draft
    unk28 = 0;
    unk120 = 10;
    unk2C = 0;
}

// 0x802103FC
// Makes a race director for o
Struct_802103FC* fn_802103FC(Struct_80021F3C* o, Struct_802103FC_Data* data) {
    Struct_802103FC* p = (Struct_802103FC*)fn_800959F4(sizeof(Struct_802103FC), 0);
    new (p) Struct_802103FC;
    p->fn_vt10(o);
    p->unk10C = data->unk64;
    fn_80212CB4(lbl_804E6770);
    return p;
}

// 0x802104F4
// Releases it
void Struct_802103FC::fn_vt0C() {
    this->~Struct_802103FC();
    fn_80095A24(this);
}

// 0x80210538
// Switches it on
bool Struct_802103FC::fn_vt14() {
    return true;
}

// 0x80210540
// Adds a racer (up to 5)
void Struct_802103FC::fn_80210540(const Struct_80026CAC& h) {
    if (unk28 >= 5) {
        return;
    }
    unk30[unk28].unk0 = h;
    unk28++;
}

// 0x8021056C
// Racer i's object (0 if there's none)
Struct_80021F3C* Struct_802103FC::fn_8021056C(int i) {
    if (i >= 0 && i < unk28) {
        return fn_getObject(unk30[i].unk0);
    }
    return 0;
}

// 0x802105C8
// Steps it on by dt
void Struct_802103FC::fn_vt2C(float dt) {
    fn_80210BCC(dt);
    fn_80211300();
}

// 0x802105FC
// Loads the track's nodes and puts the racers on the start places, fastest first
void Struct_802103FC::fn_802105FC(const char* track) {
    // NON-MATCHING: first draft
    unk110.fn_clear();
    Struct_8005DF84* world = fn_object()->unk50;
    int i;
    if (world != 0) {
        for (i = 0;; i++) {
            char name[32];
            sprintf(name, "DUM_%s_Node_%d", track, i);
            Struct_80021F3C* node = world->fn_8005E4E0(name);
            if (node == 0) {
                break;
            }
            Struct_80031DC8_Matrix m = node->unk6C->unk10;
            fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
            unk110.fn_80009A94(m);
        }
    }
    for (i = 0; i < unk28; i++) {
        unk30[i].unk28 = false;
    }
    char name[32];
    for (int start = 0; start < 4; start++) {
        int best = -1;
        float time = 10000.0f;
        for (i = 0; i < unk28; i++) {
            if (!unk30[i].unk28) {
                Struct_80021F3C* o = fn_getObject(unk30[i].unk0);
                if (o != 0 && fn_racerPart(o)->unk508 == 0 && unk30[i].unk18 < time) {
                    best = i;
                    time = unk30[i].unk18;
                }
            }
        }
        if (best >= 0) {
            unk30[best].unk28 = true;
            Struct_80021F3C* o = fn_getObject(unk30[best].unk0);
            if (o != 0) {
                Struct_80201614* part = fn_racerPart(o);
                sprintf(name, "DUM_%s_Start_%d", track, start);
                Struct_80021F3C* node = world->fn_8005E4E0(name);
                if (node != 0) {
                    fn_placeAt(o, node);
                    part->fn_80202624();
                }
            }
        }
    }
    for (i = 0; i < unk28; i++) {
        Struct_80021F3C* o = fn_getObject(unk30[i].unk0);
        if (o != 0) {
            Struct_80201614* part = fn_racerPart(o);
            if (part->unk508 != 0) {
                sprintf(name, "DUM_%s_Start_4", track);
                Struct_80021F3C* node = world->fn_8005E4E0(name);
                if (node != 0) {
                    fn_placeAt(o, node);
                    part->fn_80202624();
                    break;
                }
            }
        }
    }
    for (i = 0; i < unk28; i++) {
        unk30[i].unk4 = -1;
        unk30[i].unk8 = 0;
        unk30[i].unk10 = 0;
        unk30[i].unk14 = 1;
        unk30[i].unk18 = 0.0f;
        unk30[i].unk20 = 0.0f;
        unk30[i].unkC = 0;
        unk30[i].unk24 = 0.0f;
    }
    unk2C = 0;
}

// 0x80210BCC
// Follows each racer along the nodes: the next node, laps, going the wrong way and finishing
void Struct_802103FC::fn_80210BCC(float dt) {
    // NON-MATCHING: first draft
    if (unk110.unk4 <= 1) {
        return;
    }
    for (int i = 0; i < unk28; i++) {
        Struct_80212CFC& r = unk30[i];
        if (r.unk4 < unk120) {
            r.unk18 += dt;
        }
        int next = r.unk10;
        int prev = r.unk10 - 1;
        next = fn_wrap(next, unk110.unk4);
        prev = fn_wrap(prev, unk110.unk4);
        Struct_80031DC8_Matrix nextNode = unk110.unk0[next];
        Struct_80031DC8_Matrix prevNode = unk110.unk0[prev];
        Struct_80007C74 pos(0.0f, 0.0f, 0.0f);
        Struct_80021F3C* o = fn_getObject(r.unk0);
        if (o != 0) {
            pos = o->unk6C->unk10.unk30;
        }
        if (fn_past(unk110.unk0[next], pos) > 0.0f) {
            r.unk10++;
            if (prev >= static_cast<int>(unk110.unk4) - 1) {
                r.unk10 = 1;
                r.unk1C = fn_randRange(-1.5f, 1.5f);
                if (o != 0 && fn_racerPart(o)->unk508 != 0) {
                    r.unk1C = 0.0f;
                }
                if (r.unk14 > 0 && r.unk4 < unk120) {
                    r.unk4++;
                    if (r.unk4 > r.unk8) {
                        r.unk8 = r.unk4;
                        if (o != 0) {
                            fn_racerPart(o)->fn_802027F8();
                        }
                    }
                    if (r.unk4 < unk120) {
                        fn_802122DC("OnLapChange", fn_getObject(r.unk0), r.unk4 + 1);
                    } else {
                        fn_802125DC("OnRaceComplete", fn_getObject(r.unk0), r.unk18);
                        unk2C++;
                        r.unkC = unk2C;
                    }
                }
                r.unk14 = 1;
            }
        } else if (!(fn_past(unk110.unk0[prev], pos) > 0.0f)) {
            r.unk10--;
            if (prev == 0) {
                r.unk14 = -1;
                r.unk10 = 0;
            }
        } else if (o != 0) {
            Struct_80007C74 way(nextNode.unk30);
            way -= fn_vec(prevNode.unk30);
            fn_normalize(&way);
            if (fn_dot(fn_vec(o->unk6C->unk10.unk20), way) < 0.0f) {
                float before = r.unk24;
                r.unk24 += dt;
                if (before <= unk10C && r.unk24 > unk10C) {
                    fn_8021201C("OnWrongWay", fn_getObject(r.unk0));
                }
            } else {
                if (r.unk24 >= unk10C) {
                    fn_8021201C("OnRightWay", fn_getObject(r.unk0));
                }
                r.unk24 = 0.0f;
            }
        }
    }
}

// 0x80211300
// Works out how far each racer has got and so their places, and tells the script about changes
void Struct_802103FC::fn_80211300() {
    // NON-MATCHING: first draft
    if (unk110.unk4 <= 1) {
        return;
    }
    bool changed[16];
    bool any = false;
    for (int i = 0; i < unk28; i++) {
        Struct_80212CFC& r = unk30[i];
        changed[i] = false;
        Struct_80021F3C* o = fn_getObject(r.unk0);
        if (o != 0 && r.unk4 < unk120) {
            int next = r.unk10;
            int prev = r.unk10 - 1;
            next = fn_wrap(next, unk110.unk4);
            prev = fn_wrap(prev, unk110.unk4);
            if (r.unk4 < 0) {
                r.unk20 = 0.0f;
            } else if (r.unk14 < 0) {
                r.unk20 = static_cast<float>(r.unk4) * unk110.unk4;
            } else {
                r.unk20 = static_cast<float>(r.unk4) * unk110.unk4 + static_cast<float>(prev);
                Struct_80031DC8_Matrix b = unk110.unk0[next];
                Struct_80031DC8_Matrix a = unk110.unk0[prev];
                Struct_80007C74 pos(o->unk6C->unk10.unk30);
                float past = fn_past(a, pos);
                float left = -1.0f * fn_past(b, pos);
                r.unk20 += past / (past + left);
            }
        } else {
            float end = static_cast<float>(unk120) * unk110.unk4;
            r.unk20 = end * (5.0f - r.unkC) + end;
        }
    }
    for (int i = 0; i < unk28; i++) {
        if (unk30[i].unk4 < unk120) {
            int place = 1;
            for (int j = 0; j < unk28; j++) {
                if (i != j) {
                    if (fabsf(unk30[j].unk20 - unk30[i].unk20) < 1e-6f) {
                        if (i > j) {
                            place++;
                        }
                    } else if (unk30[j].unk20 > unk30[i].unk20) {
                        place++;
                    }
                }
            }
            if (place != unk30[i].unkC) {
                unk30[i].unkC = place;
                any = true;
                changed[i] = true;
            }
        }
    }
    if (any) {
        for (int i = 0; i < unk28; i++) {
            if (changed[i]) {
                Struct_80021F3C* o = fn_getObject(unk30[i].unk0);
                if (o != 0) {
                    printf("%s is in position %d\n", o->unk48.unk0, unk30[i].unkC);
                    fn_802122DC("OnChangePosition", o, unk30[i].unkC);
                }
            }
        }
    }
}

// 0x80211860
// The way for a computer racer to steer: along the track, turning into the next stretch, and
// how far to the side of the line it is
bool Struct_802103FC::fn_80211860(Struct_80021F3C* who, Struct_80007C74* dir, float* side) {
    // NON-MATCHING: first draft
    if (unk110.unk4 > 1) {
        for (int i = 0; i < unk28; i++) {
            Struct_80212CFC& r = unk30[i];
            if (who == fn_getObject(r.unk0)) {
                int next = r.unk10;
                int prev = r.unk10 - 1;
                next = fn_wrap(next, unk110.unk4);
                prev = fn_wrap(prev, unk110.unk4);
                Struct_80031DC8_Matrix b = unk110.unk0[next];
                Struct_80031DC8_Matrix a = unk110.unk0[prev];
                Struct_80007C74 to(b.unk30);
                to += fn_vec(b.unk0) * r.unk1C;
                Struct_80007C74 from(a.unk30);
                from += fn_vec(a.unk0) * r.unk1C;
                Struct_80007C74 pos(who->unk6C->unk10.unk30);
                Struct_80007C74 way = to - from;
                *dir = way;
                fn_normalize(dir);
                Struct_80007C74 offset = pos - from;
                Struct_80007C74 across = fn_cross(*dir, Struct_80007C74(0.0f, 1.0f, 0.0f));
                *side = fn_dot(across, offset);
                float t = fn_dot(*dir, offset) / sqrtf(way.fn_lengthSq());
                int after = fn_wrap(r.unk10 + 1, unk110.unk4);
                Struct_80031DC8_Matrix c = unk110.unk0[after];
                Struct_80007C74 here(b.unk30);
                here += fn_vec(b.unk0) * r.unk1C;
                Struct_80007C74 turn(c.unk30);
                turn += fn_vec(c.unk0) * r.unk1C;
                turn -= here;
                turn = fn_normalized(turn);
                *dir *= 1.0f - t;
                *dir += turn * t;
            }
        }
        return true;
    }
    return false;
}

// 0x8021201C
// Calls its script function name(who's script object)
void Struct_802103FC::fn_8021201C(const char* name, Struct_80021F3C* who) {
    Struct_8004729C* user = static_cast<Struct_8004729C*>(who->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (script != 0 &&
        gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)fn_object();
        if (user != 0) {
            gmCallScript::AddParamUser(user->fn_8004724C());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::End();
    }
}

// 0x802122DC
// Calls its script function name(who's script object, v)
void Struct_802103FC::fn_802122DC(const char* name, Struct_80021F3C* who, int v) {
    Struct_8004729C* user = static_cast<Struct_8004729C*>(who->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (script != 0 &&
        gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)fn_object();
        if (user != 0) {
            gmCallScript::AddParamUser(user->fn_8004724C());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::AddParamInt(v);
        gmCallScript::End();
    }
}

// 0x802125DC
// Calls its script function name(who's script object, t)
void Struct_802103FC::fn_802125DC(const char* name, Struct_80021F3C* who, float t) {
    Struct_8004729C* user = static_cast<Struct_8004729C*>(who->unk24);
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (script != 0 &&
        gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)fn_object();
        if (user != 0) {
            gmCallScript::AddParamUser(user->fn_8004724C());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::AddParamFloat(t);
        gmCallScript::End();
    }
}

// 0x802128E4
// FI_Manager_SetTrack(name, laps)
static int fn_802128E4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_802103FC* p = fn_raceDirector(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(track, 0);
    GM_CHECK_INT_PARAM(laps, 1);
    p->unk120 = laps;
    p->fn_802105FC(track);
    return GM_OK;
}

// 0x802129DC
// FI_Manager_GetPosition(object)
static int fn_802129DC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_802103FC* p = fn_raceDirector(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, who, 0);
    for (int i = 0; i < p->unk28; i++) {
        if (who == fn_getObject(p->unk30[i].unk0)) {
            a_thread->PushInt(p->unk30[i].unkC);
        }
    }
    return GM_OK;
}

// 0x80212B48
// FI_Manager_GetRaceDistance(object)
static int fn_80212B48(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_802103FC* p = fn_raceDirector(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, who, 0);
    for (int i = 0; i < p->unk28; i++) {
        if (who == fn_getObject(p->unk30[i].unk0)) {
            a_thread->PushFloat(p->unk30[i].unk20);
        }
    }
    return GM_OK;
}

static gmFunctionEntry lbl_8039F880[] = {
    { "FI_Manager_SetTrack", fn_802128E4 },
    { "FI_Manager_GetPosition", fn_802129DC },
    { "FI_Manager_GetRaceDistance", fn_80212B48 },
};

// 0x80212CB4
// Registers the race director's script functions
void fn_80212CB4(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_8039F880, sizeof(lbl_8039F880) / sizeof(lbl_8039F880[0]));
}

// 0x80212CFC
// Makes a racer's record, with a random offset from the nodes
Struct_80212CFC::Struct_80212CFC() {
    unk0 = static_cast<Struct_80021F3C*>(0);
    unk4 = 0;
    unk8 = 0;
    unkC = 0;
    unk10 = 0;
    unk14 = 0;
    unk1C = fn_pickLane();
    unk18 = fn_randRange(0.0f, 100.0f);
    unk20 = 0.0f;
    unk24 = 0.0f;
    unk28 = false;
}
