// Rock Bottom: The player's part: it shows the player's instrument, plays its sound and animations,
// and judges the buttons against the notes (from the pad, or a computer player that hits them as
// well as its curves say). The end of the stage (RS_End, RS_SetWinner) and copies of its templates
// are here too. The file name and the names in it are made up.
// NON-MATCHING: 5 functions
#include "game/minigames/sandstadium/rockbottom/unk_80198F7C.h"
#include "game/minigames/sandstadium/rockbottom/unk_80195A7C.h"
#include "engine/system/unk_80020014.h"
#include "engine/animation/unk_8001BE4C.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/sound/unk_8007490C.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80097604.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>

// The limits of the curves' times, and the longest the computer player waits to press again
float lbl_804E5C84 = 0.5f;
float lbl_804E5C80 = 0.0f;

// The strength of curve at t (not looping)
static float fn_8019AE3C(const Struct_8002A578* curve, float t);

// Whether button i is held
static bool fn_held(const Struct_80029550* pad, int i)
{
    // NON-MATCHING: first draft
    return (pad->unk18 & (1 << (pad->unkC != 0 ? pad->unkC[i] : i))) != 0;
}

// 0x80198F7C
Struct_80198178::~Struct_80198178()
{
    if (unk9EC != 0) {
        unk9EC->fn_whenDone(0, 0);
        unk9EC->fn_80047AB4(0.0f, false);
        unk9EC = 0;
    }
}

// 0x80199030
Struct_80198178* fn_80199030(Struct_80021F3C* o, Struct_80198178_Setup* setup)
{
    Struct_80198178* part = (Struct_80198178*)fn_800959F4(sizeof(Struct_80198178), 0);
    new (part) Struct_80198178;
    part->fn_vt10(o);
    part->fn_80199140(setup);
    return part;
}

// 0x80199140
void Struct_80198178::fn_80199140(Struct_80198178_Setup* setup)
{
    unk9DC = setup->unk0;
    unk9E4 = setup->unk4;
    unkA38 = setup->unk10;
    if (Struct_80023F8C::unk4->unk50->unk14 != 0) {
        if (setup->unk8 != 0) {
            unkA30 = static_cast<Struct_8002A578*>(fn_80097834(setup->unk8));
        }
        if (setup->unkC != 0) {
            unkA34 = static_cast<Struct_8002A578*>(fn_80097834(setup->unkC));
        }
    }
}

// 0x801991C8
void Struct_80198178::fn_vt2C(float dt)
{
    unk68.fn_8001CE00(Struct_80023F8C::unk4->unk30);
    if (unk9CC == 2) {
        if (!unkA02 && unk9D0 != 0) {
            unk39C[unk9D0].fn_setWeight(1.0f);
        } else {
            unk39C[0].fn_setWeight(1.0f);
        }
    } else {
        unk39C[unk9D0].fn_setWeight(1.0f);
    }
    unk68.fn_8001CE54();
    fn_vt70(dt);
}

// 0x8019928C
bool Struct_80198178::fn_vt14()
{
    return Struct_800BE874::fn_vt14();
}

// 0x801992AC
void Struct_80198178::fn_vt18()
{
    Struct_800BE874::fn_vt18();
}

// The sound's callback: it's ready (3), or it's finished (0)
static void fn_8019AA34(Struct_800477D4* s, void* data, int x);

// 0x801992CC
void Struct_80198178::fn_801992CC(Struct_80195B74* stage)
{
    // NON-MATCHING: first draft
    unk9F0 = stage;
    unk9CC = 1;
    unk9E0 = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24)
                 ->fn_80047610("m_posID", 0);
    unkA08 = 0;
    unkA00 = false;
    unkA04 = 0;
    unkA0C = 0;
    unk9D0 = 0;
    unk9D4 = 0;
    float progress = unk150;
    unkA10 = unk9F0->fn_8019AFD4(progress);
    unkA14 = unk9F0->fn_8019AFA0(progress);
    unkA18 = 0;
    unkA1C = 0.0f;
    unkA20 = 0;
    unkA24 = 0;
    unkA28 = unkA30 != 0 ? fn_8019AE3C(unkA30, progress) : 0.0f;
    unkA2C = unkA34 != 0 ? fn_8019AE3C(unkA34, progress) : 1.0f;
    if (unk9DC < 0 || unk9DC >= (int)unk9F0->unk90.unk4) {
        return;
    }
    unk9F4 = &unk9F0->unk90.unk0[unk9DC];
    int level;
    if (progress < 0.2f) {
        level = 0;
    } else if (progress > 0.8f) {
        level = 2;
    } else {
        level = 1;
    }
    unk9F8 = &unk9F4->unk8[level];
    unk9FC = &unk9F4->unk38;
    Struct_8009A2A8 name(unk9F4->unk0);
    if (lbl_804E6758->fn_vt14(name.fn_80069074(), 0, 0, 0, 0, &unk9E8, 0)) {
        unk9EC = lbl_804E67C8->unk64->fn_80048FD4(name, false, 0.0f);
        if (unk9EC != 0) {
            unkA02 = false;
            unk9EC->fn_80047BA4();
            unk9EC->fn_whenDone(fn_8019AA34, this);
        }
    }
}

// 0x801994D0
void Struct_80198178::fn_801994D0()
{
    // NON-MATCHING: first draft
    unk9CC = 2;
    unk9EC->fn_80047BE8();
    fn_801995D8();
}

// 0x80199514
void Struct_80198178::fn_80199514()
{
    unk9CC = 0;
    unk9F0 = 0;
    unk9F4 = 0;
    fn_801995CC();
    if (unk9EC != 0) {
        unk9EC->fn_80047AB4(0.0f, false);
    }
}

// 0x80199568
void Struct_80198178::fn_80199568(unsigned int anim)
{
    if (unk9D0 != anim || unkA02) {
        unk9D0 = anim;
        if (unk9D0 != 0) {
            Struct_8001E37C* a = unk39C[unk9D0].fn_blend();
            if (a != 0) {
                a->fn_setPhase(0.0f);
            }
        }
    }
    unk9D8 = 0;
}

// 0x801995CC
void Struct_80198178::fn_801995CC()
{
    unk9D0 = 0;
}

// 0x801995D8
void Struct_80198178::fn_801995D8()
{
    if (unk9EC != 0 && !unkA02) {
        unk9EC->fn_80047C7C(0.0f);
    }
    unkA02 = true;
}

// 0x80199628
// The buttons the computer player holds: it picks when to press each note, and gets it right or
// wrong by its accuracy
unsigned int Struct_80198178::fn_80199628()
{
    // NON-MATCHING: first draft
    unsigned short buttons = 0;
    float time = unk9F0->unk28;
    if (unkA18 == 0) {
        while (unkA20 < unk9F8->unk4 && time > unk9F8->unk0[unkA20].unk0) {
            unkA20++;
        }
        if (unkA20 < unk9F8->unk4) {
            unkA1C = unk9F8->unk0[unkA20].unk0 - fn_randRange(-unkA28, unkA28) - 0.1f;
            if (unkA1C < time) {
                unkA1C = time;
            }
            unkA18 = 1;
        } else {
            unkA18 = 3;
        }
    }
    if (unkA18 == 1) {
        if (time >= unkA1C) {
            const Struct_801956F0_Note& note = unk9F8->unk0[unkA20];
            const unsigned short want = note.unk8;
            float length = note.unk4;
            if (unkA24 == want || fn_randRange(0.0f, 1.0f) <= unkA2C
                || (unkA20 != 0 && want == unk9F8->unk0[unkA20 - 1].unk8
                    && fn_randRange(0.0f, 1.0f) <= unkA2C)) {
                buttons = want;
                if (length > 0.0f) {
                    unkA1C = unk9F8->unk0[unkA20].unk0 + unk9F8->unk0[unkA20].unk4
                             + fn_randRange(-unkA28, unkA28) - 0.1f;
                } else {
                    unkA1C = time + fn_randRange(0.05f, 0.1f);
                }
            } else {
                do {
                    buttons = 1 << (rand() % 4);
                } while (buttons == want || buttons == unkA24);
                if (length > 0.0f) {
                    float half = 0.5f * length;
                    float longest = half < lbl_804E5C84 ? half : lbl_804E5C84;
                    unkA1C = time + fn_randRange(0.05f, longest);
                } else {
                    unkA1C = time + fn_randRange(0.05f, 0.1f);
                }
            }
            unkA24 = buttons;
            unkA18 = 2;
        }
    } else if (unkA18 == 2) {
        if (time >= unkA1C) {
            unkA20++;
            unkA18 = 0;
        } else {
            buttons = unkA04;
        }
    }
    return buttons;
}

// 0x80199A3C
// Gets the buttons, plays the instrument's animations, and judges the notes
void Struct_80198178::fn_80199A3C()
{
    // NON-MATCHING: first draft
    unsigned int before = unkA04;
    unsigned int held;
    if (unk148 >= 0) {
        held = 0;
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            for (int i = 0; i < 4; i++) {
                if (fn_held(pad, 0x5C + i)) {
                    held |= 1 << i;
                }
            }
        }
    } else {
        held = fn_80199628();
    }
    unkA04 = held;
    float time = unk9F0->unk28 + 0.01f;
    unsigned int pressed = unkA04 & (before ^ unkA04);
    while (unk9D4 < unk9FC->unk4 && time >= unk9FC->unk0[unk9D4].unk4) {
        fn_80199568(unk9FC->unk0[unk9D4++].unk0);
    }
    if (unkA08 == unk9F8->unk4) {
        if (pressed != 0) {
            Struct_8004729C* script =
                static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnButtonPress", &script->unk18, script->fn_8004724C(),
                                              false)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::AddParamInt(4);
                    gmCallScript::AddParamInt(unkA0C);
                    gmCallScript::AddParamInt(unk9E0);
                    gmCallScript::AddParamFloat(0.0f);
                    gmCallScript::End();
                }
            }
        }
        return;
    }
    Struct_801956F0_Note& note = unk9F8->unk0[unkA08];
    unsigned int want = note.unk8;
    if (unkA00) {
        bool over = time >= note.unk0 + note.unk4 + unkA14;
        if ((want & unkA04) != want || over) {
            bool early = time < note.unk0 + note.unk4 - unkA14;
            if (early) {
                float played = unk9F0->unk28 - note.unk0;
                note.unk0 += played;
                note.unk4 -= played;
                note.unkA = 2;
            }
            unkA00 = false;
            unkA08++;
            if (early || over) {
                fn_801995D8();
            }
            Struct_8004729C* script =
                static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnButtonRelease", &script->unk18,
                                              script->fn_8004724C(), false)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::AddParamInt(over ? 2 : early != 0);
                    gmCallScript::AddParamInt(want);
                    gmCallScript::AddParamInt(unk9E0);
                    gmCallScript::End();
                }
            }
        }
        return;
    }
    float start = note.unk0;
    if (pressed != 0) {
        if (start - time <= unkA10) {
            unkA0C |= pressed;
        } else {
            Struct_8004729C* script =
                static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnButtonPress", &script->unk18, script->fn_8004724C(),
                                              false)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::AddParamInt(4);
                    gmCallScript::AddParamInt(pressed);
                    gmCallScript::AddParamInt(unk9E0);
                    gmCallScript::AddParamFloat(0.0f);
                    gmCallScript::End();
                }
            }
        }
    }
    if (time >= start) {
        float length = note.unk4;
        if (unkA0C == want) {
            if (length > 0.0f) {
                note.unkA = 1;
                unkA00 = true;
            } else {
                note.unkA = 2;
                unkA08++;
            }
            if (unk9EC != 0 && unkA02) {
                unk9EC->fn_80047C7C(unk9E8);
            }
            unkA02 = false;
        } else {
            fn_801995D8();
            note.unkA = 3;
            unkA08++;
        }
        Struct_8004729C* script =
            static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
        if (script != 0) {
            if (gmCallScript::BeginObject("OnButtonPress", &script->unk18, script->fn_8004724C(),
                                          false)) {
                gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                gmCallScript::AddParamInt(unkA0C == want ? 0 : (unkA0C == 0) + 1);
                gmCallScript::AddParamInt(unkA0C);
                gmCallScript::AddParamInt(unk9E0);
                gmCallScript::AddParamFloat(length);
                gmCallScript::End();
            }
        }
        unkA0C = 0;
    }
}

// 0x8019AA34
static void fn_8019AA34(Struct_800477D4* s, void* data, int x)
{
    Struct_80198178* part = static_cast<Struct_80198178*>(data);
    if (x == 3) {
        part->unkA01 = true;
    } else if (x == 0) {
        part->unkA01 = false;
        part->unk9EC = 0;
    }
}

// 0x8019AA60
void Struct_80198178::fn_vt58()
{
    unk39C[0].unk14 = 2;
    unk39C[0].unk28 = "Idle";
    unk39C[1].unk14 = 2;
    unk39C[1].unk28 = "Play1";
    unk39C[2].unk14 = 2;
    unk39C[2].unk28 = "Play2";
    unk39C[3].unk14 = 2;
    unk39C[3].unk28 = "Play3";
    unk39C[4].unk14 = 2;
    unk39C[4].unk28 = "Play4";
    unk39C[5].unk14 = 2;
    unk39C[5].unk28 = "Play5";
    unk39C[6].unk14 = 2;
    unk39C[6].unk28 = "Play6";
    unk39C[7].unk14 = 2;
    unk39C[7].unk28 = "Play7";
    unk39C[8].unk14 = 2;
    unk39C[8].unk28 = "Play8";
    unk39C[9].unk14 = 2;
    unk39C[9].unk28 = "Play9";
    unk39C[10].unk14 = 2;
    unk39C[10].unk28 = "Play10";
    unk39C[11].unk14 = 2;
    unk39C[11].unk28 = "Play11";
    unk39C[12].unk14 = 2;
    unk39C[12].unk28 = "Play12";
    unk39C[13].unk14 = 2;
    unk39C[13].unk28 = "Play13";
    unk39C[14].unk14 = 2;
    unk39C[14].unk28 = "Play14";
    unk39C[15].unk14 = 2;
    unk39C[15].unk28 = "Play15";
    unk39C[16].unk14 = 2;
    unk39C[16].unk28 = "Play16";
    unk39C[17].unk14 = 2;
    unk39C[17].unk28 = "Play17";
    unk39C[18].unk14 = 2;
    unk39C[18].unk28 = "Play18";
    unk39C[19].unk14 = 2;
    unk39C[19].unk28 = "Play19";
    unk39C[20].unk14 = 2;
    unk39C[20].unk28 = "Play20";
    unk39C[21].unk14 = 2;
    unk39C[21].unk28 = "Play21";
    unk39C[22].unk14 = 2;
    unk39C[22].unk28 = "Play22";
    unk39C[23].unk14 = 2;
    unk39C[23].unk28 = "Play23";
    unk39C[24].unk14 = 2;
    unk39C[24].unk28 = "Play24";
    unk39C[25].unk14 = 2;
    unk39C[25].unk28 = "Play25";
    unk39C[26].unk14 = 2;
    unk39C[26].unk28 = "Play26";
    unk39C[27].unk14 = 2;
    unk39C[27].unk28 = "Play27";
    unk39C[28].unk14 = 2;
    unk39C[28].unk28 = "Play28";
    unk39C[29].unk14 = 2;
    unk39C[29].unk28 = "Play29";
    unk39C[30].unk14 = 2;
    unk39C[30].unk28 = "Play30";
    unk39C[31].unk14 = 2;
    unk39C[31].unk28 = "Win";
    unk39C[32].unk14 = 2;
    unk39C[32].unk28 = "Lose";
}

// 0x8019AE3C
static float fn_8019AE3C(const Struct_8002A578* curve, float t)
{
    // NON-MATCHING: first draft
    t = fn_clamp(t, lbl_804E5C80, curve->unk0);
    const Struct_80009A94<Struct_8002A578_Key>& k = curve->unk4;
    int i = fn_findKey(k, t);
    int j = i + 1;
    float into;
    float length;
    if (j == (int)k.unk4) {
        j = 0;
        if (t <= k[0].unk0) {
            into = t + (curve->unk0 - k[i].unk0);
            length = (curve->unk0 - k[i].unk0) + k[i].unk0;
        } else {
            into = t - k[i].unk0;
            length = (curve->unk0 - k[i].unk0) + k[i].unk0;
        }
    } else {
        into = t - k[i].unk0;
        length = k[j].unk0 - k[i].unk0;
    }
    float f = length == 0.0f ? 1.0f : into / length;
    return f * (k[j].unk4 - k[i].unk4) + k[i].unk4;
}

// 0x8019AFA0
float Struct_80195B74::fn_8019AFA0(float t) const
{
    if (unk368 != 0) {
        return fn_8019AE3C(unk368, t);
    }
    return 0.2f;
}

// 0x8019AFD4
float Struct_80195B74::fn_8019AFD4(float t) const
{
    if (unk364 != 0) {
        return fn_8019AE3C(unk364, t);
    }
    return 0.2f;
}

// 0x8019B008
float Struct_80198178::fn_vt4C()
{
    return unkA38;
}

// 0x8019B010
float Struct_80198178::fn_vt50()
{
    return 0.2f;
}

// 0x8019B018
// Its animations (and how many)
Struct_8001C9D4* Struct_80198178::fn_vt54(int* count)
{
    *count = 0x21;
    return unk39C;
}
