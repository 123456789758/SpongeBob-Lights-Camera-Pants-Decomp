#ifndef GAME_UNK_80195A7C_H
#define GAME_UNK_80195A7C_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/util/unk_8009A140.h"
#include "engine/input/unk_80029550.h"
#include "engine/sound/unk_80047788.h"
#include "engine/util/unk_8005CC4C.h"

// Rock Bottom: The music game itself (unk_80195A7C.cpp): the stage's part, which reads a song and
// runs the game, and the staves of notes on the screen. Placeholder names throughout.

class gmMachine;
class gmThread;
class Struct_80195B74;

// A part of the song: when it starts and ends and how long a beat is
struct Struct_801956F0_Section {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
};

// An animation a player changes to, and when
struct Struct_801956F0_Sound {
    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
};
typedef Struct_80009A94<Struct_801956F0_Sound> Struct_801956F0_Sounds;

// A note: when, for how long, which buttons, whether it's been hit, and how faded it is
struct Struct_801956F0_Note {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ unsigned short unk8;
    /* 0x0A */ unsigned short unkA;  // 0 to come, 1 being held, 2 hit, 3 missed
    /* 0x0C */ float unkC;
};
typedef Struct_80009A94<Struct_801956F0_Note> Struct_801956F0_Notes;

// A script function to call, and when
struct Struct_801956F0_Event {
    /* 0x00 */ float unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
};

// An instrument: its sound, its notes at three difficulties and its animations
struct Struct_801956F0_Instrument {
    Struct_801956F0_Instrument() { unk4 = 0; }
    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ Struct_801956F0_Notes unk8[3];
    /* 0x38 */ Struct_801956F0_Sounds unk38;
};

// A color, as parts of one
struct Struct_801956F0_Color {
    // 0x80198F04
    Struct_801956F0_Color() {}
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
};

class Struct_801F4F98;  // a sprite on a screen (unk_801F4F98.h)

// The staff of notes on the screen for one player
struct Struct_801971A4 {
    Struct_801971A4();
    ~Struct_801971A4();

    // Puts it on a widget of the screen, for notes
    void fn_801972E4(Struct_80195B74* stage, Struct_801F4F98* widget,
                     Struct_801956F0_Notes* notes, float time);
    // Takes it off the screen
    void fn_801976FC();
    // Scrolls the notes
    void fn_801977BC(float dt);

    /* 0x00 */ float unk0;  // which way the notes go
    /* 0x04 */ float unk4;  // the song's time
    /* 0x08 */ unsigned int unk8;  // the first note still shown
    /* 0x0C */ Struct_80195B74* unkC;
    /* 0x10 */ Struct_801956F0_Notes* unk10;
    /* 0x14 */ Struct_801F4F98* unk14;
    /* 0x18 */ bool unk18[4];
    /* 0x1C */ Struct_8009A2A8 unk1C[4];  // the buttons' textures
    /* 0x2C */ Struct_801F4F98* unk2C[4];  // the buttons' rows
    /* 0x3C */ Struct_801F4F98* unk3C[4];  // their note heads
    /* 0x4C */ Struct_801F4F98* unk4C[4];  // their note tails
    /* 0x5C */ Struct_801F4F98* unk5C[10];  // the heads shown
    /* 0x84 */ Struct_801F4F98* unk84[10];  // the tails shown
};

// What a music game stage is made from
struct Struct_801956F0_Data : public Struct_80022270 {
    /* 0x60 */ Struct_80024768* unk60;  // its script
    /* 0x64 */ const char* unk64;  // the song's file
    /* 0x68 */ float unk68;  // how long a note takes to cross
    /* 0x6C */ float unk6C;  // how long past a note it can still be hit
    /* 0x70 */ float unk70;  // the notes' alphas
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ const char* unk80;  // the curve of the early window
    /* 0x84 */ const char* unk84;  // the curve of the late window
};

// The stage's part: the song and the game
class Struct_80195B74 : public Struct_8002CE84 {
public:
    // In fn_80195B74
    Struct_80195B74() : Struct_8002CE84(0, 4, 0) {
        unk36C = 0;
        unk78 = false;
        unk7C = 0;
        unk28 = 0.0f;
        unk2C = 1.0f / 3.0f;
        unk30 = 1.0f;
        for (int i = 0; i < 4; i++) {
            unk34[i].unk0 = 1.0f;
            unk34[i].unk4 = 1.0f;
            unk34[i].unk8 = 1.0f;
            unk34[i].unkC = 1.0f;
        }
        unk364 = 0;
        unk368 = 0;
    }
    virtual ~Struct_80195B74();
    // Runs the current state
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // Idle, waiting for the players, and playing
    virtual void fn_vt44(float dt);
    virtual void fn_vt48(float dt);
    virtual void fn_vt4C(float dt);

    // Scrolls the staves on
    void fn_scrollStaves(float dt) {
        for (int i = 0; i < 4; i++) {
            unkB4[i].fn_801977BC(dt);
        }
    }
    void fn_80195D04(Struct_80021F3C* o, Struct_801956F0_Data* data);
    // Reads the song
    void fn_80195EE0(const char* path);
    // Starts playing
    void fn_80196CC0();
    // Stops
    void fn_80196E8C();
    // The early and late windows for how well a player is doing (0 to 1)
    float fn_8019AFD4(float t) const;
    float fn_8019AFA0(float t) const;

    /* 0x28 */ float unk28;  // the song's time
    /* 0x2C */ float unk2C;  // the screen crossed each second
    /* 0x30 */ float unk30;  // how long past a note it can still be hit
    /* 0x34 */ Struct_801956F0_Color unk34[4];  // the notes' colors, by state
    /* 0x74 */ Struct_8009A2A8 unk74;  // the music
    /* 0x78 */ bool unk78;  // the music is ready
    /* 0x7C */ Struct_800477D4* unk7C;
    /* 0x80 */ Struct_80009A94<Struct_801956F0_Section> unk80;
    /* 0x90 */ Struct_8005CC4C<Struct_801956F0_Instrument> unk90;
    /* 0xA0 */ Struct_8005CC4C<Struct_801956F0_Event> unkA0;
    /* 0xB0 */ unsigned int unkB0;  // the next event
    /* 0xB4 */ Struct_801971A4 unkB4[4];
    /* 0x364 */ Struct_8002A578* unk364;
    /* 0x368 */ Struct_8002A578* unk368;
    /* 0x36C */ int unk36C;  // 0 idle, 1 waiting, 2 playing
};

// Makes a stage part for o from its data
Struct_80195B74* fn_80195B74(Struct_80021F3C* o, Struct_801956F0_Data* data);
// Registers the scripts' functions
void fn_80198378(gmMachine* a_machine);
// The scripts' functions
int fn_80198028(gmThread* a_thread);
int fn_80198178(gmThread* a_thread);
int fn_801981F8(gmThread* a_thread);

// 0x8019AE3C
// The strength of curve at t (not looping)
inline float fn_8019AE3C(const Struct_8002A578* curve, float t)
{
    t = fn_clamp(t, 0.0f, curve->unk0);
    int i = curve->fn_findKey(t);
    int j = i + 1;
    float into;
    float length;
    if (j == (int)curve->unk4.unk4) {
        j = 0;
        if (t <= curve->fn_time(0)) {
            into = t + (curve->unk0 - curve->fn_time(i));
            length = (curve->unk0 - curve->fn_time(i)) + curve->fn_time(i);
        } else {
            into = t - curve->fn_time(i);
            length = (curve->unk0 - curve->fn_time(i)) + curve->fn_time(i);
        }
    } else {
        into = t - curve->fn_time(i);
        length = curve->fn_time(j) - curve->fn_time(i);
    }
    if (length == 0.0f) {
        into = 1.0f;
    } else {
        into /= length;
    }
    float value = into * (curve->unk4[j].unk4 - curve->unk4.unk0[i].unk4) + curve->unk4.unk0[i].unk4;
    return value;
}

// 0x8019AFA0
inline float Struct_80195B74::fn_8019AFA0(float t) const
{
    if (unk368 != 0) {
        return fn_8019AE3C(unk368, t);
    }
    return 0.2f;
}

// 0x8019AFD4
inline float Struct_80195B74::fn_8019AFD4(float t) const
{
    if (unk364 != 0) {
        return fn_8019AE3C(unk364, t);
    }
    return 0.2f;
}

#endif
