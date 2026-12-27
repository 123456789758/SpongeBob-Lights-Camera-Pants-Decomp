#ifndef GAME_UNK_800CB2A0_H
#define GAME_UNK_800CB2A0_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/system/unk_800CACC4.h"
#include "game/rendering/unk_801CFC2C.h"

// The game's level (unk_800CB2A0.cpp): the world with the players, their texture aliases, music and
// movies added, and the scripts' functions for it. Placeholder names throughout.

class gmMachine;
class Struct_801027E4;

// A texture alias: the name it stands for, and whether that is an alias too
struct Struct_800D1738_Value {
    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ bool unk4;
};

// The level: the players' objects, the texture aliases (by name, and what the players' own are
// prefixed with), the music playing and the movie being played
class Struct_800CB2A0 : public Struct_8005DF84 {
public:
    Struct_800CB2A0();
    virtual ~Struct_800CB2A0();
    // Loads the level, and unloads it
    virtual bool fn_vt10(const char* name);
    virtual bool fn_vt14();
    // Makes a room from its data (only the level's own type)
    virtual Struct_8006E550* fn_vt3C(Struct_80022270_Chunk* data);
    // Whether the player has gone through the door, ...
    virtual bool fn_vt54();
    virtual bool fn_vt58(unsigned int mask);
    virtual bool fn_vt5C();
    // Steps it on by dt, and draws it
    virtual void fn_vt64(float dt);
    virtual void fn_vt68();
    // Makes its collision world
    virtual Struct_8001ED98* fn_vt6C();
    // Whether a button has been pressed, and whether it can be played
    virtual bool fn_vt70(int button, bool x);
    virtual int fn_vt74();
    // How many of the objects in the room or object with the given name have any of the flags
    virtual int fn_vt80(const char* name, unsigned int mask);
    virtual void fn_vt84(bool b);

    // The players' objects
    const Struct_80009A94<Struct_80026CAC>& fn_players() const { return unk18C; }

    // Plays the sound with the given name from time (the music playing is stopped, or paused if x;
    // if restore, it plays on when the sound is done)
    Struct_800477D4* fn_800CBA54(float time, const char* name, bool restore, bool x);
    // Stops the music
    void fn_800CBBDC(float fade);
    // Adds a player's object, and takes it out
    bool fn_800CBCEC(Struct_80021F3C* o);
    void fn_800CBD7C(Struct_80021F3C* o);
    // The pad the i'th player's object uses
    int fn_800CBE1C(int i);
    // Adds an object to the second list, and takes it out
    bool fn_800CBE88(Struct_80021F3C* o);
    void fn_800CBF04(Struct_80021F3C* o);
    // Loads a texture alias file (false if it can't)
    bool fn_800CBFB8(const char* path);
    // What name is aliased to
    Struct_8009A2A8 fn_800CC238(const char* name);
    // Whether the players' objects are...
    void fn_800CC308(bool b);
    // Whether any of the players press button
    bool fn_800CC390(unsigned char button, bool anyIfNone);
    // Sets the scripts' prefix on the aliases of a player's textures for the given character
    void fn_800CC930(const char* character);
    void fn_800CCA24(const char* difficulty, const char* name, const char* character);
    int fn_800CCCA4(const char* name);
    // Calls the movie callbacks
    void fn_800CD0A4(const char* segment);
    void fn_800CD4A4();
    void fn_800CD74C(int i);
    // Whether a segment of the movie being played can be played, and whether all of it can
    bool fn_segmentPlayable(const char* segment);
    bool fn_moviePlayable();
    // Puts the players' objects where the pads they use are
    void fn_800CDB58();
    void fn_800CC810();

    // The music's name, and the music and the sound playing
    /* 0x170 */ Struct_8009A2A8 unk170;
    /* 0x174 */ Struct_800477D4* unk174;
    /* 0x178 */ Struct_800477D4* unk178;
    /* 0x17C */ Struct_80009A94<Struct_80021F3C*> unk17C;
    // The players' objects
    /* 0x18C */ Struct_80009A94<Struct_80026CAC> unk18C;
    /* 0x19C */ Struct_80009A94<Struct_80026CAC> unk19C;
    /* 0x1AC */ Struct_800CAF40<Struct_800D1738_Value> unk1AC;
    /* 0x1B8 */ Struct_8009A2A8 unk1B8;
    /* 0x1BC */ int unk1BC;
    /* 0x1C0 */ bool unk1C0;
    /* 0x1C1 */ bool unk1C1;
    /* 0x1C4 */ Struct_801CFCE0 unk1C4;
    /* 0x21C */ bool unk21C;
    /* 0x220 */ int unk220;
    /* 0x224 */ Struct_80026CAC unk224;
    /* 0x228 */ Struct_801027E4* unk228;
};

// Adds the scripts' functions for the music and the level to a_machine
void fn_800D16D4(gmMachine* a_machine);

#endif
