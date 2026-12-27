// Rock Bottom: The stage part: it reads a song (its sections, instruments with their notes and
// animations, and timed script calls) from an XML file, waits for the players' instruments to be
// ready, then plays: it runs the timed calls and scrolls each player's notes down a stave on the
// screen. The file name and the names in it are made up.
#include "engine/util/unk_8005CC4C.h"
#include "game/system/unk_800CB2A0.h"
#include "game/minigames/sandstadium/rockbottom/unk_80195A7C.h"
#include "game/minigames/sandstadium/rockbottom/unk_80198F7C.h"
#include "game/ui/unk_801E1008.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/ui/unk_801F65A4.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80098F50.h"
#include "engine/files/unk_8009EB0C.h"
#include "engine/files/unk_80097604.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

// The object h is a handle to
static inline Struct_80021F3C* fn_object(Struct_80026CAC h)
{
    return fn_getObject(h);
}

// The object's script
static inline Struct_8004729C* fn_script(Struct_80021F3C* o)
{
    return o->unk24;
}

// The bigger of v and lo
static float fn_atLeast(float v, const float& lo)
{
    if (v > lo) {
        return v;
    }
    return lo;
}

// The smaller of two numbers
static inline float fn_min(const float& a, const float& b)
{
    return a < b ? a : b;
}

// 0x80195A7C
Struct_80195B74::~Struct_80195B74()
{
    if (unk7C != 0) {
        unk7C->fn_whenDone(0, 0);
        unk7C->fn_80047AB4(0.0f, false);
        unk7C = 0;
    }
}

// 0x80195B74
Struct_80195B74* fn_80195B74(Struct_80021F3C* o, Struct_801956F0_Data* data)
{
    Struct_80195B74* part = (Struct_80195B74*)fn_800959F4(sizeof(Struct_80195B74), 0);
    new (part) Struct_80195B74;
    part->fn_80195D04(o, data);
    return part;
}

// 0x80195D04
// Sets it up and reads the song
void Struct_80195B74::fn_80195D04(Struct_80021F3C* o, Struct_801956F0_Data* data)
{
    fn_vt10(o);
    fn_80195EE0(data->unk64);
    unk2C = 1.0f / fn_atLeast(data->unk68, 1.0f);
    unk30 = fn_atLeast(data->unk6C, 0.0f);
    float a = fn_clamp(data->unk70, 0.0f, 1.0f);
    unk34[0].unk0 = 1.0f;
    unk34[0].unk4 = 1.0f;
    unk34[0].unk8 = 1.0f;
    unk34[0].unkC = a;
    a = fn_clamp(data->unk74, 0.0f, 1.0f);
    unk34[3].unk0 = 0.906f;
    unk34[3].unk4 = 0.067f;
    unk34[3].unk8 = 0.184f;
    unk34[3].unkC = a;
    a = fn_clamp(data->unk78, 0.0f, 1.0f);
    unk34[1].unk0 = 0.078f;
    unk34[1].unk4 = 0.82f;
    unk34[1].unk8 = 0.078f;
    unk34[1].unkC = a;
    a = fn_clamp(data->unk7C, 0.0f, 1.0f);
    unk34[2].unk0 = 0.906f;
    unk34[2].unk4 = 0.067f;
    unk34[2].unk8 = 0.184f;
    unk34[2].unkC = a;
    if (Struct_80023F8C::unk4->unk50->unk14 != 0) {
        if (data->unk80 != 0) {
            unk364 = static_cast<Struct_8002A578*>(fn_80097834(data->unk80));
        }
        if (data->unk84 != 0) {
            unk368 = static_cast<Struct_8002A578*>(fn_80097834(data->unk84));
        }
    }
    fn_80198378(lbl_804E6770);
}

// Reads the number after the separator p is at into n (from 0), moving p to its end
static inline void fn_readNumber(const char*& p, int& n)
{
    while (*++p != 0 && *p >= '0' && *p <= '9') {
        n = n * 10 + *p - '0';
    }
}

// An attribute of an element (0 if it hasn't got it)
static inline const char* fn_attr(Struct_8009F0C0* c, const char* name)
{
    return c->unk8.fn_8009EB0C(name);
}

// 0x80195EE0
// Reads the song (version 4) from its XML file
void Struct_80195B74::fn_80195EE0(const char* path)
{
    Struct_8009F1C0 doc;
    Struct_80099910 file;
    if (file.fn_800999C8(path, 1) && doc.fn_8009F884(&file)) {
        Struct_8009F0C0* const root = doc.unk0;
        const char* version = root->unk8.fn_8009EB0C("version");
        if (version != 0 && atoi(version) != 4) {
            return;
        }
        unk74 = root->unk8.fn_8009EB0C("music");
        Struct_8009F0C0* sections = root->fn_8009F040("Sections");
        Struct_8009F0C0* e;
        for (e = sections->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
            Struct_801956F0_Section& s = unk80.fn_add();
            s.unk0 = atof(e->unk8.fn_8009EB0C("startTime"));
            s.unk4 = atof(e->unk8.fn_8009EB0C("endTime"));
            s.unk8 = atof(e->unk8.fn_8009EB0C("beatLength"));
        }
        Struct_8009F0C0* instruments = root->fn_8009F040("Instruments");
        for (Struct_8009F0C0* i = instruments->fn_800A0220(); i != 0; i = i->fn_8009F0C0()) {
            Struct_801956F0_Instrument* in = unk90.fn_add();
            in->unk0 = i->unk8.fn_8009EB0C("sound");
            unsigned int added;
            unsigned int total;
            Struct_8009F0C0* c;
            Struct_8009F0C0* buttons = i->fn_8009F040("Buttons");
            if (buttons != 0) {
                int level = 0;
                for (Struct_8009F0C0* d = buttons->fn_800A0220(); d != 0; d = d->fn_8009F0C0()) {
                    added = total = 0;
                    for (c = d->fn_800A0220(); c != 0; c = c->fn_8009F0C0()) {
                        total += atoi(fn_attr(c, "count"));
                    }
                    Struct_80009A94<Struct_801956F0_Note>& notes = in->unk8[level];
                    notes.fn_resize(total);
                    for (c = d->fn_800A0220(); c != 0; c = c->fn_8009F0C0()) {
                        const Struct_801956F0_Section& s =
                            unk80[atoi(fn_attr(c, "section"))];
                        float start = s.unk0;
                        float beat = s.unk8;
                        const char* p = fn_attr(c, "data");
                        if (p == 0) {
                            continue;
                        }
                        do {
                            unsigned int button = *p - '0';
                            if (button > 9) {
                                button -= 7;
                            }
                            p++;
                            int at = 0;
                            fn_readNumber(p, at);
                            int length = 0;
                            if (*p == ':') {
                                fn_readNumber(p, length);
                            }
                            if (length > 0) {
                                length--;
                            }
                            if ((button & ~4) != 0) {
                                notes[added].unk0 = at * beat + start;
                                notes[added].unk4 = length * beat;
                                notes[added].unk8 = button & ~4;
                                notes[added].unkA = 0;
                                notes[added].unkC = 1.0f;
                                added++;
                            }
                        } while (*p++ == ',');
                    }
                    if (added < total) {
                        notes.fn_resize(added);
                    }
                    level++;
                }
            }
            Struct_8009F0C0* anims = i->fn_8009F040("Anims");
            if (anims != 0) {
                added = total = 0;
                for (e = anims->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
                    total += atoi(fn_attr(e, "count"));
                }
                Struct_80009A94<Struct_801956F0_Sound>& sounds = in->unk38;
                sounds.fn_resize(total);
                for (e = anims->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
                    const Struct_801956F0_Section& s =
                        unk80[atoi(fn_attr(e, "section"))];
                    float start = s.unk0;
                    float beat = s.unk8;
                    const char* p = fn_attr(e, "data");
                    if (p == 0) {
                        continue;
                    }
                    do {
                        int anim = 0;
                        while (*p >= '0' && *p <= '9') {
                            anim = anim * 10 + *p - '0';
                            p++;
                        }
                        sounds[added].unk0 = anim;
                        int at = 0;
                        fn_readNumber(p, at);
                        sounds[added].unk4 = at * beat + start;
                        added++;
                    } while (*p++ == ',');
                }
            }
        }
        Struct_8009F0C0* events = root->fn_8009F040("Events");
        if (events != 0 && events->unk8.fn_8009EB0C("count") != 0) {
            unkA0.fn_resize(atoi(events->unk8.fn_8009EB0C("count")));
            int n = 0;
            for (e = events->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
                Struct_801956F0_Event& ev = unkA0[n++];
                ev.unk0 = atof(e->unk8.fn_8009EB0C("time"));
                ev.unk4 = e->unk8.fn_8009EB0C("data");
            }
        }
    }
}

// 0x801966A8
void Struct_80195B74::fn_vt0C()
{
    this->~Struct_80195B74();
    fn_80095A24(this);
}

// 0x801966EC
bool Struct_80195B74::fn_vt14()
{
    return true;
}

// 0x801966F4
void Struct_80195B74::fn_vt18()
{
}

// 0x801966F8
void Struct_80195B74::fn_vt2C(float dt)
{
    switch (unk36C) {
    case 0:
        fn_vt44(dt);
        break;
    case 1:
        fn_vt48(dt);
        break;
    case 2:
        fn_vt4C(dt);
        break;
    }
}

// 0x80196774
void Struct_80195B74::fn_vt44(float dt)
{
    fn_scrollStaves(dt);
}

// 0x801967D0
// Starts once the music and every player's instrument are ready
void Struct_80195B74::fn_vt48(float dt)
{
    if (!unk78) {
        return;
    }
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    int count = world->unk18C.unk4;
    for (int i = 0; i < count; i++) {
        Struct_80021F3C* o = fn_object(world->unk18C[i]);
        if (o->fn_vt44() == 0x5B && !static_cast<Struct_80198178*>(o->unk34)->unkA01) {
            return;
        }
    }
    fn_80196CC0();
}

// 0x8019689C
// Plays: the players, the timed calls, and the staves
void Struct_80195B74::fn_vt4C(float dt)
{
    unk28 += dt;
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    int count = world->unk18C.unk4;
    for (int i = 0; i < count; i++) {
        Struct_80021F3C* o = fn_object(world->unk18C[i]);
        if (o->fn_vt44() == 0x5B) {
            static_cast<Struct_80198178*>(o->unk34)->fn_80199A3C();
        }
    }
    while (unkB0 < unkA0.unk4 && unkA0.unk0[unkB0].unk0 < unk28) {
        Struct_8004729C* script = fn_script(Struct_80023F8C::unk4);
        if (script != 0) {
            Struct_8009A2A8 name;
            Struct_8009A2A8 arg;
            name = unkA0.unk0[unkB0].unk4;
            int space = name.fn_8009B318(' ');
            if (space >= 0) {
                arg = name.fn_8009AB30(space + 1);
                arg.fn_8009AFB8();
                name.fn_8009B250(space, -1);
            }
            if (gmCallScript::BeginObject(name.fn_80069074(), &script->unk18,
                                          script->fn_8004724C(), false)) {
                gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                if (arg.fn_length() > 0) {
                    gmCallScript::AddParamString(arg.fn_80069074());
                }
                gmCallScript::End();
            }
        }
        unkB0++;
    }
    fn_scrollStaves(dt);
}

// Whether a player has done well so far, or badly (inlined below, so they aren't in the game on
// their own; the names are ours)
static bool fn_isHigh(float progress)
{
    return progress > 0.8f;
}
static bool fn_isLow(float progress)
{
    return progress < 0.2f;
}

// 0x80196CC0
// Starts the music and puts up each player's stave
void Struct_80195B74::fn_80196CC0()
{
    unk36C = 2;
    unk28 = 0.0f;
    unkB0 = 0;
    unk7C->fn_80047BE8();
    Struct_801E1A2C* screen = fn_801F66E8()->unk54;
    int instrument;
    int level;
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    int count = world->unk18C.unk4;
    for (int i = 0; i < count; i++) {
        Struct_80021F3C* o = fn_object(world->unk18C[i]);
        if (o->fn_vt44() != 0x5B) {
            continue;
        }
        Struct_80198178* player = static_cast<Struct_80198178*>(o->unk34);
        player->fn_801994D0();
        instrument = player->unk9DC;
        if (instrument >= 0 && instrument < (int)unk90.unk4) {
            float progress = player->unk150;
            if (fn_isLow(progress)) {
                level = 0;
            } else if (fn_isHigh(progress)) {
                level = 2;
            } else {
                level = 1;
            }
            int place = o->unk24->fn_80047610("m_posID", 0);
            if (place > 0) {
                Struct_8009A2A8 name;
                name.fn_8009B4D8("Stave%d", place);
                Struct_801F4F98* widget = static_cast<Struct_801F4F98*>(screen->fn_801E1E7C(name));
                if (widget != 0) {
                    unkB4[place - 1].fn_801972E4(this, widget,
                                                 &unk90.unk0[instrument].unk8[level], 0.0f);
                }
            }
        }
    }
}

// 0x80196E8C
// Stops, takes the staves down and calls OnFinish
void Struct_80195B74::fn_80196E8C()
{
    unk36C = 0;
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    int count = world->unk18C.unk4;
    for (int i = 0; i < count; i++) {
        Struct_80021F3C* o = fn_object(world->unk18C[i]);
        if (o->fn_vt44() == 0x5B) {
            static_cast<Struct_80198178*>(o->unk34)->fn_80199514();
        }
    }
    for (int j = 0; j < 4; j++) {
        unkB4[j].fn_801976FC();
    }
    Struct_8004729C* script = fn_script(Struct_80023F8C::unk4);
    if (script != 0) {
        if (gmCallScript::BeginObject("OnFinish", &script->unk18, script->fn_8004724C(), false)) {
            gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
            gmCallScript::End();
        }
    }
}

// 0x80197158
// The music's callback: it's ready (3), or it's finished (0)
static void fn_80197158(Struct_800477D4* s, void* data, int x)
{
    Struct_80195B74* stage = static_cast<Struct_80195B74*>(data);
    if (x == 3) {
        stage->unk78 = true;
    } else if (x == 0) {
        stage->unk78 = false;
        stage->unk7C = 0;
        stage->fn_80196E8C();
    }
}

// 0x801971A4
Struct_801971A4::Struct_801971A4()
{
    unkC = 0;
    unk14 = 0;
    unk10 = 0;
    for (int i = 0; i < 10; i++) {
        unk5C[i] = 0;
        unk84[i] = 0;
    }
    for (int j = 0; j < 4; j++) {
        unk2C[j] = 0;
        unk3C[j] = 0;
        unk4C[j] = 0;
    }
}

// 0x80197280
Struct_801971A4::~Struct_801971A4()
{
}

// The screen a widget is on
static inline Struct_801E1A2C* fn_screenOf(Struct_801E8300* w)
{
    return w->unk4;
}

// Makes a sprite and puts it on the screen at index
static inline Struct_801F4F98* fn_addSprite(Struct_801E1A2C* screen, const Struct_8009A2A8& name,
                                            int index)
{
    Struct_801F4F98* w = new Struct_801F4F98(name);
    screen->fn_801E1A2C(w, index);
    w->fn_vt10();
    return w;
}

// 0x801972E4
// Finds the stave's widgets and makes the note sprites
void Struct_801971A4::fn_801972E4(Struct_80195B74* stage, Struct_801F4F98* widget,
                                  Struct_80009A94<Struct_801956F0_Note>* notes, float time)
{
    unkC = stage;
    unk4 = time;
    unk14 = widget;
    if (unk14 == 0) {
        return;
    }
    unk0 = unk14->unk24 < 0.5f ? -1.0f : 1.0f;
    unk10 = notes;
    unk8 = 0;
    Struct_8009A2A8 name;
    const char* base = widget->unk20.fn_80069074();
    for (int i = 0; i < 4; i++) {
        unk18[i] = false;
        name.fn_8009B4D8("%sb%d", base, i + 1);
        Struct_801E8300* row = unk14->fn_801EAAD8(name);
        if (row != 0 && row->fn_vt2C() == 1) {
            unk2C[i] = static_cast<Struct_801F4F98*>(row);
            unk1C[i] = unk2C[i]->unk74;
            name.fn_8009B4D8("%shead%d", base, i + 1);
            Struct_801E8300* head = unk2C[i]->fn_801EAAD8(name);
            if (head != 0 && head->fn_vt2C() == 1) {
                unk3C[i] = static_cast<Struct_801F4F98*>(head);
            } else {
                unk3C[i] = 0;
            }
            name.fn_8009B4D8("%stail%d", base, i + 1);
            Struct_801E8300* tail = unk2C[i]->fn_801EAAD8(name);
            if (tail != 0 && tail->fn_vt2C() == 1) {
                unk4C[i] = static_cast<Struct_801F4F98*>(tail);
            } else {
                unk4C[i] = 0;
            }
        } else {
            unk2C[i] = 0;
            unk3C[i] = 0;
            unk4C[i] = 0;
        }
    }
    Struct_801E1A2C* list = fn_screenOf(unk14);
    unsigned int index = list->unk4.fn_find(unk14);
    for (int i = 0; i < 10; i++) {
        Struct_801F4F98* w = fn_addSprite(list, Struct_8009A2A8("tail"), ++index);
        unk14->fn_vt38(w);
        unk84[i] = w;
        w->fn_801E8CDC(0.5f, 0.0f);
        w->fn_vt28(false);
        w->unk6E = false;
        w->unk68 = unk0 < 0.0f ? 7 : 1;
        w->fn_801EAACC(true, false);
        w->unk9C = 2;
    }
    for (int i = 0; i < 10; i++) {
        Struct_801F4F98* w = fn_addSprite(list, Struct_8009A2A8("head"), ++index);
        unk5C[i] = w;
        w->fn_vt28(false);
        w->unk6E = false;
        w->unk68 = 4;
        w->fn_801EAACC(true, false);
        w->unk9C = 2;
    }
    fn_801977BC(0.0f);
}

// 0x801976FC
void Struct_801971A4::fn_801976FC()
{
    if (unk14 == 0) {
        return;
    }
    for (int j = 0; j < 4; j++) {
        unk2C[j] = 0;
        unk3C[j] = 0;
        unk4C[j] = 0;
    }
    Struct_801E1A2C* list = fn_screenOf(unk14);
    for (int i = 0; i < 10; i++) {
        list->fn_801E1C90(unk5C[i]);
        list->fn_801E1C90(unk84[i]);
    }
    unk14 = 0;
}

// Sets a color's bytes from its parts
static inline void fn_setColor(Struct_801F_Color& out, float r, float g, float b, float a)
{
    out.unk0 = 255.0f * r;
    out.unk1 = 255.0f * g;
    out.unk2 = 255.0f * b;
    out.unk3 = 255.0f * a;
}

static inline void fn_colorSprite(Struct_801F4F98* w, Struct_801F_Color color)
{
    w->fn_801E8E20(&color, 0.0f);
}

// When a note is over
static inline float fn_noteEnd(const Struct_801956F0_Note& note) {
    return note.unk0 + note.unk4;
}

// How many notes a song part has
static inline unsigned int fn_noteCount(const Struct_80009A94<Struct_801956F0_Note>* notes) {
    return notes->unk4;
}

// A sprite's size
static inline const Struct_801F_Size& fn_size(const Struct_801F4F98* s)
{
    return s->unk40;
}

static inline float fn_width(const Struct_801F4F98* s)
{
    return fn_size(s).unk0;
}

static inline float fn_height(const Struct_801F4F98* s)
{
    return fn_size(s).unk4;
}

// How much of the screen the notes cross each second
static inline float fn_speed(const Struct_80195B74* stage)
{
    return stage->unk2C;
}

// How long past a note it can still be hit
static inline float fn_hitTime(const Struct_80195B74* stage)
{
    return stage->unk30;
}

// 0x801977BC
// Moves the song on by dt and places a sprite for each note (and tail) on the screen
void Struct_801971A4::fn_801977BC(float dt)
{
    if (unk14 == 0) {
        return;
    }
    unsigned int i;
    unsigned int b;
    Struct_801F4F98* w;
    unk4 += dt;
    unsigned int count = fn_noteCount(unk10);
    while (unk8 < count && (fn_noteEnd(unk10->unk0[unk8]) + fn_hitTime(unkC) <= unk4 ||
                            unk10->unk0[unk8].unkC <= 0.0f)) {
        unk8++;
    }
    if (unk8 == count) {
        for (b = 0; b < 10; b++) {
            unk5C[b]->fn_vt28(false);
            unk84[b]->fn_vt28(false);
        }
        return;
    }
    int heads = 0;
    int tails = 0;
    unk14->unk4->unk1C->fn_vt80();
    bool left = unk14->unk24 < 0.5f;
    for (i = unk8; i < count && heads < 10; i++) {
        Struct_801956F0_Note& note = (*unk10)[i];
        unsigned int buttons = note.unk8;
        if (note.unkA > 1 && fn_hitTime(unkC) > 0.0f) {
            note.unkC -= dt / fn_hitTime(unkC);
            if (note.unkC <= 0.0f) {
                continue;
            }
        }
        float headAt = (note.unk0 - unk4) * fn_speed(unkC);
        if (headAt >= 1.0f) {
            break;
        }
        if (note.unkA < 2 && headAt < 0.0f) {
            headAt = 0.0f;
        }
        float tailAt;
        float tailX;
        float x = headAt * unk0 * fn_width(unk14);
        if (note.unk4 > 0.0f) {
            tailAt = (note.unk0 + note.unk4 - unk4) * fn_speed(unkC);
            float shown = fn_min(tailAt, 1.0f);
            tailX = unk0 * shown * fn_width(unk14);
        } else {
            tailAt = headAt;
            tailX = x;
        }
        if (tailAt < headAt) {
            continue;
        }
        for (b = 0; b < 4 && heads < 10; b++) {
            if ((~buttons & (1 << b)) || unk2C[b] == 0) {
                continue;
            }
            if (headAt >= 0.0f || note.unkA == 3) {
                if (note.unkA != 1) {
                    w = unk5C[heads++];
                    w->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
                    if (note.unkA == 3) {
                        if (b == 3) {
                            w->fn_801F5CB0(Struct_8009A2A8("tx8_0013_button_4press_red"));
                        } else {
                            w->fn_801F5CB0(Struct_8009A2A8("tx8_0013_button_miss"));
                        }
                    } else {
                        w->fn_801F5CB0(unk3C[b]->unk74);
                    }
                    w->unk68 = 4;
                    fn_colorSprite(w, unk3C[b]->unk50);
                    w->fn_801E8CDC(note.unkC * unk3C[b]->unk54, 0.0f);
                    w->fn_801F61FC(unk3C[b]->unk90.unk0, unk3C[b]->unk90.unk4);
                    w->fn_vt28(true);
                    w->fn_801E8F3C(x, 0.0f, 0.0f, 3);
                    unk2C[b]->fn_vt38(w);
                }
            } else if (note.unkA == 2 && tailAt > headAt && unk4C[b] != 0) {
                w = unk5C[heads++];
                if (left) {
                    w->unk68 = 1;
                    w->fn_801F5DC8(0.5f, 0.0f, 0.0f, 1.0f, 0.0f, 3);
                } else {
                    w->unk68 = 7;
                    w->fn_801F5DC8(0.0f, 0.0f, 0.5f, 1.0f, 0.0f, 3);
                }
                w->fn_801F5CB0(unk4C[b]->unk74);
                Struct_801956F0_Color c = unkC->unk34[note.unkA];
                Struct_801F_Color color;
                fn_setColor(color, c.unk0, c.unk4, c.unk8, c.unkC);
                w->fn_801E8E20(&color, 0.0f);
                w->fn_801E8CDC(note.unkC * (c.unkC * unk4C[b]->unk54), 0.0f);
                w->fn_801F61FC(unk4C[b]->unk90.unk0, unk4C[b]->unk90.unk4);
                w->fn_vt28(true);
                w->fn_801E8F3C(x, 0.0f, 0.0f, 3);
                unk2C[b]->fn_vt38(w);
            }
            if (tailAt > headAt && unk4C[b] != 0) {
                Struct_801F4F98* t = unk84[tails];
                t->fn_801F5CB0(unk4C[b]->unk74);
                Struct_801956F0_Color c = unkC->unk34[note.unkA];
                Struct_801F_Color color;
                fn_setColor(color, c.unk0, c.unk4, c.unk8, c.unkC);
                t->fn_801E8E20(&color, 0.0f);
                t->fn_801E8CDC(note.unkC * (c.unkC * unk4C[b]->unk54), 0.0f);
                t->fn_vt28(true);
                t->fn_801E8F3C(x, 0.0f, 0.0f, 3);
                float height = fn_height(unk4C[b]);
                float length = fabsf(tailX - x) + fn_width(unk4C[b]);
                if (left) {
                    t->fn_801F5DC8(0.0f, 0.0f, 2.0f * length / height, 1.0f, 0.0f, 3);
                } else {
                    t->fn_801F5DC8(2.0f * length / height, 0.0f, 0.0f, 1.0f, 0.0f, 3);
                }
                Struct_801F_Size size;
                size.unk0 = length;
                size.unk4 = height;
                t->fn_vt24(&size);
                unk2C[b]->fn_vt38(t);
                if (++tails == 10) {
                    break;
                }
            }
        }
    }
    for (i = heads; i < 10 && unk5C[i]->unk6D; i++) {
        unk5C[i]->fn_vt28(false);
    }
    for (i = tails; i < 10 && unk84[i]->unk6D; i++) {
        unk84[i]->fn_vt28(false);
    }
}

// Gets the players' instruments ready for the stage's song
static inline void fn_readyPlayers(Struct_80195B74* stage)
{
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    int count = world->unk18C.unk4;
    for (int i = 0; i < count; i++) {
        Struct_80021F3C* p = fn_object(world->unk18C[i]);
        if (p->fn_vt44() == 0x5B) {
            static_cast<Struct_80198178*>(p->unk34)->fn_801992CC(stage);
        }
    }
}

// The winner celebrates and the other players don't
static inline void fn_setWinner(Struct_80021F3C* winner)
{
    Struct_800CB2A0* world = static_cast<Struct_800CB2A0*>(lbl_804E67C8);
    int count = world->unk18C.unk4;
    for (int i = 0; i < count; i++) {
        Struct_80021F3C* p = fn_object(world->unk18C[i]);
        if (p->fn_vt44() == 0x5B) {
            Struct_80198178* player = static_cast<Struct_80198178*>(p->unk34);
            if (p == winner) {
                player->fn_80199568(31);
            } else if (player->unk9D0 != 31) {
                player->fn_80199568(32);
            }
        }
    }
}

// 0x80198028
// RS_Begin(): loads the music and gets the players ready
int fn_80198028(gmThread* a_thread)
{
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80195B74* stage;
    if (o == 0 || o->fn_vt44() != 0x5C || (stage = static_cast<Struct_80195B74*>(o->unk34)) == 0) {
        return GM_EXCEPTION;
    }
    stage->unk36C = 1;
    stage->unk7C = lbl_804E67C8->unk64->fn_80048FD4(stage->unk74, false, 0.0f);
    if (stage->unk7C != 0) {
        stage->unk7C->fn_80047BA4();
        Struct_800477D4* music = stage->unk7C;
        music->fn_whenDone(fn_80197158, stage);
    }
    fn_readyPlayers(stage);
    return GM_OK;
}

// 0x80198178
// RS_End(): stops the game
int fn_80198178(gmThread* a_thread)
{
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0 || o->fn_vt44() != 0x5C || o->unk34 == 0) {
        return GM_EXCEPTION;
    }
    static_cast<Struct_80195B74*>(o->unk34)->fn_80196E8C();
    return GM_OK;
}

// 0x801981F8
// RS_SetWinner(player): the winner celebrates and the others don't
int fn_801981F8(gmThread* a_thread)
{
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0 || o->fn_vt44() != 0x5C || o->unk34 == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, winner, 0);
    if (winner->fn_vt44() != 0x5B) {
        return GM_EXCEPTION;
    }
    fn_setWinner(winner);
    return GM_OK;
}

// 0x80198378
void fn_80198378(gmMachine* a_machine)
{
    extern gmFunctionEntry lbl_8039DB28[3];
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039DB28, 3);
}

// The script functions the stage registers
gmFunctionEntry lbl_8039DB28[3] = {
    {"RS_Begin", fn_80198028},
    {"RS_End", fn_80198178},
    {"RS_SetWinner", fn_801981F8},
};
