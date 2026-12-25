// Two Up: The manager: the mode part of its object, a state machine that runs the rounds of three
// players choosing combinations. With its scripts' functions. The file name and the names in it are
// made up.
// NON-MATCHING: 8 functions
#include "game/minigames/tiebreakers/twoup/unk_8026A104.h"
#include "game/minigames/tiebreakers/twoup/unk_8026C7D4.h"
#include "game/minigames/bonus/lootscootin/unk_802695B0.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800FD4DC.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"

// One of the players of the level o is in
static inline Struct_80026CAC fn_levelPlayer(const Struct_80021F3C* o, unsigned int i) {
    // NON-MATCHING: first draft
    return static_cast<Struct_800CB2A0*>(o->unk50)->unk18C.unk0[i];
}

// Whether all three players have picked a combination
static inline bool fn_allChosen(Struct_8026A104* m) {
    // NON-MATCHING: first draft
    Struct_8026C7D4* p0 = m->fn_8026AD6C(0);
    Struct_8026C7D4* p1 = m->fn_8026AD6C(1);
    Struct_8026C7D4* p2 = m->fn_8026AD6C(2);
    if (p0->unk4E0 != -1 && p1->unk4E0 != -1 && p2->unk4E0 != -1) {
        return true;
    }
    return false;
}

// Whether all three players are done choosing
static inline bool fn_allDone(Struct_8026A104* m) {
    // NON-MATCHING: first draft
    Struct_8026C7D4* p0 = m->fn_8026AD6C(0);
    Struct_8026C7D4* p1 = m->fn_8026AD6C(1);
    Struct_8026C7D4* p2 = m->fn_8026AD6C(2);
    if (p0->unk4F0 && p1->unk4F0 && p2->unk4F0) {
        return true;
    }
    return false;
}

// The i'th of a list of handles
static inline const Struct_80026CAC& fn_at(const Struct_80009A94<Struct_80026CAC>& list, unsigned int i) {
    return list.unk0[i];
}

// 0x8026A104
// Makes it, sharing the states between managers
Struct_8026A104::Struct_8026A104() : Struct_8002CE84(0, 4, 0) {
    unk44 = false;
    unk58 = 0.0f;
    unk5C = 0.0f;
    unk64 = 0;
    unk68 = false;
    memset(unk60, 0, sizeof(unk60));
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def;
    if ((def = table->fn_80125CB8("IThinkTUManager")) == 0) {
        def = table->fn_801259C8("IThinkTUManager", 0);
        typedef Struct_8026A104 Self;
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8("Round",
                         new Struct_80125D00_State("Round",
                                                   (Struct_80125D00_Begin)&Self::fn_8026BAC0, 0,
                                                   (Struct_80125D00_Step)&Self::fn_8026BC4C));
        def->fn_801258C8("RoundEnd",
                         new Struct_80125D00_State("RoundEnd",
                                                   (Struct_80125D00_Begin)&Self::fn_8026C130, 0,
                                                   (Struct_80125D00_Step)&Self::fn_8026C23C));
        def->fn_801258C8("RoundEndButtonWaiting",
                         new Struct_80125D00_State("RoundEndButtonWaiting",
                                                   (Struct_80125D00_Begin)&Self::fn_8026C240, 0,
                                                   (Struct_80125D00_Step)&Self::fn_8026C24C));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
}

// 0x8026A610
// Lets go of its share of the states (the last manager's frees them)
Struct_8026A104::~Struct_8026A104() {
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThinkTUManager");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThinkTUManager");
    }
}

// 0x8026A730
Struct_8026A104* fn_8026A730(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_8026A104* part = (Struct_8026A104*)fn_800959F4(sizeof(Struct_8026A104), 0);
    new (part) Struct_8026A104;
    part->fn_vt10(o);
    fn_8026C77C(lbl_804E6770);
    return part;
}

// 0x8026A79C
// Releases it
void Struct_8026A104::fn_vt0C() {
    this->~Struct_8026A104();
    fn_80095A24(this);
}

// 0x8026A7E0
// Waits for the players, then runs the states and the players
void Struct_8026A104::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    Struct_8026A104_Object* obj = fn_object();
    if (!unk44) {
        if (lbl_804E69C0->fn_80103EB0("mg_0098")) {
            Struct_80009A94<Struct_80026CAC> players = static_cast<Struct_800CB2A0*>(obj->unk50)->unk18C;
            if (players.unk4 >= 3) {
                bool ready = true;
                if (fn_getObject(players.unk0[0]) == 0) {
                    ready = false;
                } else if (fn_getObject(players.unk0[1]) == 0) {
                    ready = false;
                } else if (fn_getObject(players.unk0[2]) == 0) {
                    ready = false;
                }
                if (ready) {
                    unk44 = true;
                }
            }
        } else {
            unk44 = true;
        }
        if (unk44) {
            fn_8026AEC4();
        }
    }
    if (unk44) {
        unk58 += dt;
        unk5C += dt;
        fn_80125EE0(dt);
        fn_8026B660();
        for (int i = 0; i < (int)unk48.unk4; i++) {
            fn_8026AD6C(i)->fn_vt2C(dt);
        }
    }
}

// 0x8026AA14
bool Struct_8026A104::fn_vt14() {
    return true;
}

// 0x8026AA1C
void Struct_8026A104::fn_vt18() {
}

// 0x8026AA20
// Calls the script function name on the manager's object, passing the objects given
void Struct_8026A104::fn_8026AA20(const Struct_8009A2A8& name, Struct_80021F3C* a,
                                  Struct_80021F3C* b, Struct_80021F3C* c) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (gmCallScript::BeginObject(name.unk0, &script->unk18, script->fn_8004724C())) {
        if (a != 0) {
            gmCallScript::AddParamUser(
                static_cast<Struct_8004729C*>(a->fn_80022D64())->fn_8004724C());
        }
        if (b != 0) {
            gmCallScript::AddParamUser(
                static_cast<Struct_8004729C*>(b->fn_80022D64())->fn_8004724C());
        }
        if (c != 0) {
            gmCallScript::AddParamUser(
                static_cast<Struct_8004729C*>(c->fn_80022D64())->fn_8004724C());
        }
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x8026AD6C
Struct_8026C7D4* Struct_8026A104::fn_8026AD6C(int i) {
    Struct_80021F3C* o = fn_getObject(fn_at(unk48, i));
    if (!o) {
        return 0;
    } else {
        return static_cast<Struct_8026C7D4*>(o->unk34);
    }
}

// 0x8026ADC0
int Struct_8026A104::fn_8026ADC0() {
    int k = 0;
    if (unk64 == 0) {
        k = rand() % 3;
    } else if (unk64 == 1) {
        if (rand() % 2 == 0) {
            if (!unk60[0]) {
                k = 0;
            } else {
                k = 1;
            }
        } else if (!unk60[2]) {
            k = 2;
        } else {
            k = 1;
        }
    } else if (!unk60[0]) {
        k = 0;
    } else if (!unk60[1]) {
        k = 1;
    } else if (!unk60[2]) {
        k = 2;
    }
    unk60[k] = true;
    unk64++;
    return k;
}

// 0x8026AEC4
// Puts the players in their seats and tells the script
void Struct_8026A104::fn_8026AEC4() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    if (lbl_804E69C0->fn_80103EB0("mg_0098")) {
        for (int i = 0; i < 3; i++) {
            unk48.fn_80009A94(fn_levelPlayer(o, i));
        }
        fn_getObject(fn_levelPlayer(o, 3))->unk38->unk2C_80 = false;
        for (int i = 0; i < (int)unk48.unk4; i++) {
            Struct_8026C7D4* player = fn_8026AD6C(i);
            player->fn_machine().fn_vt0C("Idle", true, 0.0f);
            player->fn_8026D40C(i);
        }
    } else {
        Struct_80009A94<int> seats = lbl_804E69C0->fn_profile()->unk2B0;
        for (int i = 0; i < (int)seats.unk4; i++) {
            unk48.fn_80009A94(fn_levelPlayer(o, i));
            Struct_8026C7D4* player =
                static_cast<Struct_8026C7D4*>(fn_getObject(fn_levelPlayer(o, i))->unk34);
            player->fn_8026D368(seats[i]);
            player->unk148 = lbl_804E69C0->fn_profile()->fn_player(seats[i])->unkA8;
            player->fn_machine().fn_vt0C("Idle", true, 0.0f);
            player->fn_8026D40C(i);
        }
    }
    fn_8026AA20("OnSetupComplete", 0, 0, 0);
}

// 0x8026B288
void Struct_8026A104::fn_8026B288() {
    unk64 = 0;
    memset(unk60, 0, sizeof(unk60));
    for (int i = 0; i < (int)unk48.unk4; i++) {
        fn_8026AD6C(i)->fn_8026D414();
    }
    fn_8026AA20("OnReadyToStartRound", 0, 0, 0);
    fn_machine().fn_vt0C("None", true, 0.0f);
}

// 0x8026B3CC
// Scores the round: the game's over when a player has won three
void Struct_8026A104::fn_8026B3CC(int winning) {
    // NON-MATCHING: first draft
    int winner = -1;
    for (int i = 0; i < (int)unk48.unk4; i++) {
        Struct_8026C7D4* p = fn_8026AD6C(i);
        if (winning == p->unk4E0) {
            p->fn_setResult(0);
            winner = i;
        } else {
            p->fn_setResult(1);
        }
    }
    for (int i = 0; i < (int)unk48.unk4; i++) {
        if (fn_8026AD6C(i)->unk4E8 == 3) {
            fn_8026AA20("OnGameFinished", fn_getObject(fn_at(unk48, i)), 0, 0);
            fn_machine().fn_vt0C("None", true, 0.0f);
            return;
        }
    }
    fn_8026AA20("OnRoundPlayerWin", fn_getObject(fn_at(unk48, winner)), 0, 0);
}

// 0x8026B660
void Struct_8026A104::fn_8026B660() {
    if (!unk68) {
        return;
    }
    if (!fn_8026AD6C(0)->fn_vt48() && !fn_8026AD6C(1)->fn_vt48() &&
        !fn_8026AD6C(2)->fn_vt48()) {
        int channel = -1;
        for (int i = 0; i < 4; i++) {
            int c = lbl_804E69C0->fn_profile()->fn_player(i)->unkA8;
            channel = c;
            if (c >= 0) {
                break;
            }
        }
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(channel, 4);
        if (pad != 0 && fn_justPressed(pad, 0x2C)) {
            fn_8026B8E4();
        }
    }
}

// 0x8026B8E4
void Struct_8026A104::fn_8026B8E4() {
    // NON-MATCHING: first draft
    int most = -1;
    int best = -1;
    for (int i = 0; i < (int)unk48.unk4; i++) {
        Struct_8026C7D4* p = fn_8026AD6C(i);
        if (p->unk4E8 > most) {
            most = p->unk4E8;
            best = i;
        }
    }
    fn_8026AA20("OnAIStageSkip", fn_getObject(fn_at(unk48, best)), 0, 0);
    fn_8026AA20("OnGameFinished", fn_getObject(fn_at(unk48, best)), 0, 0);
    fn_machine().fn_vt0C("None", true, 0.0f);
}

// 0x8026BAC0
void Struct_8026A104::fn_8026BAC0() {
    // NON-MATCHING: first draft
    fn_8026AA20("OnRoundBegin", fn_getObject(fn_at(unk48, 0)), fn_getObject(fn_at(unk48, 1)),
                fn_getObject(fn_at(unk48, 2)));
    for (int i = 0; i < (int)unk48.unk4; i++) {
        fn_8026AD6C(i)->fn_machine().fn_vt0C("Round", true, 0.0f);
    }
    unk58 = 0.0f;
}

// 0x8026BC4C
// Ends the round when everyone's done; when time runs out, picks for those who haven't
void Struct_8026A104::fn_8026BC4C(float dt) {
    // NON-MATCHING: first draft
    Struct_8026A104_Object* o = fn_object();
    if (fn_allChosen(this)) {
        if (fn_allDone(this)) {
            fn_machine().fn_vt0C("RoundEnd", true, 0.0f);
            return;
        }
    }
    if (unk58 >= o->unk70) {
        if (!fn_allChosen(this)) {
            for (int i = 0; i < (int)unk48.unk4; i++) {
                Struct_8026C7D4* p = fn_8026AD6C(i);
                if (p->unk4E0 == -1) {
                    p->fn_8026D9A0(fn_8026ADC0());
                }
            }
        }
    }
}

// 0x8026C130
void Struct_8026A104::fn_8026C130() {
    fn_8026AA20("OnRoundEnd", 0, 0, 0);
    for (int i = 0; i < (int)unk48.unk4; i++) {
        fn_8026AD6C(i)->fn_machine().fn_vt0C("RoundEnd", true, 0.0f);
    }
}

// 0x8026C23C
void Struct_8026A104::fn_8026C23C(float dt) {
}

// 0x8026C240
void Struct_8026A104::fn_8026C240() {
    unk5C = 0.0f;
}

// 0x8026C24C
// Waits for a button (or a while) and starts the next round
void Struct_8026A104::fn_8026C24C(float dt) {
    // NON-MATCHING: first draft
    Struct_8026C7D4* p0 = fn_8026AD6C(0);
    Struct_8026C7D4* p1 = fn_8026AD6C(1);
    Struct_8026C7D4* p2 = fn_8026AD6C(2);
    if (unk5C >= fn_object()->unk74) {
        fn_8026B288();
    } else {
        if (!p0->fn_vt48() && !p1->fn_vt48() && !p2->fn_vt48()) {
            return;
        }
        if (!p0->fn_8026D370() && !p1->fn_8026D370() && !p2->fn_8026D370()) {
            return;
        }
        fn_8026B288();
    }
}

// 0x8026C3FC
// TU_Manager_StartRound
int fn_8026C3FC(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8026A104* part = static_cast<Struct_8026A104*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->fn_machine().fn_vt0C("Round", true, 0.0f);
    return GM_OK;
}

// 0x8026C4A4
// TU_Manager_StartRoundEndButtonWaiting
int fn_8026C4A4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8026A104* part = static_cast<Struct_8026A104*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->fn_machine().fn_vt0C("RoundEndButtonWaiting", true, 0.0f);
    return GM_OK;
}

// 0x8026C54C
// TU_Manager_SetWinningCombination(combination)
int fn_8026C54C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8026A104* part = static_cast<Struct_8026A104*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(combination, 0);
    part->fn_8026B3CC(combination);
    return GM_OK;
}

// 0x8026C5E8
// TU_Manager_GetPlayerObject(i)
int fn_8026C5E8(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8026A104* part = static_cast<Struct_8026A104*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    if (i < 0 || i > 2) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* player = fn_getObject(part->unk48.unk0[i]);
    a_thread->PushUser(static_cast<Struct_8004729C*>(player->unk24)->fn_8004724C());
    return GM_OK;
}

// 0x8026C72C
// TU_Manager_EnableAIStageSkipping
int fn_8026C72C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8026A104* part = static_cast<Struct_8026A104*>(o->unk34);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk68 = true;
    return GM_OK;
}

gmFunctionEntry lbl_803A0CC8[] = {
    { "TU_Manager_StartRound", fn_8026C3FC },
    { "TU_Manager_StartRoundEndButtonWaiting", fn_8026C4A4 },
    { "TU_Manager_SetWinningCombination", fn_8026C54C },
    { "TU_Manager_GetPlayerObject", fn_8026C5E8 },
    { "TU_Manager_EnableAIStageSkipping", fn_8026C72C },
};

// 0x8026C77C
void fn_8026C77C(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_803A0CC8,
                           sizeof(lbl_803A0CC8) / sizeof(lbl_803A0CC8[0]));
}
