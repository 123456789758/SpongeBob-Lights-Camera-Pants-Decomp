#ifndef GAME_UNK_8016D018_H
#define GAME_UNK_8016D018_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"

// Goo-ladiators: The pinball riders' computer player (unk_8016D018.cpp): it decides where a rider
// goes and whether it throws its goo. It stays away from the edge of the table, goes around what's
// in the way, fetches items and chases other riders. The names are made up.

class Struct_8014AAD8;
class Struct_801506B8;
struct Struct_801506B8_Skill;
struct Struct_8014DA88_Data;

// The box around an object, as the player reads it (a collision object of unk_80009DAC.cpp)
struct Struct_8016CFF8_Box {
    /* 0x00 */ char unk0[0x30];
    // Its middle and its half size
    /* 0x30 */ Struct_80007C74 unk30;
    /* 0x3C */ Struct_80007C74 unk3C;
};

// What the player keeps about a choice it makes every so often
struct Struct_8016D018 {
    Struct_8016D018();

    // When it was last on, which half of the period it's in, and what it chose
    /* 0x00 */ float unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ bool unk8;
};

// What a computer player is doing: wandering, getting away from the edge, going around something,
// going after its target, fetching an item, or nothing yet
enum Struct_8016D034_State {
    kStateWander,
    kStateEscape,
    kStateAvoid,
    kStateChase,
    kStateFetch,
    kStateNone
};

// The computer player of a rider
class Struct_8016D034 {
public:
    Struct_8016D034();
    virtual ~Struct_8016D034();

    // Stops the turn it's doing
    void fn_8016D15C();
    // Where the object it's a part of will be in t (k is how much of its stopping distance counts)
    Struct_80007C74 fn_8016D618(float t, float k);
    // Starts it wandering
    void fn_8016D674();
    // Changes its state
    void fn_8016D698(int state);
    // Its state
    Struct_8016D034_State fn_state() const { return unk4; }
    // Every so often, on starting to chase, sets the first of its flags
    void fn_8016D75C();
    // Gives it a target to remember (if there's one)
    void fn_8016D7A0(const Struct_80026CAC* target);
    // Steps it on by dt
    void fn_8016D7B4(float dt);
    // Whether it has to get away from the edge
    bool fn_8016DB24();
    // Whether something is in its way (it remembers what)
    bool fn_8016E08C();
    // Chooses its state
    void fn_8016E1D4();
    // Whether its target is within margin of the edge
    bool fn_8016E3D8(float margin);
    // Its target's object (0 if it's gone)
    Struct_80021F3C* fn_8016E478() const;
    // Thinks again about its target
    void fn_8016E4CC();
    // The states: chasing its target
    void fn_8016E688(float dt);
    // Whether something at `to` from it is ahead along dir, within maxDist and width of the line
    bool fn_8016ECBC(const Struct_80007C74* dir, const Struct_80007C74* to, float maxDist, float width);
    // Going around what's in the way, getting away from the edge and wandering
    void fn_8016EFCC(float dt);
    void fn_8016F2E4(float dt);
    void fn_8016F540(float dt);
    // Goes to the point it's set
    void fn_8016FFF8(float rate, float dt);
    // Whether it's getting away from the edge or going around something
    bool fn_80170214();
    // Sets where it wants to go (slowed down if it's hit, or pausing)
    void fn_80170234(const Struct_80007C74* v);
    // Turns it towards dir, at most half a turn a second
    void fn_801703EC(float dt, const Struct_80007C74* dir);
    // Looks for an item to fetch
    void fn_80170678();
    // Aims at o (leading it, if it's a rider)
    void fn_801707BC(Struct_80021F3C* o);
    // Sets the point it goes to
    void fn_80170C5C(const Struct_80007C74* p);
    // How long it waits before it throws its goo again
    float fn_80170C70(float f);
    // Looks for a new target
    void fn_80170DC4(float dt);
    // Whether the object h is one it can go after
    bool fn_80171440(Struct_80026CAC h);
    // How far its goo reaches (1 if it has none)
    float fn_801714B8();
    // The state: fetching an item
    void fn_80171518(float dt);
    // Decides whether to charge
    void fn_801715C4(float dt);
    // How far p is from the middle of the table
    float fn_801717E0(const Struct_80007C74* p);
    // The table's part
    Struct_8014AAD8* fn_801718EC() const;
    // Whether something's pushed the rider
    bool fn_80171910();
    // The handle of its object, its rider's part and its object
    Struct_80026CAC fn_80171940();
    Struct_801506B8* fn_8017194C() const;
    Struct_80021F3C* fn_80171970() const;
    // How fast its rider can go
    float fn_801719C4();
    // Where it is (on the floor), its speed and its numbers
    Struct_80007C74 fn_80171A30() const;
    Struct_80007C74* fn_80171AA0() const;
    Struct_801506B8_Skill* fn_80171AFC() const;
    // How long it charges at its target
    float fn_80171B58();
    // Whether another rider is already after it (which it then goes after)
    bool fn_80171BE0();
    // How long it waits before it goes for an item, how far it looks and how far it keeps from the
    // edge
    float fn_80171CFC() const;
    float fn_80171D58();
    float fn_80171DE0() const;
    // How good it is (0 to 1)
    float fn_80171E3C();
    // The i'th choice it makes once a period (on for timeout after the last time it was chosen)
    bool fn_80171ED0(int i, float dt, float period, float timeout, float chance);
    // Whether it fails the same roll, and whether it passes it
    bool fn_80171FD4(float chance);
    bool fn_80172004(float chance);
    // want, unless it's true and a roll beats how good it is (at least chance)
    bool fn_80172028(bool want, float chance);
    // Sets whose player it is
    void fn_8017215C(const Struct_80026CAC* owner);

    // Turns for duration, by angle from where it faces
    void fn_startTurn(float duration, float angle, int kind);
    // Does its turn while it's wandering
    void fn_turnStep(float dt);

    // Its state
    /* 0x04 */ Struct_8016D034_State unk4;
    // Whether it throws its goo, and whether it charges
    /* 0x08 */ bool unk8;
    /* 0x09 */ bool unk9;
    /* 0x0A */ bool unkA;
    // Where it wants to go
    /* 0x0C */ Struct_80007C74 unkC;
    // How many more times it has turned one way than the other
    /* 0x18 */ int unk18;
    // Which way it faces
    /* 0x1C */ Struct_80007C74 unk1C;
    // How far off it aims
    /* 0x28 */ float unk28;
    // The point it goes to
    /* 0x2C */ Struct_80007C74 unk2C;
    // Its target, and the one it remembers
    /* 0x38 */ Struct_80026CAC unk38;
    /* 0x3C */ Struct_80026CAC unk3C;
    // Time until it may pause again, the pause left and how long it was
    /* 0x40 */ float unk40;
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;
    // Time since it looked for a target, when its state last changed and time since it started
    // chasing
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50;
    /* 0x54 */ float unk54;
    /* 0x58 */ float unk58;
    /* 0x5C */ Struct_80026CAC unk5C;
    // The turn it's doing: the angle it starts from, how long it's been, how long it lasts, how far
    // it turns, and which kind it is (0 none)
    /* 0x60 */ float unk60;
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ int unk70;
    // Time since it was made, and in its state
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    // Time going around something, and which way round (0 not chosen)
    /* 0x7C */ float unk7C;
    /* 0x80 */ int unk80;
    // What's in its way
    /* 0x84 */ Struct_80026CAC unk84;
    /* 0x88 */ Struct_8016D018 unk88[1];
    // Its object
    /* 0x94 */ Struct_80026CAC unk94;
};

// Takes the table's middle and size from its data
void fn_8016D12C(Struct_8014DA88_Data* data);
// Where the rider object o will be in t, if it keeps its speed and slows down
Struct_80007C74 fn_8016D17C(Struct_80021F3C* o, float t, float k);
// Whether a player other than self in table is after h
bool fn_80170D08(const Struct_8014AAD8* table, Struct_80026CAC h, Struct_8016D034* self);

#endif
