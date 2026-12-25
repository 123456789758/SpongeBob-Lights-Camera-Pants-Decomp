// Machine Meltdown: The manager (type 0x4F's part): it keeps the machines, which of them is the
// main one (the one the others need), and the two players who repair them. It finds the machine
// that needs repairing the most, and tells the scripts how efficient the machines are. The file
// name and the names in it are made up.
// NON-MATCHING: 5 functions
#include "game/minigames/chumbucket/machinemeltdown/unk_8016A718.h"
#include "game/minigames/krustykrab/orderup/unk_80165F14.h"
#include "game/minigames/chumbucket/machinemeltdown/unk_8015B4D4.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include "engine/objects/parts/unk_800446B4.h"

extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

// The machines' manager of the object a script's function was called on (0 if it isn't one)
static inline Struct_8016A718* fn_manager(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x4F) {
        return 0;
    }
    return static_cast<Struct_8016A718*>(o->unk34);
}

// The machine's part of o, which is a machine (type 0x47)
static inline Struct_8015B4D4* fn_machine(Struct_80021F3C* o) {
    return reinterpret_cast<Struct_8015B4D4*>(o->unk34);
}

// The machines' manager's scripts' functions (registered by fn_8016B2D4)
gmFunctionEntry lbl_8039D030[] = {
    {"MM_Manager_GetEfficiency", fn_8016AEA4},
    {"MM_Manager_GetPlayer", fn_8016B160},
};

// 0x8016A718
Struct_8016A718::~Struct_8016A718() {
}

// 0x8016A79C
// Makes the machines' manager for o
Struct_8016A718* fn_8016A79C(Struct_80021F3C* o, Struct_80022270* data) {
    // NON-MATCHING: first draft
    Struct_8016A718* m = (Struct_8016A718*)fn_800959F4(sizeof(Struct_8016A718), 0);
    new (m) Struct_8016A718;
    m->fn_vt10(o);
    fn_8016B2D4(lbl_804E6770);
    return m;
}

// 0x8016A8C4
// Releases it
void Struct_8016A718::fn_vt0C() {
    this->~Struct_8016A718();
    fn_80095A24(this);
}

// 0x8016A908
// Steps it on by dt: every ten seconds or so, if there are two players, they swap places (unless
// the main machine is the one that needs repairing the most)
void Struct_8016A718::fn_vt2C(float dt) {
    unk48 -= dt;
    if (unk48 < 0.0f) {
        unk48 += 10.0f;
        if (unk44 > 1) {
            bool swap = true;
            if (unk38 >= 0) {
                Struct_80021F3C* current = fn_getObject(unk28.unk0[unk38]);
                if (current != 0 && current == fn_8016ABD8(1.0f, -1.0f)) {
                    swap = false;
                }
            }
            if (swap) {
                Struct_80026CAC t = unk3C[0];
                unk3C[0] = unk3C[1];
                unk3C[1] = t;
            }
        }
    }
}

// 0x8016AA00
// Adds a machine
void Struct_8016A718::fn_8016AA00(Struct_80021F3C* o) {
    Struct_80026CAC h(o);
    unk28.fn_80009A94(h);
}

// 0x8016AA6C
// Makes o the main machine
void Struct_8016A718::fn_8016AA6C(Struct_80021F3C* o) {
    for (unsigned int i = 0; i < unk28.unk4; i++) {
        if (fn_getObject(unk28.unk0[i]) == o) {
            unk38 = i;
        }
    }
}

// 0x8016AAD8
// Adds a player (there can be two)
void Struct_8016A718::fn_8016AAD8(Struct_80021F3C* o) {
    if (unk44 <= 1) {
        unk3C[unk44] = o;
        unk44++;
    }
}

// 0x8016AB28
// The first player, or the second if o is the first
Struct_80021F3C* Struct_8016A718::fn_8016AB28(Struct_80021F3C* o) {
    Struct_80021F3C* first = fn_getObject(unk3C[0]);
    if (first != o) {
        return first;
    }
    return fn_getObject(unk3C[1]);
}

// 0x8016AB94
// Whether o is the first player
bool Struct_8016A718::fn_8016AB94(Struct_80021F3C* o) {
    return fn_getObject(unk3C[0]) == o;
}

// 0x8016ABD8
// The least efficient machine whose efficiency is between low and high (the main one is taken to
// have a little less)
Struct_80021F3C* Struct_8016A718::fn_8016ABD8(float high, float low) {
    // NON-MATCHING: first draft
    Struct_80021F3C* result = 0;
    for (unsigned int i = 0; i < unk28.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(unk28.unk0[i]);
        if (o != 0 && o->fn_vt44() == 0x47) {
            Struct_8015B4D4* machine = fn_machine(o);
            float efficiency = machine->unk1CC;
            if ((int)i == unk38) {
                efficiency -= 0.05f;
            }
            if (efficiency < high && efficiency > low) {
                high = efficiency;
                result = o;
            }
        }
    }
    return result;
}

// 0x8016ACE4
// The same, but only for machines whose place is by from (closer than dist along the x axis), or
// the main one when it has stopped
Struct_80021F3C* Struct_8016A718::fn_8016ACE4(Struct_80021F3C* from, float high, float low, float dist) {
    // NON-MATCHING: first draft
    float x = from->unk6C->unk10.unk30.x;
    Struct_80021F3C* result = 0;
    for (unsigned int i = 0; i < unk28.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(unk28.unk0[i]);
        if (o != 0 && o->fn_vt44() == 0x47) {
            Struct_8015B4D4* machine = fn_machine(o);
            float efficiency = machine->unk1CC;
            if ((int)i == unk38) {
                efficiency -= 0.05f;
            }
            if (efficiency < high && efficiency > low) {
                bool near = false;
                Struct_80021F3C* by = fn_getObject(machine->unk1B8);
                if (by != 0 && fabsf(by->unk6C->unk10.unk30.x - x) < dist) {
                    near = true;
                }
                if ((int)i == unk38 && efficiency < 0.000001f) {
                    efficiency = -1.0f;
                    near = true;
                }
                if (near) {
                    high = efficiency;
                    result = o;
                }
            }
        }
    }
    return result;
}

// 0x8016AEA4
// Gets how efficient the machines are: the average of all but the main one (or 0 when the main one
// has stopped)
int fn_8016AEA4(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_8016A718* m = fn_manager(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    float result = 0.0f;
    int others = m->unk28.unk4;
    if (m->unk38 >= 0) {
        others--;
    }
    if (others != 0) {
        float count = 0.0f;
        for (unsigned int i = 0; i < m->unk28.unk4; i++) {
            if ((int)i != m->unk38) {
                Struct_80021F3C* o = fn_getObject(m->unk28.unk0[i]);
                if (o != 0 && o->fn_vt44() == 0x47) {
                    result += fn_machine(o)->unk1CC;
                    count += 1.0f;
                }
            }
        }
        if (count > 0.000001f) {
            result /= count;
        }
        if (m->unk38 >= 0) {
            Struct_80021F3C* o = fn_getObject(m->unk28.unk0[m->unk38]);
            if (o != 0 && o->fn_vt44() == 0x47 && fn_machine(o)->unk1CC < 0.000001f) {
                result = 0.0f;
            }
        }
    } else if (m->unk38 >= 0) {
        Struct_80021F3C* o = fn_getObject(m->unk28.unk0[m->unk38]);
        if (o != 0 && o->fn_vt44() == 0x47 && fn_machine(o)->unk1CC >= 0.000001f) {
            result = 1.0f;
        }
    }
    a_thread->PushFloat(result);
    return GM_OK;
}

// 0x8016B160
// Gets the object of the player the number says (0 or 1)
int fn_8016B160(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    Struct_8016A718* m = fn_manager(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    if (i >= 0 && i < 2) {
        Struct_80021F3C* o = fn_getObject(m->unk3C[i]);
        if (o != 0) {
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0) {
                a_thread->PushUser(script->fn_8004724C());
            }
        }
    }
    return GM_OK;
}

// 0x8016B2D4
// Registers the scripts' functions for the machines' manager (on the game objects' type)
void fn_8016B2D4(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039D030, 2);
}
