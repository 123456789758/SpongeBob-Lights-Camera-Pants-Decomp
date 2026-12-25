// Two Up: The player part, and the script functions of the manager and the players. The file name
// and the names in it are made up.
// NON-MATCHING: 1 function

#include "game/minigames/tiebreakers/twoup/unk_8026C7D4.h"
#include "game/minigames/tiebreakers/twoup/unk_80269F9C.h"
#include "game/minigames/tiebreakers/twoup/unk_8026A104.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <new>

// The manager part of the object the player part knows (0 if it's gone)
static inline Struct_8026A104* fn_getManager(const Struct_80026CAC& h) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_getObject(h);
    return o != 0 ? static_cast<Struct_8026A104*>(o->unk34) : 0;
}

// 0x8026C7D4
// Makes it, sharing the states between players
Struct_8026C7D4::Struct_8026C7D4() {
    unk4DC = -1;
    unk4E0 = -1;
    unk4E4 = -1;
    unk4E8 = 0;
    unk4EC = 0;
    unk4F0 = false;
    unk4F4 = -1;
    unk4D8.unk0 = 0;
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def;
    if ((def = table->fn_80125CB8("IThinkTUPlayer")) == 0) {
        def = table->fn_801259C8("IThinkTUPlayer", 0);
        typedef Struct_8026C7D4 Self;
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8("Idle",
                         new Struct_80125D00_State("Idle",
                                                   (Struct_80125D00_Begin)&Self::fn_8026D488, 0,
                                                   (Struct_80125D00_Step)&Self::fn_8026D48C));
        def->fn_801258C8("Round",
                         new Struct_80125D00_State("Round",
                                                   (Struct_80125D00_Begin)&Self::fn_8026D4D4, 0,
                                                   (Struct_80125D00_Step)&Self::fn_8026D57C));
        def->fn_801258C8("RoundEnd",
                         new Struct_80125D00_State("RoundEnd",
                                                   (Struct_80125D00_Begin)&Self::fn_8026D7D8, 0,
                                                   (Struct_80125D00_Step)&Self::fn_8026D7E4));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
}

// 0x8026CCE4
// Lets go of its share of the states (the last player's frees them)
Struct_8026C7D4::~Struct_8026C7D4() {
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThinkTUPlayer");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThinkTUPlayer");
    }
}

// 0x8026CE04
Struct_8026C7D4* fn_8026CE04(Struct_80021F3C* o, Struct_800BEBE8_Data* data) {
    Struct_8026C7D4* part = (Struct_8026C7D4*)fn_800959F4(sizeof(Struct_8026C7D4), 0);
    new (part) Struct_8026C7D4;
    part->fn_vt10(o);
    part->fn_800BEBE8(data, true);
    part->Struct_8002CE84::unk24 = 0x10;
    fn_8026D948(lbl_804E6770);
    return part;
}

// 0x8026CE94
// Releases it
void Struct_8026C7D4::fn_vt0C() {
    this->~Struct_8026C7D4();
    fn_80095A24(this);
}

// 0x8026CED8
// Runs the states; holds the idle animation when stopped
void Struct_8026C7D4::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    Struct_80125D00_State* s;
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    fn_80125EE0(dt);
    s = Struct_80125D00::unk10;
    if (s == 0) {
        s = Struct_80125D00::unk8->fn_801258F4("None");
    }
    if (fn_8012586C(s, "None")) {
        unk68.fn_8001CE00(o->unk30);
        unk3B8[0].unkC = 1.0f;
        unk68.fn_8001CE54();
    }
    fn_vt70(dt);
}

// 0x8026CFBC
// Switches it on: finds the manager
bool Struct_8026C7D4::fn_vt14() {
    Struct_80269F9C* o = static_cast<Struct_80269F9C*>(Struct_80023F8C::unk4);
    Struct_800BE874::fn_vt14();
    unk4D8 = o->unk50->fn_8005E4E0(o->unk80.unk0);
    return true;
}

// 0x8026D010
void Struct_8026C7D4::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x8026D030
void Struct_8026C7D4::fn_vt58() {
    unk3B8[0].unk14 = 2;
    unk3B8[0].unk28 = "Idle";
    unk3B8[1].unk14 = 8;
    unk3B8[1].unk28 = "HitButtons";
    unk3B8[1].unk1C = 0.25f;
    unk3B8[2].unk14 = 8;
    unk3B8[2].unk28 = "TurnToMachine";
    unk3B8[2].unk1C = 0.25f;
    unk3B8[3].unk14 = 2;
    unk3B8[3].unk28 = "TurnToMachineLoop";
    unk3B8[4].unk14 = 2;
    unk3B8[4].unk28 = "Win";
    unk3B8[5].unk14 = 2;
    unk3B8[5].unk28 = "Lose";
}

// 0x8026D110
// Calls the script function name on the player's object with v
void Struct_8026C7D4::fn_8026D110(const Struct_8009A2A8& name, int v) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (gmCallScript::BeginObject(name.unk0, &script->unk18, script->fn_8004724C())) {
        gmCallScript::AddParamInt(v);
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x8026D368
void Struct_8026C7D4::fn_8026D368(int v) {
    unk4DC = v;
}

// 0x8026D370
bool Struct_8026C7D4::fn_8026D370() {
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
    if (pad != 0 && fn_justPressed(pad, 0x2B)) {
        return true;
    }
    return false;
}

// 0x8026D40C
void Struct_8026C7D4::fn_8026D40C(int v) {
    unk4F4 = v;
}

// 0x8026D414
void Struct_8026C7D4::fn_8026D414() {
    unk4E0 = -1;
    unk4E4 = -1;
    fn_machine().fn_vt0C("Idle", true, 0.0f);
}

// 0x8026D488
void Struct_8026C7D4::fn_8026D488() {
}

// 0x8026D48C
void Struct_8026C7D4::fn_8026D48C(float dt) {
    unk68.fn_8001CE00(Struct_80023F8C::unk4->unk30);
    unk3B8[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x8026D4D4
void Struct_8026C7D4::fn_8026D4D4() {
    unk4EC = 0;
    unk4F0 = false;
    Struct_8026A104_Object* manager = static_cast<Struct_8026A104_Object*>(fn_getObject(unk4D8));
    unk4F8 = fn_randRange(0.2f, manager->unk70);
}

// 0x8026D57C
// Picks a combination (a computer at its time, a player with its button), then presses the buttons
void Struct_8026C7D4::fn_8026D57C(float dt) {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    if (unk4EC == 0) {
        if (unk4E0 == -1) {
            if (fn_vt48()) {
                Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
                if (pad != 0 && fn_justPressed(pad, 0x2B)) {
                    fn_8026D9A0(fn_getManager(unk4D8)->fn_8026ADC0());
                    unk4EC = 1;
                }
            } else if (fn_getManager(unk4D8)->unk58 >= unk4F8) {
                fn_8026D9A0(fn_getManager(unk4D8)->fn_8026ADC0());
                unk4EC = 1;
            }
        }
        unk68.fn_8001CE00(o->unk30);
        unk3B8[0].unkC = 1.0f;
        unk68.fn_8001CE54();
    } else if (unk4EC == 1) {
        unk68.fn_8001CE00(o->unk30);
        unk3B8[1].unkC = 1.0f;
        unk68.fn_8001CE54();
        Struct_8001E37C* blend = unk3B8[1].unk4;
        float phase = blend != 0 ? blend->fn_phase() : 0.0f;
        if (phase > 0.95f) {
            unk4EC = 0;
            unk4F0 = true;
        }
    }
}

// 0x8026D7D8
void Struct_8026C7D4::fn_8026D7D8() {
    unk4E4 = -1;
}

// 0x8026D7E4
// Plays the winning or losing animation
void Struct_8026C7D4::fn_8026D7E4(float dt) {
    unk68.fn_8001CE00(Struct_80023F8C::unk4->unk30);
    if (unk4E4 == 0) {
        unk3B8[4].unkC = 1.0f;
    } else if (unk4E4 == 1) {
        unk3B8[5].unkC = 1.0f;
    } else {
        unk3B8[0].unkC = 1.0f;
    }
    unk68.fn_8001CE54();
}

// 0x8026D858
// TU_Player_GetWins
int fn_8026D858(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8026C7D4* part = static_cast<Struct_8026C7D4*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->unk4E8);
    return GM_OK;
}

// 0x8026D8D0
// TU_Player_GetSeatingIndex
int fn_8026D8D0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8026C7D4* part = static_cast<Struct_8026C7D4*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->unk4F4);
    return GM_OK;
}

gmFunctionEntry lbl_803A0D90[] = {
    { "TU_Player_GetWins", fn_8026D858 },
    { "TU_Player_GetSeatingIndex", fn_8026D8D0 },
};

// 0x8026D948
void fn_8026D948(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_803A0D90,
                           sizeof(lbl_803A0D90) / sizeof(lbl_803A0D90[0]));
}

// 0x8026DA04
// The player part's animation controllers, and how many there are
Struct_8001C9D4* Struct_8026C7D4::fn_vt54(int* count)
{
    *count = 6;
    return reinterpret_cast<Struct_8001C9D4*>(unk3B8);
}
