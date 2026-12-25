// Jellyfish Swish: The mode part of the jellyfish manager: it keeps the jellyfish the scripts
// register, lets the players catch them and flies the slung ones into the bins. With its scripts'
// functions. The file name and the names in it are made up.
// NON-MATCHING: 2 functions
#include "game/minigames/jellyfishfields/jellyfishswish/unk_80248828.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_80248AE4.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_8024A39C.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"

inline Struct_80007C74::Struct_80007C74() {}

// 0x80248AE4
Struct_80248AE4::~Struct_80248AE4() {
}

// Makes the manager's part from its data
// 0x80248B68
Struct_80248AE4* fn_80248B68(Struct_80248828* o, Struct_80248B68_Data* data) {
    Struct_80248AE4* p = (Struct_80248AE4*)fn_800959F4(sizeof(Struct_80248AE4), 0);
    new (p) Struct_80248AE4;
    p->unk3C = data->unk64;
    p->unk40 = data->unk68;
    p->unk44 = data->unk6C;
    p->unk48 = data->unk70;
    p->fn_vt10(o);
    fn_8024A240(lbl_804E6770);
    return p;
}

// Frees the jellyfish and itself
// 0x80248C64
void Struct_80248AE4::fn_vt0C() {
    while (unk4C.unk4 != 0) {
        Struct_80249CA4* j = unk4C.unk0[0];
        unk4C.fn_removeAt(0);
        delete j;
    }
    this->~Struct_80248AE4();
    fn_80095A24(this);
}

// 0x80248CF4
bool Struct_80248AE4::fn_vt14() {
    return true;
}

// Adds a player's bin
// 0x80248CFC
void Struct_80248AE4::fn_80248CFC(const Struct_80026CAC& h) {
    if (unk28 < 4) {
        unk2C[unk28].unk0 = h;
        unk28++;
    }
}

// 0x80248D28
void Struct_80248AE4::fn_vt2C(float dt) {
    fn_80248D48(dt);
}

// Flies the slung jellyfish along an arc to their bins, and takes out the gone ones
// 0x80248D48
void Struct_80248AE4::fn_80248D48(float dt) {
    for (int i = 0; i < (int)unk4C.unk4; i++) {
        Struct_80249CA4* j = unk4C[i];
        Struct_80021F3C* fish = fn_getObject(j->unk0);
        if (fish != 0) {
            if (j->unkC == 2 && fish->fn_80022E30()->fn_parent() == 0) {
                j->unk10 -= dt;
                bool done = false;
                if (j->unk10 < 0.0) {
                    done = true;
                    j->unk10 = 0.0f;
                }
                Struct_80031DC8_Matrix m = fish->unk6C->unk10;
                float a = 1.0f - j->unk10 / j->unk14;
                Struct_80007C74 pos = j->unk28 * a + j->unk1C * (1.0f - a);
                pos.y += j->unk18 * sinf(3.1415927f * a);
                m.unk30.x = pos.x;
                m.unk30.y = pos.y;
                m.unk30.z = pos.z;
                m.unkC &= ~0x20000;
                RwFrameTransform(fish->unk6C, &m, 0);
                if (done) {
                    fn_802497BC(fish, "OnBinned");
                    fn_802494BC("OnBinned", fn_getObject(j->unk4), j->unk8);
                    j->unkC = 3;
                }
            }
        } else {
            unk4C.fn_removeAt(i);
            i--;
            delete j;
        }
    }
}

// Catches the swimming jellyfish within radius of pos
// 0x8024904C
void Struct_80248AE4::fn_8024904C(float radius, const Struct_80007C74* pos,
                                  Struct_80021F3C* catcher) {
    // NON-MATCHING: first draft
    for (int i = 0; i < unk4C.unk4; i++) {
        Struct_80249CA4* j = unk4C.unk0[i];
        if (j->unkC == 0) {
            Struct_80021F3C* fish = fn_getObject(j->unk0);
            if (fish != 0) {
                Struct_80007C74 d(fish->unk6C->unk10.unk30.x - pos->x,
                                  fish->unk6C->unk10.unk30.y - pos->y, 0.0f);
                if (sqrtf(d.fn_lengthSq()) < radius) {
                    j->unkC = 1;
                    j->unk4 = catcher;
                    fn_802499E8(fish, "OnCaught", catcher);
                }
            }
        }
    }
}

// Whether o holds a jellyfish
// 0x80249238
bool Struct_80248AE4::fn_80249238(Struct_80021F3C* o) {
    for (int i = 0; i < unk4C.unk4; i++) {
        Struct_80249CA4* j = unk4C.unk0[i];
        if (j->unkC == 1 && fn_getObject(j->unk4) == o) {
            return true;
        }
    }
    return false;
}

// Tells the jellyfish o holds that they've been slung
// 0x802492B0
void Struct_80248AE4::fn_802492B0(Struct_80021F3C* o) {
    for (int i = 0; i < unk4C.unk4; i++) {
        Struct_80249CA4* j = unk4C.unk0[i];
        if (j->unkC == 1 && fn_getObject(j->unk4) == o) {
            fn_802499E8(j->unk0.fn_get(), "OnSlung", o);
        }
    }
}

// A swimming jellyfish, the first from a random place in the list
// 0x802493A0
Struct_80021F3C* Struct_80248AE4::fn_802493A0() {
    // NON-MATCHING: first draft
    unsigned int n = unk4C.unk4;
    Struct_80021F3C* fish = 0;
    if (n != 0) {
        unsigned int start = (unsigned int)rand() % n;
        for (unsigned int i = 0; i < unk4C.unk4; i++) {
            Struct_80249CA4* j = unk4C.unk0[(start + i) % unk4C.unk4];
            if (j->unkC == 0) {
                fish = fn_getObject(j->unk0);
                break;
            }
        }
    }
    return fish;
}

// Whether a jellyfish is swimming
// 0x80249478
bool Struct_80248AE4::fn_80249478(Struct_80021F3C* o) {
    bool found = false;
    for (int i = 0; i < unk4C.unk4; i++) {
        if (unk4C.unk0[i]->unkC == 0) {
            found = true;
            break;
        }
    }
    return found;
}

// Calls the manager's script function with a player and a score
// 0x802494BC
void Struct_80248AE4::fn_802494BC(const char* name, Struct_80021F3C* catcher, int score) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    Struct_8004729C* other = static_cast<Struct_8004729C*>(catcher->unk24);
    if (script != 0 &&
        gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        if (other != 0) {
            gmCallScript::AddParamUser(other->fn_8004724C());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::AddParamInt(score);
        gmCallScript::End();
    }
}

// Calls a jellyfish's script function
// 0x802497BC
void Struct_80248AE4::fn_802497BC(Struct_80021F3C* o, const char* name) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 &&
        gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// Calls a jellyfish's script function with a player
// 0x802499E8
void Struct_80248AE4::fn_802499E8(Struct_80021F3C* o, const char* name,
                                  Struct_80021F3C* catcher) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    Struct_8004729C* other = static_cast<Struct_8004729C*>(catcher->unk24);
    if (script != 0 &&
        gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        if (other != 0) {
            gmCallScript::AddParamUser(other->fn_8004724C());
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::End();
    }
}

// The manager's part of an object of type 0x7D (0 if it isn't one)
inline Struct_80248AE4* fn_manager(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x7DU) {
        return 0;
    }
    return static_cast<Struct_80248AE4*>(o->unk34);
}

// Yoink_Manager_RegisterJellyFish(jellyFish, score)
// 0x80249CA4
int fn_80249CA4(gmThread* a_thread) {
    Struct_80248AE4* part = fn_manager(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, fish, 0);
    GM_CHECK_INT_PARAM(score, 1);
    Struct_80249CA4* j = new Struct_80249CA4;
    j->unk0 = fish;
    j->unk8 = score;
    part->unk4C.fn_80009A94(j);
    return GM_OK;
}

// Yoink_Manager_UnregisterJellyFish(jellyFish)
// 0x80249E54
int fn_80249E54(gmThread* a_thread) {
    Struct_80248AE4* part = fn_manager(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, fish, 0);
    for (int i = 0; i < part->unk4C.unk4; i++) {
        if (fn_getObject(part->unk4C.unk0[i]->unk0) == fish) {
            Struct_80249CA4* j = part->unk4C[i];
            part->unk4C.fn_removeAt(i);
            delete j;
            break;
        }
    }
    return GM_OK;
}

// Yoink_Manager_SetBinTarget(jellyFish, binName): slings it to the named object
// 0x80249FD4
int fn_80249FD4(gmThread* a_thread) {
    Struct_80248AE4* part = fn_manager(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, fish, 0);
    GM_CHECK_STRING_PARAM(name, 1);
    for (int i = 0; i < part->unk4C.unk4; i++) {
        if (fn_getObject(part->unk4C.unk0[i]->unk0) == fish) {
            Struct_80249CA4* j = part->unk4C.unk0[i];
            j->unkC = 2;
            RwFrame* frame = fish->unk6C;
            j->unk1C.x = frame->unk10.unk30.x;
            j->unk1C.y = frame->unk10.unk30.y;
            j->unk1C.z = frame->unk10.unk30.z;
            j->unk10 = 0.0f;
            Struct_80021F3C* target = fish->unk50->fn_8005E4E0(name);
            if (target != 0) {
                RwFrame* bin = target->unk6C;
                j->unk28.x = bin->unk10.unk30.x;
                j->unk28.y = bin->unk10.unk30.y;
                j->unk28.z = bin->unk10.unk30.z;
            }
            j->unk10 = j->unk14 = fn_randRange(part->unk3C - part->unk40, part->unk3C + part->unk40);
            j->unk18 = fn_randRange(part->unk44 - part->unk48, part->unk44 + part->unk48);
            break;
        }
    }
    return GM_OK;
}

gmFunctionEntry lbl_803A04A8[] = {
    { "Yoink_Manager_RegisterJellyFish", fn_80249CA4 },
    { "Yoink_Manager_UnregisterJellyFish", fn_80249E54 },
    { "Yoink_Manager_SetBinTarget", fn_80249FD4 },
};

// Registers the manager's script functions
// 0x8024A240
void fn_8024A240(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A04A8, 3);
}

// 0x8024A360
Struct_8024A360::Struct_8024A360() {
    unk0 = static_cast<Struct_80021F3C*>(0);
}
