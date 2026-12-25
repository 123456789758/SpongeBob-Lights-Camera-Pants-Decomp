// Rock, Paper, Scissors: The manager part, which runs the states of the game: the bracket, the
// countdown, judging the hands, and the script functions. The file name and the names in it are
// made up.
// NON-MATCHING: 4 functions

#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021AF54.h"
#include "engine/unk_types.h"
#include "engine/util/unk_8009A140.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021E170.h"
#include "game/minigames/goolagoon/surfrescgoo/unk_80218D18.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800FD4DC.h"
#include "game/unk_ids.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/system/unk_80020014.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"

// The whirlpool's list of items grows here (the rest of the whirlpool is in unk_80218D18.cpp)
template struct Struct_80009A94<Struct_80219850*>;

// The manager's script functions
int fn_8021DAE4(gmThread* a_thread);
int fn_8021DB5C(gmThread* a_thread);
int fn_8021DBD4(gmThread* a_thread);
int fn_8021DC4C(gmThread* a_thread);
int fn_8021DCC4(gmThread* a_thread);
int fn_8021DE9C(gmThread* a_thread);
int fn_8021DEEC(gmThread* a_thread);

// 0x8021AF54
// Makes the manager's part, and the states it can be in the first time
Struct_8021AF54::Struct_8021AF54() : Struct_8002CE84(0, 4, 0) {
    unk44 = false;
    unk58 = -1;
    unk5C = -1;
    unk60 = 0;
    unk64 = 0;
    unk68 = 0;
    unk6C = 0;
    unk80 = 0.0f;
    unk88 = -1;
    unk8C = 0.0f;
    unk90 = false;
    unk91 = false;
    memset(unk84, 0, sizeof(unk84));

    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def;
    if ((def = table->fn_80125CB8("IThinkRPSManager")) == 0) {
        def = table->fn_801259C8("IThinkRPSManager", 0);
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8(
            "SplashScreen",
            new Struct_80125D00_State(
                "SplashScreen",
                static_cast<Struct_80125D00_Begin>(&Struct_8021AF54::fn_8021CDA4), 0,
                static_cast<Struct_80125D00_Step>(&Struct_8021AF54::fn_8021CE6C)));
        def->fn_801258C8(
            "Idle", new Struct_80125D00_State(
                        "Idle", static_cast<Struct_80125D00_Begin>(&Struct_8021AF54::fn_8021CE70),
                        0, static_cast<Struct_80125D00_Step>(&Struct_8021AF54::fn_8021D074)));
        def->fn_801258C8(
            "CountDown",
            new Struct_80125D00_State(
                "CountDown", static_cast<Struct_80125D00_Begin>(&Struct_8021AF54::fn_8021D078), 0,
                static_cast<Struct_80125D00_Step>(&Struct_8021AF54::fn_8021D1F0)));
        def->fn_801258C8(
            "BlowingBubbles",
            new Struct_80125D00_State(
                "BlowingBubbles",
                static_cast<Struct_80125D00_Begin>(&Struct_8021AF54::fn_8021D3C8), 0,
                static_cast<Struct_80125D00_Step>(&Struct_8021AF54::fn_8021D638)));
        def->fn_801258C8(
            "RoundEndButtonWaiting",
            new Struct_80125D00_State(
                "RoundEndButtonWaiting",
                static_cast<Struct_80125D00_Begin>(&Struct_8021AF54::fn_8021D63C), 0,
                static_cast<Struct_80125D00_Step>(&Struct_8021AF54::fn_8021D648)));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
}

// 0x8021B688
// Lets go of its states
Struct_8021AF54::~Struct_8021AF54() {
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThinkRPSManager");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThinkRPSManager");
    }
}

// 0x8021B7C0
// Makes a manager's part for o
Struct_8021AF54* fn_8021B7C0(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_8021AF54* p = (Struct_8021AF54*)fn_800959F4(sizeof(Struct_8021AF54), 0);
    new (p) Struct_8021AF54;
    p->fn_vt10(o);
    fn_8021E040(lbl_804E6770);
    return p;
}

// 0x8021B82C
// Releases it
void Struct_8021AF54::fn_vt0C() {
    this->~Struct_8021AF54();
    fn_80095A24(this);
}

// 0x8021B870
// Waits for the players, then runs the game
void Struct_8021AF54::fn_vt2C(float dt) {
    Struct_8021AC88* obj = fn_object();
    if (!unk44) {
        if (lbl_804E69C0->fn_80103EB0("mg_0099")) {
            Struct_80009A94<Struct_80026CAC> players(
                static_cast<Struct_800CB2A0*>(obj->unk50)->unk18C);
            if (players.unk4 == 4) {
                bool all = true;
                for (int i = 0; i < (int)players.unk4; i++) {
                    if (fn_getObject(players[i]) == 0) {
                        all = false;
                        break;
                    }
                }
                if (all) {
                    unk44 = true;
                }
            }
        } else {
            unk44 = true;
        }
        if (unk44) {
            fn_8021C1D4();
            fn_vt0C("SplashScreen", true, 0.0f);
        }
    }
    if (unk44) {
        fn_80125EE0(dt);
        fn_8021C8C0();
        for (int i = 0; i < (int)unk48.unk4; i++) {
            fn_8021BFC0(i)->fn_vt2C(dt);
        }
    }
}

// 0x8021BA78
// Switches it on
bool Struct_8021AF54::fn_vt14() {
    return true;
}

// 0x8021BA80
// Switches it off (nothing to do)
void Struct_8021AF54::fn_vt18() {
}

// 0x8021BA84
// Calls a function of its object's script, if it has one, with the objects given
void Struct_8021AF54::fn_8021BA84(const Struct_8009A2A8& name, Struct_80021F3C* a,
                                  Struct_80021F3C* b) {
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
        gmCallScript::Thread()->m_user = (int)fn_object();
        gmCallScript::End();
    }
}

// 0x8021BD68
// Calls a function of its object's script, if it has one, with the number
void Struct_8021AF54::fn_8021BD68(const Struct_8009A2A8& name, int n) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (gmCallScript::BeginObject(name.unk0, &script->unk18, script->fn_8004724C())) {
        gmCallScript::AddParamInt(n);
        gmCallScript::Thread()->m_user = (int)fn_object();
        gmCallScript::End();
    }
}

// 0x8021BFC0
// The i'th player's part (0 if it has been freed)
Struct_8021E170* Struct_8021AF54::fn_8021BFC0(int i) {
    Struct_80021F3C* o = fn_getObject(unk48.unk0[i]);
    if (!o) {
        return 0;
    }
    return static_cast<Struct_8021E170*>(o->unk34);
}

// 0x8021C014
// Who won the round: 0 the first player, 1 the second, 2 a draw, 3 both struck early
int Struct_8021AF54::fn_8021C014() {
    Struct_8021E170* p1 = fn_8021BFC0(unk58);
    Struct_8021E170* p2 = fn_8021BFC0(unk5C);
    int a = p1->unk424;
    int b = p2->unk424;
    if (a == -1 && b == -1) {
        return 3;
    } else if (a == b) {
        return 2;
    } else if (a == -1) {
        return 1;
    } else if (b == -1) {
        return 0;
    } else {
        switch (a) {
        case 0:
            if (b == 1) {
                return 1;
            } else {
                return 0;
            }
            break;
        case 1:
            if (b == 0) {
                return 0;
            } else {
                return 1;
            }
            break;
        case 2:
            if (b == 0) {
                return 1;
            } else {
                return 0;
            }
            break;
        }
    }
    return -1;
}

// 0x8021C158
// The index of the player playing against o
int Struct_8021AF54::fn_8021C158(Struct_80021F3C* o) {
    int index = -1;
    for (int i = 0; i < (int)unk48.unk4; i++) {
        if (unk48[i] == o) {
            index = i;
        }
    }
    int other = unk58;
    if (other == index) {
        other = unk5C;
    }
    return other;
}

// The handle of the world's i'th player
static inline Struct_80026CAC fn_player(Struct_80021F3C* o, int i) {
    // NON-MATCHING: first draft
    return static_cast<Struct_800CB2A0*>(o->unk50)->unk18C.unk0[i];
}

// 0x8021C1D4
// Sets up the players, the bracket and the rounds that win a stage
void Struct_8021AF54::fn_8021C1D4() {
    // NON-MATCHING: first draft
    Struct_8021AC88* obj = fn_object();
    if (lbl_804E69C0->fn_80103EB0("mg_0099")) {
        for (int i = 0; i < 4; i++) {
            unk48.fn_80009A94(fn_player(obj, i));
        }
    } else {
        Struct_80009A94<int> chars(lbl_804E69C0->fn_profile()->unk2B0);
        for (int i = 0; i < (int)chars.unk4; i++) {
            unk48.fn_80009A94(fn_player(obj, i));
            Struct_8021E170* p =
                static_cast<Struct_8021E170*>(fn_getObject(fn_player(obj, i))->unk34);
            p->fn_8021EEF8(chars.unk0[i]);
            p->unk148 = lbl_804E69C0->fn_profile()->fn_player(chars.unk0[i])->unkA8;
        }
    }
    if (unk48.unk4 == 2) {
        unk60 = 1;
        unk70.fn_80009A94(Struct_8021AF54_Match(0, 1));
    } else {
        unk60 = 3;
        unk70.fn_80009A94(Struct_8021AF54_Match(0, 1));
        unk70.fn_80009A94(Struct_8021AF54_Match(2, 3));
        unk70.fn_80009A94(Struct_8021AF54_Match(-1, -1));
    }
    Struct_800FFF6C* profile = lbl_804E69C0->fn_profile();
    unk64 = obj->unk70[profile->unk2D8 - 1 == profile->unk2D4 ? 1 : 0];
    unk58 = 0;
    unk5C = 1;
}

// 0x8021C5A4
// Judges the match after a round: goes on with it, or to the next stage, or ends the game
void Struct_8021AF54::fn_8021C5A4() {
    Struct_8021E170* p1 = fn_8021BFC0(unk58);
    Struct_8021E170* p2 = fn_8021BFC0(unk5C);
    bool next = false;
    bool draw = false;
    bool done = false;
    int winner = -1;
    if (unk88 != 2 && unk88 != 3) {
        int a = p1->fn_8021EFA4();
        int b = p2->fn_8021EFA4();
        if (unk64 == 3) {
            if (a >= 2) {
                winner = unk58;
            } else if (b >= 2) {
                winner = unk5C;
            }
        } else if (unk64 == 5) {
            if (a >= 3) {
                winner = unk58;
            } else if (b >= 3) {
                winner = unk5C;
            }
        }
        if (winner != -1) {
            next = true;
        } else {
            draw = true;
        }
    }
    if (draw) {
        unk6C++;
        if (unk6C >= unk64) {
            next = true;
        }
    }
    if (next) {
        unk70[unk68].fn_setWinner(winner);
        unk68++;
        unk6C = 0;
        if (unk68 >= unk60) {
            done = true;
        } else {
            if (unk68 == 2) {
                unk70[unk68].unk0 = unk70[0].unk8;
                unk70[unk68].unk4 = unk70[1].unk8;
            }
            unk58 = unk70[unk68].unk0;
            unk5C = unk70[unk68].unk4;
        }
        unk90 = false;
        unk91 = false;
    }
    if (done) {
        fn_8021BA84("OnGameFinished", 0, 0);
        fn_vt0C("None", true, 0.0f);
    } else {
        p1->fn_8021EF00(next);
        p2->fn_8021EF00(next);
        fn_vt0C(next ? "SplashScreen" : "Idle", true, 0.0f);
    }
}

// 0x8021C8C0
// Skips the stage when a player asks and both players playing are computer players
void Struct_8021AF54::fn_8021C8C0() {
    if (!unk90 || unk91) {
        return;
    }
    if (!fn_8021BFC0(unk58)->fn_vt48() && !fn_8021BFC0(unk5C)->fn_vt48()) {
        for (int i = 0; i < 4; i++) {
            Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
            if (player->unkA8 >= 0) {
                Struct_80029550* pad = lbl_804E675C->fn_vt0C(player->unkA8, 4);
                if (pad != 0 && fn_pressed(pad, 0x2a)) {
                    fn_8021CAC8();
                    return;
                }
            }
        }
    }
}

// 0x8021CAC8
// Gives the stage to whoever is ahead
void Struct_8021AF54::fn_8021CAC8() {
    Struct_8021E170* p1 = fn_8021BFC0(unk58);
    Struct_8021E170* p2 = fn_8021BFC0(unk5C);
    unk88 = -1;
    int a = p1->fn_8021EFA4();
    int b = p2->fn_8021EFA4();
    int winner;
    if (a != 0 || (b != 0 && a != b)) {
        winner = a > b ? unk58 : unk5C;
    } else {
        winner = rand() % 2 == 0 ? unk58 : unk5C;
    }
    Struct_8021E170* p = fn_8021BFC0(winner);
    int rounds = unk64;
    while (rounds > p->fn_8021EFA4()) {
        p->fn_8021EF94();
    }
    fn_8021BA84("OnAIStageSkip", fn_getObject(unk48.unk0[winner]), 0);
    p1->fn_vt0C("Idle", true, 0.0f);
    p2->fn_vt0C("Idle", true, 0.0f);
    fn_vt0C("None", true, 0.0f);
    unk91 = true;
}

// 0x8021CDA4
// SplashScreen: calls the stage's players out
void Struct_8021AF54::fn_8021CDA4() {
    // NON-MATCHING: first draft
    fn_8021BA84("OnStageBegin", fn_getObject(unk48.unk0[unk58]),
                fn_getObject(unk48.unk0[unk5C]));
}

// 0x8021CE6C
// SplashScreen waits for the script
void Struct_8021AF54::fn_8021CE6C(float dt) {
}

// 0x8021CE70
// Starts a round
void Struct_8021AF54::fn_8021CE70() {
    // NON-MATCHING: first draft
    Struct_8021E170* p1 = fn_8021BFC0(unk58);
    Struct_8021E170* p2 = fn_8021BFC0(unk5C);
    p1->fn_vt0C("Idle", true, 0.0f);
    p2->fn_vt0C("Idle", true, 0.0f);
    fn_8021BA84("OnRoundBegin", fn_getObject(unk48.unk0[unk58]),
                fn_getObject(unk48.unk0[unk5C]));
    p1->unk420 = true;
    p2->unk420 = false;
}

// 0x8021D074
// Idle waits for the script
void Struct_8021AF54::fn_8021D074(float dt) {
}

// 0x8021D078
// Starts the countdown
void Struct_8021AF54::fn_8021D078() {
    Struct_8021AC88* obj = fn_object();
    Struct_8021E170* p1 = fn_8021BFC0(unk58);
    Struct_8021E170* p2 = fn_8021BFC0(unk5C);
    p1->fn_vt0C("CountDown", true, 0.0f);
    p2->fn_vt0C("CountDown", true, 0.0f);
    unk80 = obj->unk78;
    memset(unk84, 0, sizeof(unk84));
}

// 0x8021D1F0
// Calls out the countdown's beats, then has the bubbles blown
void Struct_8021AF54::fn_8021D1F0(float dt) {
    Struct_8021AC88* obj = fn_object();
    unk80 += dt;
    if (!unk84[0]) {
        if (unk80 >= obj->unk78 && unk80 < 2.0f * obj->unk78) {
            fn_8021BD68("OnCountDown", 1);
            unk84[0] = true;
            return;
        }
    }
    if (!unk84[1]) {
        if (unk80 >= 2.0f * obj->unk78 && unk80 < 3.0f * obj->unk78) {
            fn_8021BD68("OnCountDown", 2);
            unk84[1] = true;
            return;
        }
    }
    if (!unk84[2]) {
        if (unk80 >= 3.0f * obj->unk78) {
            fn_8021BD68("OnCountDown", 3);
            unk84[2] = true;
            return;
        }
    }
    if (unk80 >= obj->unk80 * obj->unk78) {
        fn_vt0C("BlowingBubbles", true, 0.0f);
    }
}

// 0x8021D3C8
// Has both players blow their bubbles and judges the round
void Struct_8021AF54::fn_8021D3C8() {
    Struct_8021E170* p1 = fn_8021BFC0(unk58);
    Struct_8021E170* p2 = fn_8021BFC0(unk5C);
    p1->fn_vt0C("BlowBubble", true, 0.0f);
    p2->fn_vt0C("BlowBubble", true, 0.0f);
    unk88 = fn_8021C014();
    if (unk88 == 2) {
        fn_8021BA84("OnRoundDraw", 0, 0);
    } else if (unk88 == 3) {
        fn_8021BA84("OnRoundStrikeDraw", 0, 0);
    } else if (unk88 == 0) {
        fn_8021BA84("OnRoundPlayerWin", p1->fn_object(), 0);
        p1->fn_8021EF94();
    } else if (unk88 == 1) {
        fn_8021BA84("OnRoundPlayerWin", p2->fn_object(), 0);
        p2->fn_8021EF94();
    }
}

// 0x8021D638
// BlowingBubbles waits for the script
void Struct_8021AF54::fn_8021D638(float dt) {
}

// 0x8021D63C
// RoundEndButtonWaiting: starts the wait
void Struct_8021AF54::fn_8021D63C() {
    unk8C = 0.0f;
}

// 0x8021D648
// Waits for the continue button (or a while, between computer players)
void Struct_8021AF54::fn_8021D648(float dt) {
    Struct_8021E170* p1 = fn_8021BFC0(unk58);
    Struct_8021E170* p2 = fn_8021BFC0(unk5C);
    if (p1->fn_vt48() || p2->fn_vt48()) {
        if (p1->fn_8021EFAC() || p2->fn_8021EFAC()) {
            fn_8021C5A4();
        }
    } else {
        unk8C += dt;
        if (p1->fn_8021EFAC() || p2->fn_8021EFAC() || unk8C > 3.0f) {
            fn_8021C5A4();
        }
    }
}

// 0x8021D7D8
// Script: puts the two players in their places and starts the round
int fn_8021D7D8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(float*, GM_VECTOR3, a, 0);
    GM_CHECK_USER_PARAM(float*, GM_VECTOR3, b, 1);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021AF54* m = static_cast<Struct_8021AF54*>(o->unk34);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021E170* p1 = m->fn_8021BFC0(m->unk58);
    Struct_8021E170* p2 = m->fn_8021BFC0(m->unk5C);
    p1->fn_8021EE14(a);
    p2->fn_8021EE14(b);
    m->fn_vt0C("Idle", true, 0.0f);
    return GM_OK;
}

// 0x8021D994
// Script: starts the countdown
int fn_8021D994(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021AF54* m = static_cast<Struct_8021AF54*>(o->unk34);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    m->fn_vt0C("CountDown", true, 0.0f);
    return GM_OK;
}

// 0x8021DA3C
// Script: waits for the continue button
int fn_8021DA3C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021AF54* m = static_cast<Struct_8021AF54*>(o->unk34);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    m->fn_vt0C("RoundEndButtonWaiting", true, 0.0f);
    return GM_OK;
}

gmFunctionEntry lbl_8039FC60[] = {
    {"RPS_Manager_StartIdle", fn_8021D7D8},
    {"RPS_Manager_StartCountDown", fn_8021D994},
    {"RPS_Manager_StartRoundEndButtonWaiting", fn_8021DA3C},
    {"RPS_Manager_GetCurrentStage", fn_8021DAE4},
    {"RPS_Manager_GetCurrentRound", fn_8021DB5C},
    {"RPS_Manager_GetStageCount", fn_8021DBD4},
    {"RPS_Manager_GetRoundCount", fn_8021DC4C},
    {"RPS_Manager_GetPlayerObject", fn_8021DCC4},
    {"RPS_Manager_EnableAIStageSkipping", fn_8021DE9C},
    {"RPS_Manager_HasContinueButtonBeenPressed", fn_8021DEEC},
};

// 0x8021DAE4
// Script: the stage
int fn_8021DAE4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021AF54* m = static_cast<Struct_8021AF54*>(o->unk34);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(m->unk68);
    return GM_OK;
}

// 0x8021DB5C
// Script: the round (the draws in a row)
int fn_8021DB5C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021AF54* m = static_cast<Struct_8021AF54*>(o->unk34);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(m->unk6C);
    return GM_OK;
}

// 0x8021DBD4
// Script: how many stages there are
int fn_8021DBD4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021AF54* m = static_cast<Struct_8021AF54*>(o->unk34);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(m->unk60);
    return GM_OK;
}

// 0x8021DC4C
// Script: how many rounds win a stage
int fn_8021DC4C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021AF54* m = static_cast<Struct_8021AF54*>(o->unk34);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(m->unk64);
    return GM_OK;
}

// 0x8021DCC4
// Script: the object of one of the two players playing
int fn_8021DCC4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021AF54* m = static_cast<Struct_8021AF54*>(o->unk34);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(i, 0);
    if (i == 0) {
        a_thread->PushUser(static_cast<Struct_8004729C*>(
                               fn_getObject(m->unk48.unk0[m->unk58])->unk24)
                               ->fn_8004724C());
    } else if (i == 1) {
        a_thread->PushUser(static_cast<Struct_8004729C*>(
                               fn_getObject(m->unk48.unk0[m->unk5C])->unk24)
                               ->fn_8004724C());
    } else {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x8021DE9C
// Script: lets the stage be skipped
int fn_8021DE9C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021AF54* m = static_cast<Struct_8021AF54*>(o->unk34);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    m->unk90 = true;
    return GM_OK;
}

// 0x8021DEEC
// Script: whether a player has just pressed the continue button
int fn_8021DEEC(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021AF54* m = static_cast<Struct_8021AF54*>(o->unk34);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    for (int i = 0; i < (int)m->unk48.unk4; i++) {
        if (m->fn_8021BFC0(i)->fn_8021EFAC()) {
            a_thread->PushInt(1);
            return GM_OK;
        }
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x8021E040
// Registers the manager's script functions
void fn_8021E040(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039FC60, 10);
}
