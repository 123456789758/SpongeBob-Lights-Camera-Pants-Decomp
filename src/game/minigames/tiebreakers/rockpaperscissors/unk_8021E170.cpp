// Rock, Paper, Scissors: The players' part: a character that waits, strikes a hand during the
// countdown (a person with the pad, the computer against its opponent's hand) and blows its bubble.
// Then the players' script functions. The file name and the names in it are made up.

#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021E170.h"
#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021AC88.h"
#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021ADE4.h"
#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021AF54.h"
#include "game/unk_ids.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/animation/unk_8001BE4C.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/system/unk_8002096C.h"
#include "gmCallScript.h"
#include <stdlib.h>

// The manager's part (0 if its object has been freed)
inline Struct_8021AF54* Struct_8021E170::fn_getManager() const {
    Struct_80021F3C* o = fn_getObject(unk418);
    if (o != 0) {
        return static_cast<Struct_8021AF54*>(o->unk34);
    }
    return 0;
}

// The hand a pad strikes (-2 if none)
static inline int fn_padHand(Struct_80029550* pad) {
    if (pad != 0) {
        if (fn_pressed(pad, 0x26)) {
            return 0;
        }
        if (fn_pressed(pad, 0x27)) {
            return 1;
        }
        if (fn_pressed(pad, 0x28)) {
            return 2;
        }
    }
    return -2;
}

int fn_8021F684(gmThread* a_thread);
int fn_8021F6FC(gmThread* a_thread);
int fn_8021F774(gmThread* a_thread);

// 0x8021E170
// Makes a player's part, and the states it can be in the first time
Struct_8021E170::Struct_8021E170() {
    unk41C = -1;
    unk420 = false;
    unk424 = -2;
    unk428 = false;
    unk42C = 0;
    unk418.unk0 = 0;

    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def;
    if ((def = table->fn_80125CB8("IThinkRPSPlayer")) == 0) {
        def = table->fn_801259C8("IThinkRPSPlayer", 0);
        def->fn_801258C8("None", new Struct_80125D00_State("None", 0, 0, 0));
        def->fn_801258C8(
            "Idle", new Struct_80125D00_State(
                        "Idle", static_cast<Struct_80125D00_Begin>(&Struct_8021E170::fn_8021F048),
                        0, static_cast<Struct_80125D00_Step>(&Struct_8021E170::fn_8021F064)));
        def->fn_801258C8(
            "CountDown",
            new Struct_80125D00_State(
                "CountDown", static_cast<Struct_80125D00_Begin>(&Struct_8021E170::fn_8021F0AC), 0,
                static_cast<Struct_80125D00_Step>(&Struct_8021E170::fn_8021F0B0)));
        def->fn_801258C8(
            "BlowBubble",
            new Struct_80125D00_State(
                "BlowBubble", static_cast<Struct_80125D00_Begin>(&Struct_8021E170::fn_8021F540), 0,
                static_cast<Struct_80125D00_Step>(&Struct_8021E170::fn_8021F544)));
        def->fn_801258C8(
            "AfterBlownBubble",
            new Struct_80125D00_State(
                "AfterBlownBubble",
                static_cast<Struct_80125D00_Begin>(&Struct_8021E170::fn_8021F638), 0,
                static_cast<Struct_80125D00_Step>(&Struct_8021E170::fn_8021F63C)));
    } else {
        def->unk4++;
    }
    fn_80125D78(def);
}

// 0x8021E778
// Lets go of its states
Struct_8021E170::~Struct_8021E170() {
    Struct_80125D00_Table* table = fn_801259C0();
    Struct_80125D00_Def* def = table->fn_80125CB8("IThinkRPSPlayer");
    if (--def->unk4 <= 0) {
        table->fn_80125BC0("IThinkRPSPlayer");
    }
}

// 0x8021E898
// Makes a player's part for o from its data
Struct_8021E170* fn_8021E898(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_8021E170* p = (Struct_8021E170*)fn_800959F4(sizeof(Struct_8021E170), 0);
    new (p) Struct_8021E170;
    p->fn_vt10(o);
    p->fn_800BEBE8(reinterpret_cast<Struct_800BEBE8_Data*>(data), true);
    p->Struct_8002CE84::unk24 = 0x10;
    fn_8021F7EC(lbl_804E6770);
    return p;
}

// 0x8021E928
// Releases it
void Struct_8021E170::fn_vt0C() {
    this->~Struct_8021E170();
    fn_80095A24(this);
}

// The state a machine is in ("None" if there isn't one)
static inline const Struct_80125D00_State* fn_stateOf(const Struct_80125D00& m) {
    const Struct_80125D00_State* s = m.unk10;
    if (s == 0) {
        s = m.unk8->fn_801258F4("None");
    }
    return s;
}

// 0x8021E96C
// Steps it on by dt
void Struct_8021E170::fn_vt2C(float dt) {
    Struct_80021F3C* o = fn_object();
    if (fn_8012586C(fn_stateOf(*this), "None")) {
        unk68.fn_8001CE00(o->unk30);
        unk3B8[0].unkC = 1.0f;
        unk68.fn_8001CE54();
    }
    fn_80125EE0(dt);
    fn_vt70(dt);
}

// 0x8021EA54
// Finds the manager's object
bool Struct_8021E170::fn_vt14() {
    Struct_8021ADE4* o = static_cast<Struct_8021ADE4*>(static_cast<Struct_80021F3C*>(fn_object()));
    Struct_800BE874::fn_vt14();
    unk418 = o->unk50->fn_8005E4E0(o->unk80.unk0);
    return true;
}

// 0x8021EAA8
// Switches it off
void Struct_8021E170::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x8021EAC8
// Its animations
void Struct_8021E170::fn_vt58() {
    unk3B8[0].unk14 = 2;
    unk3B8[0].unk28 = "Idle";
    unk3B8[1].unk14 = 8;
    unk3B8[1].unk28 = "Blow";
    unk3B8[1].unk1C = 0.25f;
}

// 0x8021EB30
// Calls a function of its object's script, if it has one, with the objects given
void Struct_8021E170::fn_8021EB30(const Struct_8009A2A8& name, Struct_80021F3C* a,
                                  Struct_80021F3C* b) {
    Struct_8004729C* script = fn_object()->unk24;
    if (gmCallScript::BeginObject(name.unk0, &script->unk18, script->fn_8004724C())) {
        if (a != 0) {
            gmCallScript::AddParamUser(a->fn_80022D64()->fn_8004724C());
        }
        if (b != 0) {
            gmCallScript::AddParamUser(b->fn_80022D64()->fn_8004724C());
        }
        gmCallScript::Thread()->m_user = (int)fn_object();
        gmCallScript::End();
    }
}

// 0x8021EE14
// Puts its object at pos
void Struct_8021E170::fn_8021EE14(const float* pos) {
    Struct_80031DC8_Matrix m = fn_object()->fn_matrix();
    m.pos = *(const RwV3d*)pos;
    m.flags &= ~0x20000;
    RwFrameTransform(fn_object()->unk6C, &m, 0);
}

// 0x8021EEF8
// Sets its character
void Struct_8021E170::fn_8021EEF8(int v) {
    unk41C = v;
}

// 0x8021EF00
// Gets ready for the next round (and for a new stage)
void Struct_8021E170::fn_8021EF00(bool newStage) {
    Struct_80021F3C* o = fn_object();
    if (newStage) {
        unk42C = 0;
        o->unk38->fn_80023FD4(false);
    }
    unk424 = -2;
    fn_vt0C("None", true, 0.0f);
}

// 0x8021EF94
// Counts a round as won
void Struct_8021E170::fn_8021EF94() {
    unk42C++;
}

// 0x8021EFA4
// The rounds it has won
int Struct_8021E170::fn_8021EFA4() {
    return unk42C;
}

// 0x8021EFAC
// Whether its pad's continue button was just pressed
bool Struct_8021E170::fn_8021EFAC() {
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
    if (pad != 0 && fn_pressed(pad, 0x29)) {
        return true;
    }
    return false;
}

// 0x8021F048
// Idle: shows the bubble wand
void Struct_8021E170::fn_8021F048() {
    fn_object()->unk38->fn_80023FD4(true);
}

// 0x8021F064
// Idle: plays its animation
void Struct_8021E170::fn_8021F064(float dt) {
    fn_playAnim(0);
}

// 0x8021F0AC
// CountDown: nothing to set up
void Struct_8021E170::fn_8021F0AC() {
}

// One of two hands, picked at random
static inline int fn_either(int a, int b) {
    int n = rand() % 2;
    int r = a;
    if (n == 0) {
        r = b;
    }
    return r;
}

// 0x8021F0B0
// Strikes its hand during the countdown
void Struct_8021E170::fn_8021F0B0(float dt) {
    Struct_8021ADE4* o =
        static_cast<Struct_8021ADE4*>(static_cast<Struct_80021F3C*>(fn_object()));
    Struct_8021AC88* a = static_cast<Struct_8021AC88*>(fn_getObject(unk418));
    Struct_8021AF54* mgr = fn_getManager();
    float t = mgr->unk80;
    float lo = a->unk7C * a->unk78;
    float hi = a->unk80 * a->unk78;
    if (fn_vt48()) {
        if (unk424 == -2) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
            int hand = fn_padHand(pad);
            unk424 = hand;
            if (t >= hi) {
                unk424 = -1;
                unk428 = false;
            } else if (t >= lo && unk424 != -2) {
                fn_8021EB30("OnSuccessfullButtonPress", 0, 0);
            }
        }
    } else {
        if (unk424 == -2 && t >= o->unk84 * a->unk78 && t < hi) {
            Struct_8021E170* other = fn_getManager()->fn_8021BFC0(
                fn_getManager()->fn_8021C158(fn_object()));
            int hand = other->unk424;
            if (!other->fn_vt48()) {
                if (hand == 0) {
                    unk424 = fn_either(2, 1);
                } else if (hand == 1) {
                    unk424 = fn_either(2, 0);
                } else if (hand == 2) {
                    unk424 = rand() % 2 ? 1 : 0;
                } else {
                    unk424 = rand() % 3;
                }
            } else {
                unk424 = rand() % 3;
            }
            fn_8021EB30("OnSuccessfullButtonPress", 0, 0);
        }
    }
    unk68.fn_8001CE00(o->unk30);
    unk3B8[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x8021F540
// BlowBubble: nothing to set up
void Struct_8021E170::fn_8021F540() {
}

// 0x8021F544
// Blows its bubble until the animation is nearly done
void Struct_8021E170::fn_8021F544(float dt) {
    Struct_80021F3C* o = fn_object();
    if (unk424 == 0 || unk424 == 1 || unk424 == 2) {
        unk68.fn_8001CE00(o->unk30);
        unk3B8[1].unkC = 1.0f;
        unk68.fn_8001CE54();
        float phase = unk3B8[1].unk4 != 0 ? unk3B8[1].unk4->fn_phase() : 0.0f;
        if (phase > 0.95f) {
            fn_vt0C("AfterBlownBubble", true, 0.0f);
        }
    } else {
        unk68.fn_8001CE00(o->unk30);
        unk3B8[0].unkC = 1.0f;
        unk68.fn_8001CE54();
    }
}

// 0x8021F638
// AfterBlownBubble: nothing to set up
void Struct_8021E170::fn_8021F638() {
}

// 0x8021F63C
// AfterBlownBubble: waits
void Struct_8021E170::fn_8021F63C(float dt) {
    fn_playAnim(0);
}

gmFunctionEntry lbl_8039FD68[] = {
    {"RPS_Player_GetRoundsWon", fn_8021F684},
    {"RPS_Player_GetHand", fn_8021F6FC},
    {"RPS_Player_GetStrikedEarly", fn_8021F774},
};

// 0x8021F684
// Script: the rounds the player has won
int fn_8021F684(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021E170* p = static_cast<Struct_8021E170*>(o->unk34);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk42C);
    return GM_OK;
}

// 0x8021F6FC
// Script: the player's hand
int fn_8021F6FC(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021E170* p = static_cast<Struct_8021E170*>(o->unk34);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk424);
    return GM_OK;
}

// 0x8021F774
// Script: whether the player struck early
int fn_8021F774(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_8021E170* p = static_cast<Struct_8021E170*>(o->unk34);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk428);
    return GM_OK;
}

// 0x8021F7EC
// Registers the player's script functions
void fn_8021F7EC(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039FD68, 3);
}
