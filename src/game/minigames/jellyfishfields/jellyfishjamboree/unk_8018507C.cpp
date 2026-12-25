// Jellyfish Jamboree: The jellyfish manager's part: it keeps the zones the jellyfish may be in,
// starts dances between jellyfish, tells them how near the characters are, runs the techno beat box
// and makes jellyfish for the scripts. The file name and the names in it are made up.
// NON-MATCHING: 3 functions
#include "game/objects/unk_800DC2D4.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8018507C.h"
#include "game/system/unk_800DA790.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_801935E8.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017B4CC.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"
#include "game/system/unk_800CB2A0.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/unk_ids.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80190E74.h"
#include "engine/math/unk_80007C74.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/world/unk_8006E550.h"
#include "engine/math/unk_8009D3A8.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>
#include "engine/input/unk_8006FB30.h"
#include "engine/system/unk_80020014.h"
#include "engine/physics/unk_800122D4.h"
#include "gmCallScript.h"

// The default constructor is inlined in this file (unk_80007BC8.cpp has the copy that's linked)
inline Struct_80007C74::Struct_80007C74() {}

// Call the script function name of o, if it has one, with the given parameter

// 0x80186CB0
inline void fn_80186CB0(const Struct_80021F3C* o, const char* name, const float& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamFloat(a);
        gmCallScript::End();
    }
}

// 0x80186F1C
inline void fn_80186F1C(const Struct_80021F3C* o, const char* name, const bool& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x8018507C
Struct_8018507C::~Struct_8018507C() {
    // Goes through the zones, but does nothing with them
    for (Struct_8018507C_Node* n = unk28.unk0; n != 0; n = n->unk8) {
    }
}

// The factory inlines it (it has no address of its own)
inline Struct_8018507C::Struct_8018507C() : Struct_8002CE84(0, 4, 0), unk50(false) {
    unk30 = false;
    unk34 = 0.0f;
    unk38 = false;
    unk3C = lbl_804C0F60;
    unk48 = -1;
}

// 0x8018514C
Struct_8018507C* fn_8018514C(Struct_80021F3C* o, Struct_80022270* data) {
    // NON-MATCHING: first draft
    Struct_8018507C* part = new (fn_800959F4(sizeof(Struct_8018507C), 0)) Struct_8018507C;
    part->fn_vt10(o);
    fn_80186C60(lbl_804E6770);
    return part;
}

// 0x8018522C
void Struct_8018507C::fn_vt0C() {
    this->~Struct_8018507C();
    fn_80095A24(this);
}

// Goes to the next zone in the list
static inline void fn_next(Struct_8018507C_Node*& n) {
    if (n != 0) {
        n = n->unk8;
    }
}

// 0x80185270
void Struct_8018507C::fn_80185270(const Struct_80026CAC& h, bool add) {
    if (add) {
        Struct_8018507C_Node* n =
            new (fn_800959F4(sizeof(Struct_8018507C_Node), 0)) Struct_8018507C_Node;
        n->unk0 = h;
        unk28.fn_add(n);
    } else {
        for (Struct_8018507C_Node* n = unk28.unk0; n != 0; fn_next(n)) {
            if (n->unk0 == h) {
                unk28.fn_remove(n);
                break;
            }
        }
    }
}

// 0x8018539C
void Struct_8018507C::fn_vt2C(float dt) {
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50);
    if (world != 0) {
        unk50 = false;
        bool idle = true;
        if (unk38) {
            fn_80185558(dt);
            idle = false;
        }
        fn_80186CB0(Struct_80023F8C::unk4, "OnUpdate", dt);
        unk34 += dt;
        if (unk34 > 0.5f) {
            unk34 = 0.0f;
            if (idle) {
                fn_8018555C();
            }
        }
        if (unk38) {
            fn_80186CB0(Struct_80023F8C::unk4, "OnBeatBoxUpdate", dt);
        }
        unk54.fn_resize(0);
        for (unsigned int i = 0; i < world->unk19C.unk4; i++) {
            Struct_80021F3C* o = fn_lookUp(fn_item(world->unk19C, i));
            if (o != 0 && fn_8017BA3C(o)->unk54 == 7) {
                unk54.fn_80009A94(o->unk58);
            }
        }
    }
}

// 0x80185558
void Struct_8018507C::fn_80185558(float dt) {
}

// 0x8018555C
void Struct_8018507C::fn_8018555C() {
    // NON-MATCHING: first draft
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(Struct_80023F8C::unk4->unk50);
    if (world == 0) {
        return;
    }
    for (unsigned int i = 0; i < world->unk19C.unk4; i++) {
        Struct_80021F3C* a = fn_lookUp(fn_item(world->unk19C, i));
        if (a != 0) {
            float x = a->unk6C->unk10.unk30.x;
            float z = a->unk6C->unk10.unk30.z;
            for (int j = 0; j < world->unk18C.unk4; j++) {
                if (fn_item(world->unk18C, j).unk0 == 0) {
                    continue;
                }
                Struct_80021F3C* p = fn_lookUp(fn_item(world->unk18C, j));
                if (p != 0) {
                    float dx = x - p->unk6C->unk10.unk30.x;
                    float dz = z - p->unk6C->unk10.unk30.z;
                    fn_8017BA3C(a)->fn_80183844(dx * dx + dz * dz, p);
                }
            }
            if (fn_8017BA3C(a)->fn_80182B98()) {
                for (unsigned int k = i + 1; k < world->unk19C.unk4; k++) {
                    Struct_80021F3C* b = fn_lookUp(fn_item(world->unk19C, k));
                    if (b != 0 && fn_8017BA3C(b)->fn_80182B98()) {
                        float dx = x - b->unk6C->unk10.unk30.x;
                        float dz = z - b->unk6C->unk10.unk30.z;
                        if (dx * dx + dz * dz <= fn_8017BA3C(a)->fn_80182B10()) {
                            fn_8017BA3C(a)->fn_80182B48(b);
                            fn_8017BA3C(b)->fn_80182B48(a);
                            break;
                        }
                    }
                }
            }
        }
    }
}

// 0x801857F4
bool Struct_8018507C::fn_vt14() {
    return true;
}

// 0x801857FC
void Struct_8018507C::fn_vt18() {
}

// 0x80185800
void Struct_8018507C::fn_80185800(bool active, Struct_80021F3C* o) {
    if (!active || !unk38) {
        unk38 = active;
        unk3C = fn_posOf(o);
        fn_80186F1C(Struct_80023F8C::unk4, "OnBeatBoxActive", active);
        if (!active) {
            Struct_8010BFDC* view = lbl_804E6A20->unk4;
            RwRGBAReal colour;
            colour.red = 0.0f;
            colour.green = 0.0f;
            colour.blue = 0.0f;
            colour.alpha = 0.0f;
            fn_8010CC1C(view, 0.0f, &colour, 0);
        }
    }
}

// 0x801858A0
bool Struct_8018507C::fn_801858A0(Struct_80007C74* pos) {
    if (unk38) {
        if (pos != 0) {
            *pos = unk3C;
        }
        return true;
    }
    return false;
}

// 0x801858DC
bool Struct_8018507C::fn_801858DC(const Struct_80007C74* p, Struct_80187194* catcher) {
    for (Struct_8018507C_Node* n = unk28.unk0; n != 0; fn_next(n)) {
        Struct_80021F3C* o = fn_lookUp(n->unk0);
        if (o != 0 && fn_whirlpool(o) != 0) {
            float r = catcher != 0 ? 0.3f + fn_whirlpool(o)->fn_80191BE4(catcher)
                                   : fn_whirlpool(o)->fn_80191B70();
            if (fn_distance(*p, fn_posOf(o)) <= r) {
                return true;
            }
        }
    }
    return fn_8019C608(Struct_80023F8C::unk4, p->x, p->z, 0.0f) > 0.15f;
}

// 0x80185B14
Struct_80007C74 Struct_8018507C::fn_80185B14(float radius, Struct_80187194* catcher, Struct_80007C74 from,
                                             Struct_80007C74 to, bool checkZones, bool* hit) {
    // NON-MATCHING: first draft
    from.y = 0.15f;
    to.y = 0.15f;
    if (hit != 0) {
        *hit = false;
    }
    Struct_80007C74 end = to;
    Struct_80007C74 dir = end - from;
    fn_normalize(dir);
    if (checkZones) {
        for (Struct_8018507C_Node* n = unk28.unk0; n != 0; fn_next(n)) {
            Struct_80021F3C* o = fn_lookUp(n->unk0);
            if (o != 0 && fn_whirlpool(o) != 0) {
                float reach = 0.3f + fn_whirlpool(o)->fn_80191BE4(catcher);
                Struct_80007C74 c = fn_posOf(o);
                if (fn_distance(from, c) <= reach) {
                    if (hit != 0) {
                        *hit = true;
                    }
                    return from;
                }
                float t = 0.0f;
                if (fn_800131B0(reach, reinterpret_cast<const Struct_800059D4*>(&c),
                                reinterpret_cast<const Struct_800059D4*>(&from),
                                reinterpret_cast<const Struct_800059D4*>(&dir), &t) &&
                    t > 0.0f) {
                    if (t < fn_distance(to, from)) {
                        if (hit != 0) {
                            *hit = true;
                        }
                        Struct_80007C74 q = from;
                        q += dir * t;
                        if (fn_distance(q, from) < fn_distance(end, from)) {
                            end = q;
                        }
                    }
                }
            }
        }
    }
    Struct_800146B8* collision = static_cast<Struct_800CB2A0*>(lbl_804E67C8)->unk58;
    if (collision->fn_80014B50(radius, &from, 0x100,
                               (unsigned int)Struct_80023F8C::unk4->unk60[0])) {
        if (hit != 0) {
            *hit = true;
        }
        return from;
    }
    Struct_8000A870 h;
    if (collision->fn_80015144(radius, &from, &to, &h, 0x100,
                               (unsigned int)Struct_80023F8C::unk4->unk60[0])) {
        if (hit != 0) {
            *hit = true;
        }
        if (fn_distance(h.unkC, from) < fn_distance(end, from)) {
            end = h.unkC;
        }
    }
    return end;
}

// Makes a jellyfish of the given kind at pos (0 if it can't)
inline Struct_80021F3C* Struct_8018507C::fn_createJellyfish(const Struct_80007C74& pos, int kind) {
    if (Struct_80023F8C::unk4->unk60[0] != 0) {
        const char* room = Struct_80023F8C::unk4->unk60[0]->unk2C->unk8;
        const char* none = "TMP_jellyfish";
        const char* name = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24)
                               ->fn_800476D4("m_jellyfishTemplateName", none);
        if (kind >= 0 && kind < 3 && room != 0 && name != 0) {
            Struct_80021F3C* j = Struct_80023F8C::unk4->unk50->fn_vt48(name, 0, room, true);
            if (j != 0) {
                fn_8017B688(j, kind);
                if (Struct_80023F8C::unk4->unk50 != 0 && Struct_80023F8C::unk4->unk60[0] != 0) {
                    Struct_80104D88_Matrix m = fn_matrix(j);
                    m.unk0.unk30.x = pos.x;
                    m.unk0.unk30.y = pos.y;
                    m.unk0.unk30.z = pos.z;
                    Struct_80023F8C::unk4->unk50->fn_8005F8B8(j, Struct_80023F8C::unk4->unk60[0],
                                                              &m.unk0);
                }
                return j;
            }
        }
    }
    return 0;
}

// The manager part of the thread's object (0 if it isn't a manager's object)
static inline Struct_8018507C* fn_thisManager(gmThread* a_thread) {
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x55u) {
        return 0;
    }
    return static_cast<Struct_8018507C*>(o->unk34);
}

// 0x801865B8
// JJ_CreateJellyfish(position, target, kind): makes a jellyfish and sends it to the target
int fn_801865B8(gmThread* a_thread) {
    Struct_8018507C* part = fn_thisManager(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_USER_PARAM(const Struct_80007C74*, GM_VECTOR3, pos, 0);
    GM_CHECK_USER_PARAM(const Struct_80007C74*, GM_VECTOR3, target, 1);
    GM_CHECK_INT_PARAM(kind, 2);
    Struct_80021F3C* j = part->fn_createJellyfish(*pos, kind);
    Struct_800DC534* mover = static_cast<Struct_800DC534*>(j->unk28);
    if (mover != 0) {
        mover->fn_vt54(1);
        mover->fn_vt64(0x400);
        mover->fn_vt84(target);
    }
    if (j != 0 && j->unk24 != 0 &&
        static_cast<Struct_8004729C*>(j->unk24)->fn_8004724C() != 0) {
        a_thread->PushUser(static_cast<Struct_8004729C*>(j->unk24)->fn_8004724C());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801868E8
// JJ_GetJellyfishCount()
int fn_801868E8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8018507C* part = fn_thisManager(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    Struct_800CB2A0* world =
        static_cast<Struct_800CB2A0*>(part->Struct_80023F8C::unk4->unk50);
    if (world == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(world->unk19C.unk4);
    return GM_OK;
}

// 0x801869E0
// JJ_GetJellyfish(i): the script's view of the i'th jellyfish
int fn_801869E0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    Struct_8018507C* part = fn_thisManager(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    Struct_800CB2A0* world =
        static_cast<Struct_800CB2A0*>(part->Struct_80023F8C::unk4->unk50);
    if (world == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* o = 0;
    if (i >= 0 && i < (int)world->unk19C.unk4) {
        Struct_80026CAC h = fn_item(world->unk19C, i);
        o = fn_getObject(h);
    }
    if (o != 0) {
        a_thread->PushUser(static_cast<Struct_8004729C*>(o->unk24)->fn_8004724C());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80186B7C
// JJ_Manager_SetScriptedState(on): stops the jellyfish
int fn_80186B7C(gmThread* a_thread) {
    Struct_8018507C* part = fn_thisManager(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    part->unk30 = on != 0;
    return GM_OK;
}

// The manager's script functions
gmFunctionEntry lbl_8039D640[] = {
    {"JJ_CreateJellyfish", fn_801865B8},
    {"JJ_GetJellyfishCount", fn_801868E8},
    {"JJ_GetJellyfish", fn_801869E0},
    {"JJ_Manager_SetScriptedState", fn_80186B7C},
};

// 0x80186C60
void fn_80186C60(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_8039D640, 4);
}
