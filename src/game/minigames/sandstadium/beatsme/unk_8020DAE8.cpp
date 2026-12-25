// Beats Me: The band members' behaviour part: it takes a player's (or the computer's) instrument
// presses against the beat match's phrase, plays the instrument animations in time with the hits,
// keeps the notes near the time it's on and poses towards the other players. The file name and the
// names in it are made up.
// NON-MATCHING: 6 functions
#include "game/minigames/sandstadium/beatsme/unk_8020DAE8.h"
#include "game/system/unk_800DA790.h"
#include "game/minigames/boatingschool/floorit/unk_802101E0.h"
#include "game/minigames/sandstadium/beatsme/unk_80209A88.h"
#include "game/util/unk_8019B028.h"
#include "game/system/unk_800CACC4.h"
#include "game/system/unk_800DA9D0.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/sound/unk_80047788.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/memory/unk_8009597C.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include "gmCallScript.h"

// unk_800BE874.cpp: "m_startPos"
extern const char* const lbl_804E8258;

// The event that says when an animation touches the instrument
static const char lbl_8038D810[] = "OnInstrumentContact";

#pragma explicit_zero_data on
// Which instrument a contact is with
bool lbl_804E5ED1 = false;
bool lbl_804E5ED0 = true;
// The default time to a contact, and the player number to assume
float lbl_804E5ECC = 0.0f;
int lbl_804E5EC8 = -1;
#pragma explicit_zero_data reset

// Whether a button's been pressed this frame (through the pad's button map)
static inline bool fn_pressed(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    unsigned char b = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << b)) != 0 && (pad->unk14 & (1 << b)) == 0;
}

// 0x8020DAE8
// Makes a band member
Struct_8020DAE8::Struct_8020DAE8() : unk7AC(false) {
    // NON-MATCHING: first draft
    unk81C = -1;
    unk7F8 = 0;
    unk7B0 = 0;
    unk7B4 = 0.0f;
    unk7E4 = 0;
    unk794 = 0.0f;
    unk798 = 0.0f;
    unk7B8 = false;
    unk7A4 = false;
    unk7D4 = false;
    unk7A0 = 0;
    unk7FC = false;
    unk7D5 = false;
    unk7D8 = 1.0f;
    unk800 = 0;
    unk7DC = 0;
    unk7E0 = 0;
}

// 0x8020DC28
// Frees the computer's beat match and fades out its sound
Struct_8020DAE8::~Struct_8020DAE8() {
    if (unk7E4 != 0) {
        unk7E4->~Struct_80207C28();
        fn_80095A24(unk7E4);
        unk7E4 = 0;
    }
    if (unk7B0 != 0) {
        unk7B0->fn_whenDone(0, 0);
        unk7B0->fn_80047AB4(0.0f, false);
        unk7B0 = 0;
    }
}

// 0x8020DDA8
// Makes a band member for o from its data
Struct_8020DAE8* fn_8020DDA8(Struct_80021F3C* o, Struct_8020DAE8_Data* data) {
    Struct_8020DAE8* p = (Struct_8020DAE8*)fn_800959F4(sizeof(Struct_8020DAE8), 0);
    new (p) Struct_8020DAE8;
    p->fn_vt10(o);
    p->fn_800BEBE8(data, !data->unkD8);
    p->unk7E8 = data->unkCC;
    p->unk7EC = data->unkD0;
    p->unk7F0 = data->unkD4;
    p->unk7F4 = data->unkD8;
    p->unk838 = data->unkC4;
    p->unk83C = data->unkC8;
    if (o->unk28 != 0 && o->unk28->fn_vt4C() == 3) {
        o->unk28->fn_vt64(0x409);
    }
    fn_8020F93C(lbl_804E6770);
    return p;
}

// 0x8020DEA4
// Releases it
void Struct_8020DAE8::fn_vt0C() {
    this->~Struct_8020DAE8();
    fn_80095A24(this);
}

// 0x8020DEE8
// Switches it on, joins the director's beat match and makes the computer's if nobody plays it
bool Struct_8020DAE8::fn_vt14() {
    bool result = Struct_800BE874::fn_vt14();
    fn_8020EEEC(unk790, true);
    if (unk7F4 || !fn_vt48()) {
        unk7E4 = static_cast<Struct_80207C28*>(fn_800959F4(sizeof(Struct_80207C28), 0));
        new (unk7E4) Struct_80207C28;
        Struct_80026CAC object = fn_object()->unk58;
        unk7E4->fn_80208B8C(object);
        unk7E4->fn_80207CD8();
    }
    if (fn_8020F6F0() != 0) {
        if (unk7F4) {
            Struct_80026CAC h = fn_object()->unk58;
            fn_8020F6F0()->fn_80208E54()->unkBC = h;
            unk150 = 1.0f;
        }
        unk800 = fn_8020F6F0()->fn_80208E54()->fn_8020C0CC();
    }
    return result;
}

// 0x8020DFF4
// Passes on to the base
void Struct_8020DAE8::fn_vt18() {
    Struct_800BE874::fn_vt18();
}

// 0x8020E014
// The phrase the beat match is on
Struct_80209014* Struct_8020DAE8::fn_8020E014() {
    return fn_8020F6F0()->fn_80208E54()->unk30;
}

// 0x8020E03C
// Starts or stops playing the phrase
void Struct_8020DAE8::fn_8020E03C(Struct_80209014* phrase, bool playing) {
    if (unk7FC != playing) {
        unk7F8 = 0;
        unk7FC = playing;
        if (!unk7F4) {
            fn_8020FA24(fn_object(), "OnPhraseRepeat", playing ? phrase->unk24.unk4 : 0);
        }
        if (!playing) {
            if (unk7E4 != 0) {
                unk7E4->fn_802085E0();
            }
            if (!unk7F4) {
                fn_8020F6A4(false);
            }
            fn_8020E238(0);
            fn_8020E880();
        }
        phrase->fn_802096E8(unk800, playing);
        phrase->fn_802091E8(*this, playing);
        if (unk7E4 != 0) {
            unk7E4->fn_802083B4(playing);
            phrase->fn_802091E8(*unk7E4, playing);
        }
        if (playing) {
            float time = phrase->unk3C;
            unk7D8 = 1.0f;
            fn_8020E1B8(&unk3A0[17], time);
            fn_8020E1B8(&unk3A0[18], time);
            fn_8020E1B8(&unk3A0[19], time);
            fn_8020E1B8(&unk3A0[20], time);
        }
    }
}

// 0x8020E1B8
// Speeds the animations up so that a's contact fits in time
void Struct_8020DAE8::fn_8020E1B8(Struct_8001C9D4* a, float time) {
    float contact;
    if (fn_8020EB78(a, &contact)) {
        contact += 0.1f;
        float speed = contact * unk7D8 / time;
        if (unk7D8 > speed) {
            speed = unk7D8;
        }
        if (speed > unk7D8) {
            unk7D8 = speed;
        }
    }
}

// 0x8020E238
// Takes a press: marks a note hit and plays the instrument
void Struct_8020DAE8::fn_8020E238(int hit) {
    Struct_80209014* phrase = fn_8020E014();
    if (phrase == 0) {
        return;
    }
    unk7AC = false;
    if (hit != 0) {
        if (unk7E4 != 0) {
            unk7E4->fn_80207DC8();
        }
        bool good = fn_8020E3CC(phrase, hit);
        fn_8020FC90(fn_object(), "OnInstrumentHit", good, hit == 1);
        int anim;
        if (fn_8020EA40(hit, &anim)) {
            if (anim == 17) {
                if (!(rand() % 2)) {
                    anim = 18;
                }
            } else if (anim == 19) {
                if (!(rand() % 2)) {
                    anim = 20;
                }
            }
            unk68.fn_8001D14C(0.0f, &unk3A0[anim]);
            unk7A8 = anim;
            unk7AC = true;
        }
    }
    unk7A4 = false;
    unk7A0 = hit;
}

// 0x8020E38C
// The note type for a press
bool Struct_8020DAE8::fn_8020E38C(int type, int* out) {
    switch (type) {
    case 0:
        *out = 1;
        return true;
    case 1:
        *out = 2;
        return true;
    default:
        return false;
    }
}

// The type of the notes a press takes (false if it takes none)
static inline bool fn_noteType(int hit, int* type) {
    switch (hit) {
    case 1:
        *type = 0;
        return true;
    case 2:
        *type = 1;
        return true;
    default:
        return false;
    }
}

// Adds n to the notes hit (false if it's already there)
static inline bool fn_addOnce(Struct_80009A94<Struct_80209784*>& notes, Struct_80209784* n) {
    if (notes.fn_find(n) == -1) {
        notes.fn_80009A94(n);
        return true;
    }
    return false;
}

// Takes n out of the notes hit (false if it isn't there)
static inline bool fn_takeOut(Struct_80009A94<Struct_80209784*>& notes, Struct_80209784* n) {
    unsigned int i = notes.fn_find(n);
    if (i != -1) {
        notes.fn_eraseOrdered(i);
        return true;
    }
    return false;
}

// 0x8020E3CC
// Marks the earliest note near the time that the press hits
bool Struct_8020DAE8::fn_8020E3CC(Struct_80209014* phrase, int hit) {
    int type;
    if (fn_noteType(hit, &type)) {
        float window = fn_8020E62C();
        Struct_80009A94<Struct_80209784*> notes;
        float ahead = fn_8020EA80(hit);
        phrase->fn_80209484(type, &notes, ahead / unk7D8, window);
        bool found = false;
        qsort(notes.unk0, notes.unk4, sizeof(Struct_80209784*), fn_80208E5C);
        for (unsigned int i = 0; i < notes.unk4; i++) {
            Struct_80209784* n = notes.unk0[i];
            if (!n->fn_802097D0(unk800) && fn_addOnce(unk820, n)) {
                found = true;
                break;
            }
        }
        return found;
    }
    return true;
}

// 0x8020E5A8
// Keeps a note the track passed
void Struct_8020DAE8::fn_vt08(Struct_80209784* e) {
    unk830.fn_pushBack(e);
}

// 0x8020E628
// Does nothing with it
void Struct_8020DAE8::fn_vt0C(Struct_80209784* e) {
}

// 0x8020E62C
// How long after a note a press still takes it
float Struct_8020DAE8::fn_8020E62C() {
    float hi = unk7E8;
    float strength = fn_8020F72C();
    float lo = hi * unk7EC;
    return strength * (hi - lo) + lo;
}

// 0x8020E67C
// Takes out the notes that are too old to press
void Struct_8020DAE8::fn_8020E67C() {
    Struct_80209014* phrase = fn_8020E014();
    if (phrase == 0) {
        return;
    }
    float time = phrase->unk0.unk0 - fn_8020E62C();
    while (unk830.unk0 != 0) {
        Struct_80209784* n = unk830.unk0->unk0;
        if (n != 0 && n->unk4 >= time) {
            break;
        }
        unk830.fn_popFront();
        fn_8020E90C(n);
    }
}

// 0x8020E770
// Whether the phrase is over and all its notes have been dealt with
bool Struct_8020DAE8::fn_8020E770() {
    Struct_80209014* phrase = fn_8020E014();
    if (phrase != 0) {
        return phrase->fn_80208EC0() ? unk830.unk0 == 0 : false;
    }
    return true;
}

// 0x8020E7D4
// Whether it's touched the instrument as often as the phrase has notes
bool Struct_8020DAE8::fn_8020E7D4() {
    return unk7F8 >= fn_8020E014()->unk24.unk4;
}

// 0x8020E824
// Counts the hits and the misses in a row
void Struct_8020DAE8::fn_8020E824(bool good) {
    if (good) {
        unk7DC--;
        if (unk7E0 < 0) {
            unk7E0 = 0;
        }
        unk7E0++;
    } else {
        if (unk7E0 > 0) {
            unk7E0 = 0;
        }
        unk7E0--;
    }
}

// 0x8020E880
// Forgets the notes
void Struct_8020DAE8::fn_8020E880() {
    if (unk7E4 != 0) {
        unk7E4->fn_8020857C();
    }
    unk820.fn_resize(0);
    unk830.fn_clear();
}

// 0x8020E90C
// Takes a note that's gone by out, and says whether it was hit
void Struct_8020DAE8::fn_8020E90C(Struct_80209784* n) {
    bool hit = fn_takeOut(unk820, n);
    if (!hit) {
        fn_8020EA04(n->unk0);
    }
    n->fn_802097AC(unk800, hit);
}

// 0x8020EA04
// Tells the scripts a note was missed
void Struct_8020DAE8::fn_8020EA04(int type) {
    if (!unk7F4) {
        fn_800DA790(fn_object(), "OnInstrumentMissed");
    }
}

// 0x8020EA40
// The animation for a press
bool Struct_8020DAE8::fn_8020EA40(int hit, int* anim) {
    switch (hit) {
    case 1:
        *anim = 17;
        return true;
    case 2:
        *anim = 19;
        return true;
    default:
        return false;
    }
}

// 0x8020EA80
// How long into the press's animation the instrument is touched (worked out the first time)
float Struct_8020DAE8::fn_8020EA80(int hit) {
    // NON-MATCHING: first draft
    if (unk804[hit].unk4) {
        return unk804[hit].unk0;
    }
    int index;
    Struct_8001C9D4* a = fn_8020EA40(hit, &index) ? &unk3A0[index] : 0;
    float time = 0.0f;
    if (fn_8020EB78(a, &time)) {
        unk804[hit].unk0 = time;
        unk804[hit].unk4 = true;
        return time;
    }
    unk804[hit].unk0 = lbl_804E5ECC;
    unk804[hit].unk4 = true;
    return 0.0f;
}

// 0x8020EB78
// Finds the animation's "OnInstrumentContact" event
bool Struct_8020DAE8::fn_8020EB78(Struct_8001C9D4* a, float* out) {
    // NON-MATCHING: first draft
    if (unk7F4) {
        Struct_8001BDBC* anim = a->unk0;
        if (anim == 0) {
            return false;
        }
        for (unsigned int i = 0; i < anim->unk2C.unk4; i++) {
            Struct_8001BECC_Entry& e = anim->unk2C.unk0[i];
            if (e.unk4.fn_8009B408(lbl_8038D810) == 0) {
                *out = e.unk0;
                return true;
            }
        }
        return false;
    }
    *out = 0.0f;
    return true;
}

// 0x8020EC28
// Sets up its animations: idle, the instrument ones and turning to each set of players
void Struct_8020DAE8::fn_vt58() {
    // NON-MATCHING: first draft
    unk3A0[16].unk14 = 2;
    unk3A0[16].unk18 = 0.15f;
    unk3A0[16].unk20 = 0.05f;
    unk3A0[16].unk28 = "Idle";
    unk3A0[17].unk14 = 8;
    unk3A0[17].unk18 = 0.0f;
    unk3A0[17].unk20 = 0.06f;
    unk3A0[17].unk1C = 0.06f;
    unk3A0[17].unk28 = "PrimaryInstrument";
    unk3A0[18].unk14 = 8;
    unk3A0[18].unk18 = 0.0f;
    unk3A0[18].unk20 = 0.06f;
    unk3A0[18].unk1C = 0.06f;
    unk3A0[18].unk28 = "PrimaryInstrument2";
    unk3A0[19].unk14 = 8;
    unk3A0[19].unk18 = 0.0f;
    unk3A0[19].unk20 = 0.06f;
    unk3A0[19].unk1C = 0.06f;
    unk3A0[19].unk28 = "SecondaryInstrument";
    unk3A0[20].unk14 = 8;
    unk3A0[20].unk18 = 0.0f;
    unk3A0[20].unk20 = 0.06f;
    unk3A0[20].unk1C = 0.06f;
    unk3A0[20].unk28 = "SecondaryInstrument2";
    for (int i = 0; i <= 15; i++) {
        unk3A0[i].unk18 = 0.01f;
        unk3A0[i].unk14 = 8;
        unk3A0[i].unk1C = 0.1f;
        unk3A0[i].unk28 = "";
    }
    unk3A0[1].unk28 = "TurnPointP1";
    unk3A0[2].unk28 = "TurnPointP2";
    unk3A0[4].unk28 = "TurnPointP3";
    unk3A0[8].unk28 = "TurnPointP4";
    unk3A0[3].unk28 = "TurnPointP12";
    unk3A0[5].unk28 = "TurnPointP13";
    unk3A0[9].unk28 = "TurnPointP14";
    unk3A0[6].unk28 = "TurnPointP23";
    unk3A0[10].unk28 = "TurnPointP24";
    unk3A0[12].unk28 = "TurnPointP34";
    unk3A0[7].unk28 = "TurnPointP123";
    unk3A0[11].unk28 = "TurnPointP124";
    unk3A0[13].unk28 = "TurnPointP134";
    unk3A0[14].unk28 = "TurnPointP234";
    unk3A0[15].unk28 = "TurnPointP1234";
}

// 0x8020EED0
// Sets the playing animations' blend time
void Struct_8020DAE8::fn_8020EED0() {
    unk3A0[17].unk18 = 0.03f;
    unk3A0[18].unk18 = 0.03f;
    unk3A0[19].unk18 = 0.03f;
    unk3A0[20].unk18 = 0.03f;
    unk3A0[16].unk20 = 0.03f;
}

// 0x8020EEEC
// Changes what it's doing
void Struct_8020DAE8::fn_8020EEEC(int state, bool force) {
    if (!force && state == unk790) {
        return;
    }
    switch (unk790) {
    case 0:
        break;
    case 1:
        unk7CC.unk4 = false;
        break;
    }
    unk790 = state;
    unk794 = 0.0f;
}

// 0x8020EF2C
// Steps it on by dt
void Struct_8020DAE8::fn_vt2C(float dt) {
    unk794 += dt;
    unk798 += dt;
    fn_8020F018(dt);
    fn_8020EFCC(dt);
    fn_8020E67C();
    fn_8020F260(dt);
    fn_vt70(dt);
    fn_800BEE7C(false, dt);
}

// 0x8020EFCC
// Goes back to idle when the turn is over
void Struct_8020DAE8::fn_8020EFCC(float dt) {
    if (unk790 == 1 && !unk7CC.unk4) {
        fn_8020EEEC(0, false);
    }
}

// 0x8020F018
// Takes the presses of the computer's beat match, or of the pad
void Struct_8020DAE8::fn_8020F018(float dt) {
    if (fn_8020E014() == 0) {
        return;
    }
    bool primary = false;
    bool secondary = false;
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            if (fn_pressed(pad, 99)) {
                secondary = true;
            }
            if (fn_pressed(pad, 100)) {
                primary = true;
            }
        }
    } else if (unk7E4 != 0) {
        unk7E4->fn_80207D28(dt);
        primary = unk7E4->unk10;
        secondary = unk7E4->unk11;
    }
    if (primary) {
        fn_8020E238(1);
    } else if (secondary) {
        fn_8020E238(2);
    }
}

// 0x8020F18C
// Takes its animations' events: the instrument's touched
void Struct_8020DAE8::fn_vt5C(Struct_8001C9D4* s, const char* event) {
    Struct_800BE874::fn_vt5C(s, event);
    if (event != 0 && strstr(event, lbl_8038D810) == event) {
        if (s == &unk3A0[17] || s == &unk3A0[18]) {
            fn_8020FF58(fn_object(), "OnInstrumentContact", lbl_804E5ED0);
        } else if (s == &unk3A0[19] || s == &unk3A0[20]) {
            fn_8020FF58(fn_object(), "OnInstrumentContact", lbl_804E5ED1);
        }
        unk7F8++;
    }
}

// Sets how fast s plays, if it's playing
static inline void fn_setRate(Struct_8001C9D4* s, float rate) {
    if (s->unk4 != 0) {
        s->unk4->unk2C = rate;
    }
}

// 0x8020F260
// Plays the animation it's doing: turning to the others, playing or idling in time
void Struct_8020DAE8::fn_8020F260(float dt) {
    // NON-MATCHING: first draft
    Struct_8001DA18* anim = fn_object() != 0 ? fn_object()->unk30 : 0;
    unk68.fn_8001CE00(anim);
    bool idle = true;
    if (fn_8020F690() && unk7CC.unk4) {
        Struct_8001C9D4* s = &unk3A0[unk7CC.unk0];
        if (fn_8019B028(s, &unk7D4, 0)) {
            unk7BC.fn_resize(0);
            unk7CC.unk4 = false;
            unk798 = 0.0f;
        } else {
            unsigned int count = 0;
            for (Struct_80008A8C* p = anim->unkC.unk0; p != &anim->unkC; p = p->unk0) {
                count++;
            }
            if (count > 1) {
                fn_setRate(s, 0.0f);
            } else {
                fn_setRate(s, 1.0f);
            }
            idle = false;
        }
    } else if (unk7A0 != 0) {
        if (fn_8019B028(&unk3A0[unk7A8], &unk7A4, 0)) {
            fn_8020E238(0);
        } else {
            idle = false;
        }
    }
    if (idle) {
        unk3A0[16].unkC = 1.0f;
    }
    unk68.fn_8001CE54();
    if (unk7F4) {
        Struct_80209CBC* match = fn_8020F6F0()->fn_80208E54();
        Struct_8001C9D4* s = &unk3A0[16];
        if (s->unk4 != 0) {
            fn_setRate(s, 0.0f);
            float time = match->unkB8;
            float beat = match->unk78;
            float length = beat * match->fn_8020C0E0();
            if (length > 0.0f) {
                float phase = 0.5f * static_cast<float>(fmod(0.25f + time / length, 2.0));
                if (s->unk4 != 0) {
                    s->unk4->unk20 = phase * s->unk4->unk8->unk8;
                }
                s->unk14 |= 0x200;
                if (s->unk4 != 0) {
                    s->unk4->unk14 |= 0x200;
                }
            }
        }
    }
    if (unk3A0[17].unk4 != 0) {
        fn_setRate(&unk3A0[17], unk7D8);
    }
    if (unk3A0[18].unk4 != 0) {
        fn_setRate(&unk3A0[18], unk7D8);
    }
    if (unk3A0[19].unk4 != 0) {
        fn_setRate(&unk3A0[19], unk7D8);
    }
    if (unk3A0[20].unk4 != 0) {
        fn_setRate(&unk3A0[20], unk7D8);
    }
}

// The player h is a handle to
static inline Struct_8020DAE8* fn_bandMember(const Struct_80026CAC& h) {
    return static_cast<Struct_8020DAE8*>(fn_getPlayer(h)->fn_80209C90());
}

// p's player's number (asked of the scripts the first time)
static inline int fn_playerNumber(Struct_8020DAE8* p) {
    if (p->unk81C < 0) {
        p->unk81C = static_cast<Struct_8004729C*>(p->fn_object()->unk24)
                        ->fn_80047610(lbl_804E8258, lbl_804E5EC8);
    }
    return p->unk81C;
}

// 0x8020F524
// Turns towards the players whose objects are in the list
void Struct_8020DAE8::fn_8020F524(const Struct_80009A94<Struct_80026CAC>* players) {
    unsigned int count = players->unk4;
    if (count == 0) {
        return;
    }
    unsigned int bits = 0;
    for (unsigned int i = 0; i < count; i++) {
        int index = fn_playerNumber(fn_bandMember(players->unk0[i]));
        if (index >= 0 && index < 4) {
            bits |= 1 << index;
        }
    }
    fn_8020EEEC(1, false);
    unk7CC.unk0 = bits;
    unk7CC.unk4 = true;
    unk7D4 = false;
    unk7BC.fn_resize(players->unk4);
    memcpy(unk7BC.unk0, players->unk0, unk7BC.unk4 * sizeof(Struct_80026CAC));
}

// 0x8020F690
// Whether it's turning to others
bool Struct_8020DAE8::fn_8020F690() {
    return unk790 == 1;
}

// 0x8020F6A4
// Tells the scripts to highlight its area, or not
void Struct_8020DAE8::fn_8020F6A4(bool on) {
    if (unk7D5 != on) {
        unk7D5 = on;
        fn_8020FF58(fn_object(), "OnHighlightPlayerArea", on);
    }
}

// 0x8020F6F0
// The director object
Struct_80208D18* Struct_8020DAE8::fn_8020F6F0() {
    return unk7F0 != 0
               ? static_cast<Struct_80208D18*>(fn_object()->unk50->fn_8005E4E0(unk7F0))
               : 0;
}

// 0x8020F72C
// The first rumble curve's value at its strength
float Struct_8020DAE8::fn_8020F72C() {
    return fn_800BF968(0, true, unk150);
}

// The band member of the script's object (0 if it isn't one)
static inline Struct_8020DAE8* fn_bandMember(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x6AU) {
        return 0;
    }
    return static_cast<Struct_8020DAE8*>(static_cast<Struct_800BE874*>(o->unk34));
}

// 0x8020F758
// The third rumble curve's value at its strength
float Struct_8020DAE8::fn_8020F758() {
    return fn_800BF968(2, true, unk150);
}

// 0x8020F784
// BM_SetScriptedState(on)
static int fn_8020F784(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    Struct_8020DAE8* p = fn_bandMember(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->unk79C = on != 0;
    return GM_OK;
}

// 0x8020F85C
// BM_WasInLastPhraseRepeat()
static int fn_8020F85C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8020DAE8* p = fn_bandMember(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(p->unk7FC);
    return GM_OK;
}

static gmFunctionEntry lbl_8039F788[] = {
    { "BM_SetScriptedState", fn_8020F784 },
    { "BM_WasInLastPhraseRepeat", fn_8020F85C },
};

// 0x8020F93C
// Registers the band member's script functions
void fn_8020F93C(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_8039F788, sizeof(lbl_8039F788) / sizeof(lbl_8039F788[0]));
}

// 0x8020FA18
// Makes it unset
Struct_8020FA18::Struct_8020FA18() {
    unk4 = false;
}

// 0x8020FA24
// Calls o's script function name(a)
void fn_8020FA24(const Struct_80021F3C* o, const char* name, const int& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a);
        gmCallScript::End();
    }
}

// 0x8020FC90
// Calls o's script function name(a, b)
void fn_8020FC90(const Struct_80021F3C* o, const char* name, const bool& a, const bool& b) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a ? 1 : 0);
        gmCallScript::AddParamInt(b ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x8020FF58
// Calls o's script function name(a)
void fn_8020FF58(const Struct_80021F3C* o, const char* name, const bool& a) {
    if (fn_beginScript(o, name)) {
        gmCallScript::AddParamInt(a ? 1 : 0);
        gmCallScript::End();
    }
}

// 0x802101D0
// The band member's animations
Struct_8001C9D4* Struct_8020DAE8::fn_vt54(int* count) {
    *count = 0x15;
    return unk3A0;
}
