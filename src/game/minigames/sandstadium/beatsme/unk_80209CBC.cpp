// Beats Me: The beat match's mode part: it runs a round, plays the song, loads its tracks and
// answers the BM_ script functions. The file name and the names in it are made up.
// NON-MATCHING: 16 functions

#include "game/system/unk_800CB2A0.h"
#include "game/minigames/sandstadium/beatsme/unk_80209CBC.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/minigames/sandstadium/beatsme/unk_80208D18.h"
#include "game/minigames/sandstadium/beatsme/unk_8020DAE8.h"
#include "engine/files/unk_8009EB0C.h"
#include "game/system/unk_800DA790.h"
#include "game/unk_ids.h"
#include <dolphin/os.h>

// The beat match of the player h is a handle to
static inline Struct_8020DAE8* fn_getMode(const Struct_80026CAC& h)
{
    return static_cast<Struct_8020DAE8*>(fn_getPlayer(h)->fn_80209C90());
}

// The hardest level a middling and a good player can play
static int lbl_804E5EBC = 1;
static int lbl_804E5EC0 = 2;

// Gives a player its turns for the round
static inline void fn_setTurns(Struct_8020DAE8* m, int turns)
{
    m->unk7DC = turns;
    m->unk7E0 = 0;
}

// The smaller of the two
static inline int fn_min(int a, int b)
{
    return a < b ? a : b;
}

// A number from 0 to n - 1
static inline unsigned int fn_random(unsigned int n)
{
    return (unsigned int)rand() % n;
}

// The players of the level
static inline Struct_80009A94<Struct_80026CAC>& fn_players()
{
    return static_cast<Struct_800CB2A0*>(lbl_804E67C8)->unk18C;
}

// 0x80209CBC
Struct_80209CBC::Struct_80209CBC() : Struct_8002CE84(0, 4, 0)
{
    unk84 = false;
    unk9C = 0;
    unkA8 = -1;
    unkB0 = 0;
    unkB8 = 0.0f;
    unkC0 = 0;
    unkA0 = false;
    unk78 = 1.0f;
    unkC8 = 0.0f;
    unkCC = 0.0f;
    unk88 = 1.0f;
    unk7C = 1;
    unk28 = 0;
    unk2C = 0;
    unk30 = 0;
    unk44 = 0;
    unk58 = false;
    unk5C = 0;
    unk60 = 0.0f;
    unk64 = 0.0f;
    unkBC.unk0 = 0;
    unk80 = false;
    unk81 = false;
    unk82 = false;
    unk83 = false;
    unk68 = 0.0f;
    unk70 = 0.0f;
    unk74 = 0.0f;
    unkD4 = 0.5f;
}

// 0x80209E28
// Frees its tracks
Struct_80209CBC::~Struct_80209CBC()
{
    // NON-MATCHING: first draft
    fn_80209FFC();
    fn_8020BF48();
    if (unkD8.unk0 != 0) {
        Struct_80209CBC_Section* s = unkD8.unk0;
        for (unsigned int level = 0; level < 9; level++) {
            Struct_8020CB64<Struct_80209014*>& a = s->unk78[level];
            for (unsigned int i = 0; i < a.unk4; i++) {
                Struct_80209014* track = a.unk0[i];
                track->~Struct_80209014();
                fn_80095A24(track);
            }
            a.fn_8020CD1C(0);
        }
    }
}

// 0x80209FFC
void Struct_80209CBC::fn_80209FFC()
{
    // NON-MATCHING: first draft
    Struct_8020DAE8* partner = fn_8020BFA8();
    if (partner != 0) {
        partner->fn_8020E880();
    }
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    for (unsigned int i = 0; i < world->unk18C.unk4; i++) {
        fn_getMode(world->unk18C.unk0[i])->fn_8020E880();
    }
    unk30 = 0;
}

// 0x8020A0B8
Struct_80209CBC* fn_8020A0B8(Struct_80021F3C* o, Struct_80022270* data)
{
    Struct_80209CBC_Data* d = static_cast<Struct_80209CBC_Data*>(data);
    Struct_80209CBC* m = (Struct_80209CBC*)fn_800959F4(sizeof(Struct_80209CBC), 0);
    new (m) Struct_80209CBC;
    m->fn_vt10(o);
    m->unkC8 = d->unk78;
    m->unkCC = d->unk7C;
    m->fn_8020AF9C(d->unk80[0], 0);
    m->fn_8020AF9C(d->unk80[1], 1);
    m->fn_8020AF9C(d->unk80[2], 2);
    m->fn_8020AF9C(d->unk80[3], 3);
    m->fn_8020AF9C(d->unk80[4], 4);
    m->fn_8020AF9C(d->unk80[5], 5);
    m->fn_8020AF9C(d->unk80[6], 6);
    m->fn_8020AF9C(d->unk80[7], 7);
    m->fn_8020AF9C(d->unk80[8], 8);
    fn_8020CA90(lbl_804E6770);
    return m;
}

// 0x8020A1D0
void Struct_80209CBC::fn_vt0C()
{
    this->~Struct_80209CBC();
    fn_80095A24(this);
}

// 0x8020A214
bool Struct_80209CBC::fn_vt14()
{
    fn_8020A268(0, true);
    unkC0 = OS_TIMER_CLOCK;
    return true;
}

// 0x8020A264
void Struct_80209CBC::fn_vt18()
{
}

// 0x8020A268
void Struct_80209CBC::fn_8020A268(int state, bool force)
{
    if (unk5C != state || force) {
        unk5C = state;
        unk60 = 0.0f;
        switch (state) {
        case 1:
            unk80 = false;
            unk81 = false;
            break;
        case 0:
            fn_8020B804();
            break;
        case 2:
            fn_8020A8C4(0.0f);
            break;
        }
    }
}

// A script function's parameter
static inline void fn_addParam(int v)
{
    gmCallScript::AddParamInt(v);
}
static inline void fn_addParam(float v)
{
    gmCallScript::AddParamFloat(v);
}
static inline void fn_addParam(bool v)
{
    gmCallScript::AddParamInt(v ? 1 : 0);
}
static inline void fn_addParam(const char* v)
{
    gmCallScript::AddParamString(v);
}

// 0x8020CEEC
// Calls o's script function name with one parameter
template <class A>
void fn_8020CEEC(Struct_80021F3C* o, const char* name, const A& a)
{
    // NON-MATCHING: first draft
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        gmCallScript::End();
    }
}

// 0x8020D3D0
// Calls o's script function name with two parameters
template <class A, class B>
void fn_8020D3D0(const Struct_80021F3C* o, const char* name, const A& a, const B& b)
{
    if (fn_beginScript(o, name)) {
        fn_addParam(a);
        fn_addParam(b);
        gmCallScript::End();
    }
}

// 0x8020A2E4
void Struct_80209CBC::fn_vt2C(float dt)
{
    if (unk84) {
        unk84 = false;
        unkA8 = OSGetTime();
        unkB0 = 0;
        unk9C->fn_80047BE8();
        unk8C.fn_8006CA64("Start");
    }
    fn_8020AD7C();
    if (!unk83) {
        unk60 += dt;
        fn_8020AF08(dt);
        if (unk30 != 0 && fn_8020AEF8() >= unk74) {
            float t = unk30->unk0.unk0;
            unk30->fn_80209338(fn_8020AEF8() - unk74 - t);
        }
        switch (unk5C) {
        case 0:
            if (unk60 > 0.0f) {
                fn_8020B804();
            }
            break;
        case 1:
            fn_8020A730(dt);
            break;
        case 2:
            fn_8020A8C4(dt);
            break;
        case 3:
            fn_8020AC80(dt);
            break;
        }
        fn_8020CEEC(Struct_80023F8C::unk4, "OnUpdate", dt);
    }
}

// 0x8020A46C
void Struct_80209CBC::fn_8020A46C()
{
    // NON-MATCHING: first draft
    unkA0 = true;
    unk34.fn_resize(0);
    fn_80209FFC();
    bool first = unk2C == 0;
    if (first) {
        Struct_80009A94<Struct_80026CAC>& players = fn_players();
        int start = 0;
        fn_8020B9E8(&start);
        for (unsigned int i = 0; i < players.unk4; i++) {
            fn_setTurns(fn_getMode(players.unk0[i]), start);
        }
        fn_8020AF14(fn_8020B9E8(0));
    }
    Struct_80209CBC_Section* s = unkD8.unk0;
    fn_8020BA64(&unk34);
    int level = fn_8020B528(unk34, unk28);
    Struct_8020CB64<Struct_80209014*>& a = s->unk78[level];
    unk30 = a.unk0[fn_random(a.unk4)];
    unk88 = unk30->unk38 / unkD4;
    fn_8020A268(1, false);
    unk64 = 0.0f;
    unk30->fn_80208F98();
    if (first) {
        fn_800DA790(Struct_80023F8C::unk4, "OnRoundBegin");
    }
    fn_8020D3D0(Struct_80023F8C::unk4, "OnPhraseBegin", level, unk30->unk40.unk0);
    Struct_8020DAE8* p = fn_8020BFA8();
    if (p != 0) {
        fn_8020CEEC(Struct_80023F8C::unk4, "OnSquilliamPlayPhrase", true);
        p->fn_8020E03C(unk30, true);
    }
}

// 0x8020A730
void Struct_80209CBC::fn_8020A730(float dt)
{
    bool done = false;
    Struct_8020DAE8* partner = fn_8020BFA8();
    if (unk30 != 0) {
        if (!unk81 && unk30->fn_80208F34() < unkC8) {
            unk81 = true;
            for (unsigned int i = 0; i < unk34.unk4; i++) {
                fn_getMode(unk34.unk0[i])->fn_8020F6A4(true);
            }
        }
        if ((unk30->fn_80208EC0() && partner->fn_8020E770()) || partner->fn_8020E7D4()) {
            if (!unk80) {
                unk80 = true;
                fn_8020CEEC(Struct_80023F8C::unk4, "OnSquilliamPlayPhrase", false);
            }
            unk64 += dt;
            if (unk64 > 0.1f) {
                done = true;
            }
        }
    }
    if (done) {
        partner->fn_8020E03C(unk30, false);
        fn_8020B740();
    }
}

// Whether the next phrase is due at time t, and when it starts (kept inline, before its users)
inline bool Struct_80209CBC::fn_isDue(float t, float* out)
{
    float len = fn_length();
    if (!(unk30->unk0.unk0 - unkCC > 0.5f * len)) {
        return false;
    }
    float r = fmod(t, len);
    if (r < 0.9f * unkCC) {
        t -= len;
    }
    *out = len + ((t - unkCC) - r);
    return fn_8020AEF8() > *out;
}

// 0x8020A8C4
void Struct_80209CBC::fn_8020A8C4(float dt)
{
    // NON-MATCHING: first draft
    if (unk5C != 2) {
        return;
    }
    Struct_8020DAE8* partner = fn_8020BFA8();
    if (partner == 0) {
        return;
    }
    float next = 0.0f;
    if (unk70 < 0.0f && unk30->unk0.unk0 - unkCC > 0.5f * fn_length()) {
        unk70 = fn_8020AEF8();
    }
    if (!fn_isDue(unk70, &next)) {
        return;
    }
    if (unk44 == 0) {
        unk44 = unk34.unk4;
        partner->fn_8020F524(&unk34);
    }
    fn_800DA790(Struct_80023F8C::unk4, "OnPhraseRepeatBegin");
    if (unk30 != 0) {
        unk30->fn_80208F98();
        unk74 = next;
    }
    for (unsigned int i = 0; i < unk34.unk4; i++) {
        Struct_80209A88* player = fn_getPlayer(unk34.unk0[i]);
        if (player != 0) {
            static_cast<Struct_8020DAE8*>(player->fn_80209C90())->fn_8020E03C(unk30, true);
        }
    }
    fn_8020A268(3, false);
}

// 0x8020AC80
void Struct_80209CBC::fn_8020AC80(float dt)
{
    // NON-MATCHING: first draft
    if (unk30 != 0) {
        if (unk30->fn_80208EC0() && fn_8020AE2C()) {
            unk64 += dt;
            if (unk64 > 0.0f &&
                unk30->unk0.unk0 - unkCC > 0.5f * fn_length()) {
                fn_8020B664();
                if (fn_8020B790()) {
                    fn_800DA790(Struct_80023F8C::unk4, "OnRoundEnd");
                }
                fn_8020A268(0, false);
            }
        } else {
            unk64 = 0.0f;
        }
    }
}

// 0x8020AD7C
void Struct_80209CBC::fn_8020AD7C()
{
    // NON-MATCHING: first draft
    if (unk9C != 0 && !unk9C->fn_isPlaying()) {
        unsigned long long now = OSGetTime();
        unkB8 = 0.001f * (float)(((now - unkA8) + unkB0) * 1000 / unkC0);
    }
}

// Whether all of players are done
static inline bool fn_allDone(const Struct_80009A94<Struct_80026CAC>& players)
{
    for (unsigned int i = 0; i < players.unk4; i++) {
        Struct_80209A88* player = fn_getPlayer(players.unk0[i]);
        if (player != 0 && !static_cast<Struct_8020DAE8*>(player->fn_80209C90())->fn_8020E770()) {
            return false;
        }
    }
    return true;
}

// 0x8020AE2C
bool Struct_80209CBC::fn_8020AE2C() const
{
    return fn_allDone(unk34);
}

// 0x8020AEF8
float Struct_80209CBC::fn_8020AEF8()
{
    return unk68 * unk88;
}

// 0x8020AF08
void Struct_80209CBC::fn_8020AF08(float dt)
{
    unk68 = unkB8;
}

// 0x8020AF14
void Struct_80209CBC::fn_8020AF14(unsigned int n)
{
    for (unsigned int i = 0; i < n; i++) {
        unk48.fn_80009A94(i);
    }
}

// 0x8020AF9C
void Struct_80209CBC::fn_8020AF9C(const char* name, int level)
{
    // NON-MATCHING: first draft
    Struct_8009F1C0 doc;
    Struct_80099910 file;
    if (file.fn_800999C8(name, 1) && doc.fn_8009F884(&file)) {
        Struct_8009F0C0* root = doc.unk0;
        const char* version = root->unk8.fn_8009EB0C("version");
        if (version != 0 && atoi(version) != 4) {
            return;
        }
        unkD0 = root->unk8.fn_8009EB0C("music");
        Struct_8009F0C0* sections = root->fn_8009F040("Sections");
        for (Struct_8009F0C0* e = sections->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
            Struct_80209CBC_Section* s =
                new (fn_800959F4(sizeof(Struct_80209CBC_Section), 0)) Struct_80209CBC_Section;
            unkD8.fn_pushBack(s);
            s->unk0 = atof(e->unk8.fn_8009EB0C("startTime"));
            s->unk4 = atof(e->unk8.fn_8009EB0C("endTime"));
            s->unk8 = atof(e->unk8.fn_8009EB0C("beatLength"));
        }
        Struct_8009F0C0* events = root->fn_8009F040("Events");
        if (events != 0 && events->unk8.fn_8009EB0C("count") != 0) {
            atoi(events->unk8.fn_8009EB0C("count"));
            Struct_80209CBC_Section* s = unkD8.unk0;
            unsigned int max = 0;
            for (Struct_8009F0C0* e = events->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
                const char* data = e->unk8.fn_8009EB0C("data");
                float time = atof(e->unk8.fn_8009EB0C("time"));
                if (time >= s->unk4) {
                    if (s != 0) {
                        s = s->unk10C;
                    }
                    if (s == 0) {
                        break;
                    }
                }
                fn_8020B320(s, data, time, &max, level);
            }
        }
    }
    Struct_80209CBC_Section* first = unkD8.unk0;
    if (first == 0) {
        return;
    }
    Struct_8020CB64<Struct_80209014*>& a = first->unk78[level];
    for (unsigned int i = 0; i < a.unk4; i++) {
        a.unk0[i]->fn_802090E8();
        a.unk0[i]->fn_80208F70();
    }
}

// 0x8020B320
void Struct_80209CBC::fn_8020B320(Struct_80209CBC_Section* s, const char* data, float time,
                                  unsigned int* max, int level)
{
    // NON-MATCHING: first draft
    int type;
    if (strstr(data, "Primary") == data) {
        type = 0;
        data += strlen("Primary");
    } else if (strstr(data, "Secondary") == data) {
        type = 1;
        data += strlen("Secondary");
    } else {
        return;
    }
    Struct_8020D6B0& table = s->unkC[level];
    Struct_8020CB64<Struct_80209014*>& a = s->unk78[level];
    if (data != 0) {
        Struct_80209014* track;
        int* index = table.fn_8020D878(data);
        if (index != 0) {
            track = a.unk0[*index];
        } else {
            track = (Struct_80209014*)fn_800959F4(sizeof(Struct_80209014), 0);
            new (track) Struct_80209014;
            int i = a.unk4;
            a.fn_add(track);
            track->fn_80209710(*max);
            track->fn_802096E0(s->unk4);
            track->unk38 = s->unk8;
            track->unk40 = data;
            table.fn_8020D930(data, i);
        }
        track->fn_80209658(type, time + unkCC);
        *max = *max > track->unk24.unk4 ? *max : track->unk24.unk4;
    }
}

// 0x8020B528
int Struct_80209CBC::fn_8020B528(const Struct_80009A94<Struct_80026CAC>& players, int round)
{
    int level = 2;
    for (unsigned int i = 0; i < players.unk4; i++) {
        float skill = fn_getMode(players.unk0[i])->unk150;
        if (skill < 0.25f) {
            level = 0;
        } else if (skill > 0.75f) {
            level = fn_min(level, lbl_804E5EBC);
        } else {
            level = fn_min(level, lbl_804E5EC0);
        }
    }
    switch (round) {
    case 0:
        return level;
    case 1:
        return level + 3;
    case 2:
        return level + 6;
    default:
        return 0;
    }
}

// 0x8020B664
void Struct_80209CBC::fn_8020B664()
{
    fn_800DA790(Struct_80023F8C::unk4, "OnPhraseRepeatComplete");
    for (unsigned int i = 0; i < unk34.unk4; i++) {
        Struct_80209A88* player = fn_getPlayer(unk34.unk0[i]);
        if (player != 0) {
            static_cast<Struct_8020DAE8*>(player->fn_80209C90())->fn_8020E03C(unk30, false);
        }
    }
}

// 0x8020B740
void Struct_80209CBC::fn_8020B740()
{
    unk44 = 0;
    fn_8020A268(2, false);
    fn_800DA790(Struct_80023F8C::unk4, "OnBeginSquilliamPointingSequence");
}

// 0x8020B790
bool Struct_80209CBC::fn_8020B790()
{
    unk70 = fn_8020AEF8();
    unk2C++;
    if (unk2C >= fn_8020B9E8(0)) {
        unk2C = 0;
        fn_8020B980();
        return true;
    }
    return false;
}

// 0x8020B804
void Struct_80209CBC::fn_8020B804()
{
    // NON-MATCHING: first draft
    if (unk82 && unk60 > 0.0f && unk28 < 3) {
        bool due = false;
        float next = -3.40282347e+38f;
        if (unk68 <= 0.0f || unk70 <= 0.0f) {
            due = true;
        } else if (unk70 > 0.0f) {
            due = fn_isDue(unk70, &next);
        }
        if (due) {
            unk70 = -1.0f;
            fn_8020A46C();
            if (next > -3.40282347e+38f) {
                unk74 = next;
            } else {
                unk74 = fn_8020AEF8();
            }
        }
    }
}

// 0x8020B980
void Struct_80209CBC::fn_8020B980()
{
    unkA0 = false;
    unk82 = false;
    unk28++;
    unk48.fn_resize(0);
    unk58 = false;
}

// 0x8020B9E8
int Struct_80209CBC::fn_8020B9E8(int* first)
{
    if (unk28 == 0) {
        if (first != 0) {
            *first = 2;
        }
        return 8;
    }
    if (unk28 == 1) {
        if (first != 0) {
            *first = 9;
        }
        return 18;
    }
    if (unk28 == 2) {
        if (first != 0) {
            *first = 16;
        }
        return 24;
    }
    if (first != 0) {
        *first = 1;
    }
    return 1;
}

// Which players play together (bits of the players), in the second and third rounds
static int lbl_8039F6E0[6] = {3, 5, 9, 6, 10, 12};
static int lbl_8039F6F8[4] = {7, 11, 13, 14};

// 0x8020BA64
bool Struct_80209CBC::fn_8020BA64(Struct_80009A94<Struct_80026CAC>* out)
{
    // NON-MATCHING: first draft
    unsigned int need = 0;
    unsigned int skip = 0;
    Struct_80009A94<Struct_80026CAC>& players = fn_players();
    if (unk28 == 0) {
        for (unsigned int i = 0; i < players.unk4; i++) {
            Struct_80209A88* player = fn_getPlayer(players.unk0[i]);
            int left = fn_8020B9E8(0) - unk2C;
            if (left > fn_8020B9E8(0) / 2 &&
                (unsigned int)static_cast<Struct_8020DAE8*>(player->fn_80209C90())->unk7DC <= 1) {
                need |= 1 << i;
            }
        }
    } else {
        for (unsigned int i = 0; i < players.unk4; i++) {
            Struct_80209A88* player = fn_getPlayer(players.unk0[i]);
            if (static_cast<Struct_8020DAE8*>(player->fn_80209C90())->unk7E0 > 0) {
                int most = 0x7FFFFFFF;
                int turns = static_cast<Struct_8020DAE8*>(player->fn_80209C90())->unk7DC * 3 + 1;
                if (turns <= fn_8020B9E8(0) - unk2C) {
                    most = 1;
                }
                if (static_cast<Struct_8020DAE8*>(player->fn_80209C90())->unk7E0 >= most) {
                    need |= 1 << i;
                }
            } else if (-static_cast<Struct_8020DAE8*>(player->fn_80209C90())->unk7E0 >= 2) {
                skip |= 1 << i;
            }
        }
    }
    unsigned int start = fn_random(unk48.unk4);
    unsigned int i = start;
    unsigned int picked;
    unsigned int bits;
    do {
        picked = i;
        unsigned int k = unk48.unk0[picked];
        bits = 0;
        switch (unk28) {
        case 0:
            bits = 1 << (k & 3);
            break;
        case 1:
            bits = lbl_8039F6E0[k % 6];
            break;
        case 2:
            if (k < 12) {
                bits = lbl_8039F6E0[k % 6];
            } else if (k < 20) {
                bits = lbl_8039F6F8[(k - 12) & 3];
            } else {
                bits = 0xF;
            }
            break;
        }
        if (!(bits & need) && (skip & bits) == skip) {
            break;
        }
        i++;
        if (i >= unk48.unk4) {
            i = 0;
        }
    } while (i != start);
    unk48.fn_removeAt(picked);
    if (unk48.unk4 == 0) {
        unk58 = true;
    }
    if (bits == 0) {
        return false;
    }
    for (unsigned int i = 0; i < players.unk4; i++) {
        Struct_80209A88* player = fn_getPlayer(players.unk0[i]);
        if ((1 << i) & bits) {
            out->fn_80009A94(player->unk58);
            static_cast<Struct_8020DAE8*>(player->fn_80209C90())->fn_8020E824(true);
        } else {
            static_cast<Struct_8020DAE8*>(player->fn_80209C90())->fn_8020E824(false);
        }
    }
    return true;
}

// 0x8020BF48
void Struct_80209CBC::fn_8020BF48()
{
    fn_stopSound();
    unk70 = 0.0f;
}

// 0x8020BFA8
Struct_8020DAE8* Struct_80209CBC::fn_8020BFA8()
{
    Struct_80209A88* player = fn_getPlayer(unkBC);
    return player != 0 ? static_cast<Struct_8020DAE8*>(player->fn_80209C90()) : 0;
}

// 0x8020C020
void fn_8020C020(Struct_800477D4* s, void* data, int msg)
{
    Struct_80209CBC* m = static_cast<Struct_80209CBC*>(data);
    switch (msg) {
    case 3:
        m->unk84 = true;
        break;
    case 1: {
        unsigned long long now = OSGetTime();
        m->unkB0 += now - m->unkA8;
        m->unkA8 = -1;
        break;
    }
    case 2:
        m->unkA8 = OSGetTime();
        break;
    case 0:
        m->unk9C = 0;
        break;
    }
}

// 0x8020C0CC
int Struct_80209CBC::fn_8020C0CC()
{
    int bit = unk7C;
    unk7C = bit << 1;
    return bit;
}

// 0x8020C0E0
float Struct_80209CBC::fn_8020C0E0()
{
    return unkD4;
}

// The beat match of the object the script function was called on (0 if it isn't one)
static inline Struct_80209CBC* fn_this(gmThread* a_thread)
{
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x6Bu) {
        return 0;
    }
    return static_cast<Struct_80209CBC*>(o->unk34);
}

// 0x8020C0E8
int fn_8020C0E8(gmThread* a_thread)
{
    // NON-MATCHING: first draft
    Struct_80209CBC* m = fn_this(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    m->unk82 = true;
    m->fn_8020B804();
    return GM_OK;
}

// 0x8020C2CC
int fn_8020C2CC(gmThread* a_thread)
{
    Struct_80209CBC* m = fn_this(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_STRING_PARAM(music, 0);
        m->unkD0 = music;
        m->fn_8020BF48();
    }
    m->unkA0 = false;
    m->unk68 = 0.0f;
    m->unk70 = 0.0f;
    if (a_thread->GetNumParams() > 1) {
        GM_CHECK_FLOAT_PARAM(bpm, 1);
        int beats = 4;
        if (a_thread->GetNumParams() > 2) {
            GM_CHECK_INT_PARAM(b, 2);
            beats = b;
        }
        m->unkD4 = 60.0f / (bpm * (float)beats);
        m->unk78 = (float)beats;
    } else {
        m->unkD4 = 0.5f;
        m->unk78 = 1.0f;
    }
    return GM_OK;
}

// 0x8020C4DC
int fn_8020C4DC(gmThread* a_thread)
{
    Struct_80209CBC* m = fn_this(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(paused, 0);
    m->unk83 = paused > 0;
    return GM_OK;
}

// 0x8020C5C0
int fn_8020C5C0(gmThread* a_thread)
{
    // NON-MATCHING: first draft
    Struct_80209CBC* m = fn_this(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt((int)(1000.0f * (m->fn_8020AEF8() / m->unk88 - m->unkCC)));
    return GM_OK;
}

// 0x8020C6B4
int fn_8020C6B4(gmThread* a_thread)
{
    Struct_80209CBC* m = fn_this(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt((int)(1000.0f * m->unkB8));
    return GM_OK;
}

// 0x8020C794
int fn_8020C794(gmThread* a_thread)
{
    Struct_80209CBC* m = fn_this(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    m->fn_stopSound();
    m->unk9C = lbl_804E67C8->unk64->fn_80048FD4(name, false, 0.0f);
    m->fn_resetClock();
    if (m->unk9C != 0) {
        m->unk9C->fn_80047BA4();
        Struct_80209CBC::fn_setCallback(m->unk9C, fn_8020C020, m);
        a_thread->PushUser(m->unk8C.fn_8006CA14());
    } else {
        a_thread->PushNull();
    }
    return GM_OK;
}

// 0x8020C994
int fn_8020C994(gmThread* a_thread)
{
    Struct_80209CBC* m = fn_this(a_thread);
    if (m == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(0);
    m->fn_stopSound();
    m->fn_resetClock();
    return GM_OK;
}

gmFunctionEntry lbl_8039F708[] = {
    {"BM_PrepareForRound", fn_8020C2CC},
    {"BM_BeginRound", fn_8020C0E8},
    {"BM_Pause", fn_8020C4DC},
    {"BM_GetBackingTrackElapsedTimeMilli", fn_8020C5C0},
    {"BM_PlayMusic", fn_8020C794},
    {"BM_StopMusic", fn_8020C994},
    {"BM_GetMusicTime", fn_8020C6B4},
};

// 0x8020CA90
void fn_8020CA90(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039F708, 7);
}
