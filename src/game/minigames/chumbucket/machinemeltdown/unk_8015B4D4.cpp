// Machine Meltdown: The machines' part: a machine has an efficiency that drops while the object it
// needs isn't working or when it hasn't been repaired for some time, and that blends three
// animations; it tells its object's script when it stops and starts. The script's functions
// (MM_Machine_...) read and change its efficiency, repair and decay. Also a character's destructor
// and the helpers that call an object's script functions with other objects, vectors and numbers.
// The file name and the names in it are made up.
// NON-MATCHING: 3 functions
#include "game/minigames/chumbucket/machinemeltdown/unk_8015B4D4.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/files/unk_80097604.h"
#include "engine/memory/unk_8009597C.h"
#include "game/players/unk_800BE874.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_8016A718.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <new>

// 0x8015B4D4
Struct_8015B4D4::~Struct_8015B4D4() {
}

// 0x8015B53C
// Makes the machine part for o from data: how well it works to start with and how fast it wears
// out, the names of the objects it works with, and the curve its efficiency is shown through
Struct_8015B4D4* fn_8015B53C(Struct_80021F3C* o, Struct_8015B53C_Data* data) {
    // NON-MATCHING: first draft
    Struct_8015B4D4* m = (Struct_8015B4D4*)fn_800959F4(sizeof(Struct_8015B4D4), 0);
    new (m) Struct_8015B4D4;
    m->fn_vt10(o);
    fn_80126E24(m, data);
    m->unk1A8 = data->unk84;
    m->unk1AC = data->unk88;
    m->unk1C0 = data->unk80;
    m->unk1CC = data->unk7C;
    m->unk1D4 = data->unk7C;
    m->unk1B0 = data->unk8C;
    m->unk1B4 = data->unk90;
    m->unk1C4 = 0;
    if (o->unk50->unk14 != 0) {
        const char* curve = data->unk94;
        if (curve != 0 && *curve != 0) {
            m->unk1C4 = static_cast<Struct_8002A578*>(fn_80097834(curve));
        }
    }
    fn_8015C3CC(lbl_804E6770);
    return m;
}

// 0x8015B6D0
// Releases it
void Struct_8015B4D4::fn_vt0C() {
    this->~Struct_8015B4D4();
    fn_80095A24(this);
}

// 0x8015B714
// Switches it on: finds the objects it works with by their names
bool Struct_8015B4D4::fn_vt14() {
    Struct_80126BF0::fn_vt14();
    Struct_80021F3C* a = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1A8);
    Struct_8016A718* part = 0;
    if (a != 0 && a->fn_vt44() == 0x4F) {
        part = static_cast<Struct_8016A718*>(a->unk34);
        part->fn_8016AA00(Struct_80023F8C::unk4);
    }
    Struct_80021F3C* b = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1AC);
    if (b != 0) {
        unk1A4 = b;
        if (b == Struct_80023F8C::unk4) {
            unk1A4 = 0;
            if (part != 0) {
                part->fn_8016AA6C(Struct_80023F8C::unk4);
            }
        }
    }
    Struct_80021F3C* c = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1B0);
    if (c != 0) {
        unk1B8 = c;
    }
    Struct_80021F3C* d = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk1B4);
    if (d != 0) {
        unk1BC = d;
    }
    return true;
}

// 0x8015B830
// Does nothing
void Struct_8015B4D4::fn_vt18() {
}

// 0x8015B834
// Wears the machine out, and blends its animations by how well it works. It stops when the machine
// it takes its work from has stopped, or once it has gone unrepaired and decayed away; it tells its
// script when it stops and when it starts again
void Struct_8015B4D4::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    bool stopped = false;
    Struct_80021F3C* source = fn_getObject(unk1A4);
    if (source != 0 && source->fn_vt44() == 0x47 &&
        static_cast<Struct_8015B4D4*>(source->unk34)->unk1CC < 0.000001f) {
        stopped = true;
    }
    if (unk1D8 >= 0.0f) {
        unk1D8 = unk1D8 - dt;
    }
    if (!stopped) {
        if (unk1D8 < 0.0f) {
            unk1CC = unk1CC - unk1C0 * dt;
        }
        if (unk1CC < 0.0f) {
            unk1CC = 0.0f;
            stopped = true;
        }
    }
    if (unk1CC < 0.000001f) {
        if (unk1C8 >= 0.000001f) {
            fn_8015BB08(this, "OnStop");
        }
    }
    if (unk1CC >= 0.000001f && unk1C8 < 0.000001f) {
        fn_8015BB08(this, "OnStart");
    }
    unk1C8 = unk1CC;
    unk1D4 = unk1D4 + (unk1CC - unk1D4) * (2.0f * dt);
    unk34.fn_8001CE00(Struct_80023F8C::unk4->unk30);
    float v = unk1D4;
    if (unk1C4 != 0) {
        if (v > 0.99f) {
            v = 0.99f;
        } else if (v < 0.01f) {
            v = 0.01f;
        }
        v = unk1C4->fn_8002A578(1.0f - v);
    }
    float w = v;
    if (w < 0.01f) {
        w = 0.01f;
    }
    float u = 1.0f - v;
    unk10C[0].unkC = w;
    if (u < 0.01f) {
        u = 0.01f;
    }
    unk10C[1].unkC = u;
    unk34.fn_8001CE54();
    float phase = unk10C[0].unk4 != 0 ? unk10C[0].unk4->fn_phase() : 0.0f;
    if (unk10C[1].unk4 != 0) {
        unk10C[1].unk4->fn_setPhase(phase);
    }
    if (stopped) {
        if (unk34.unkD4 > 0.0f) {
            float s = unk34.unkD4 - dt;
            if (s < 0.0f) {
                s = 0.0f;
            }
            unk34.fn_8001D71C(s);
        }
    } else {
        if (unk34.unkD4 < 1.0f) {
            float s = unk34.unkD4 + dt;
            if (s > 1.0f) {
                s = 1.0f;
            }
            unk34.fn_8001D71C(s);
        }
    }
}

// 0x8015BB08
// Calls the script function name of the machine's object's script, with the object as this
void fn_8015BB08(Struct_8015B4D4* m, const char* name) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = m->Struct_80023F8C::unk4;
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script == 0) {
        return;
    }
    if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)o;
        gmCallScript::End();
    }
}

// The machine part of the object a script function is called on (0 if it isn't a machine)
static inline Struct_8015B4D4* fn_getMachine(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x47) {
        return 0;
    }
    return static_cast<Struct_8015B4D4*>(o->unk34);
}

// 0x8015BD38
// MM_Machine_GetEfficiency(): how well it works (0 to 1)
int fn_8015BD38(gmThread* a_thread) {
    Struct_8015B4D4* m = fn_getMachine(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(m->unk1CC);
    return GM_OK;
}

// 0x8015BE04
// MM_Machine_GetDisplayEfficiency(): how well it works, as it's shown (through its curve)
int fn_8015BE04(gmThread* a_thread) {
    Struct_8015B4D4* m = fn_getMachine(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    float v = m->unk1D4;
    if (m->unk1C4 != 0) {
        if (v > 0.99) {
            v = 0.99f;
        } else if (v < 0.01) {
            v = 0.01f;
        }
        v = m->unk1C4->fn_8002A578(1.0f - v);
    }
    a_thread->PushFloat(v);
    return GM_OK;
}

// 0x8015BF0C
// MM_Machine_GetRepair(): the repair it's been given and not applied yet
int fn_8015BF0C(gmThread* a_thread) {
    Struct_8015B4D4* m = fn_getMachine(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(m->unk1D0);
    return GM_OK;
}

// 0x8015BFD8
// MM_Machine_AddRepair(amount): gives it more repair (between -1 and 1 in all)
int fn_8015BFD8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(amount, 0);
    Struct_8015B4D4* m = fn_getMachine(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    m->unk1D0 = m->unk1D0 + amount;
    if (m->unk1D0 > 1.0f) {
        m->unk1D0 = 1.0f;
    } else if (m->unk1D0 < -1.0f) {
        m->unk1D0 = -1.0f;
    }
    return GM_OK;
}

// 0x8015C114
// MM_Machine_ApplyRepair(): adds the repair to its efficiency, and starts the time before it wears
// out again if it's full
int fn_8015C114(gmThread* a_thread) {
    Struct_8015B4D4* m = fn_getMachine(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    m->unk1CC = m->unk1CC + m->unk1D0;
    m->unk1D0 = 0.0f;
    if (m->unk1CC > 1.0f) {
        m->unk1CC = 1.0f;
        m->unk1D8 = 1.0f;
    } else if (m->unk1CC < 0.0f) {
        m->unk1CC = 0.0f;
    }
    return GM_OK;
}

// 0x8015C1E0
// MM_Machine_GetDecayRate(): how fast it wears out
int fn_8015C1E0(gmThread* a_thread) {
    Struct_8015B4D4* m = fn_getMachine(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(m->unk1C0);
    return GM_OK;
}

// 0x8015C2AC
// MM_Machine_SetDecayRate(rate): sets how fast it wears out (at least 0)
int fn_8015C2AC(gmThread* a_thread) {
    Struct_8015B4D4* m = fn_getMachine(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(rate, 0);
    if (rate < 0.0f) {
        rate = 0.0f;
    }
    m->unk1C0 = rate;
    return GM_OK;
}

gmFunctionEntry lbl_8039CBD8[] = {
    {"MM_Machine_GetEfficiency", fn_8015BD38},
    {"MM_Machine_GetDisplayEfficiency", fn_8015BE04},
    {"MM_Machine_GetRepair", fn_8015BF0C},
    {"MM_Machine_AddRepair", fn_8015BFD8},
    {"MM_Machine_ApplyRepair", fn_8015C114},
    {"MM_Machine_GetDecayRate", fn_8015C1E0},
    {"MM_Machine_SetDecayRate", fn_8015C2AC},
};

// 0x8015C3CC
// Gives the machine functions to the scripts
void fn_8015C3CC(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039CBD8, sizeof(lbl_8039CBD8) / sizeof(lbl_8039CBD8[0]));
}
