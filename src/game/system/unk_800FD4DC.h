#ifndef GAME_UNK_800FD4DC_H
#define GAME_UNK_800FD4DC_H

#include "engine/unk_types.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_80098F50.h"
#include "gmUserObject.h"

// The game's saved data (unk_800FD4DC.cpp): the settings, three profiles (the players' scores, the
// groups of games and which game is picked), what has been unlocked, the movies and how the games
// are tuned, all of it written to and read from a save. Placeholder names throughout.

class gmMachine;
class gmThread;

// The number of the game with the given id, -1 if there's none (unk_800C5BDC.cpp)
int fn_800C5BF0(const char* id);

// A growable array of objects: they're copied when it grows (and with it), and destroyed when it's
// emptied. The engine's Struct_8001FEB4, with the copying it lacks.
template <class T>
struct Struct_800CAB04 {
    // The capacity a first grow starts from
    static unsigned int lbl_804E5888;

    Struct_800CAB04() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
    }
    // (growing by step objects at a time)
    Struct_800CAB04(unsigned int step) {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        unkC = step;
    }
    Struct_800CAB04(const Struct_800CAB04& v) {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        *this = v;
    }
    ~Struct_800CAB04() { fn_800CAB04(); }
    // Makes it a copy of v
    Struct_800CAB04& operator=(const Struct_800CAB04& v);

    // Adds an object at the end
    T* fn_add() {
        if (unk4 >= unk8) {
            fn_8010428C(unk4 + 1, false);
        }
        return new (&unk0[unk4++]) T;
    }
    // Destroys the objects and frees the array
    void fn_800CAB04();
    // Grows the capacity to at least n (by unkC at a time, else to a power of two)
    void fn_8010428C(unsigned int n, bool);

    /* 0x00 */ T* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

template <class T>
unsigned int Struct_800CAB04<T>::lbl_804E5888 = 2;

template <class T>
void Struct_800CAB04<T>::fn_800CAB04() {
    if (unk0 != 0) {
        for (unsigned int i = 0; i < unk4; i++) {
            unk0[i].~T();
        }
        operator delete[](unk0);
        unk0 = 0;
    }
    unk8 = 0;
    unk4 = 0;
}

template <class T>
void Struct_800CAB04<T>::fn_8010428C(unsigned int n, bool) {
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E5888 > v) {
                v = lbl_804E5888;
            }
            v--;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            cap = v + 1;
        }
        T* p = (T*)operator new[](cap * sizeof(T));
        if (unk0 != 0) {
            for (unsigned int i = 0; i < unk4; i++) {
                new (&p[i]) T(unk0[i]);
                unk0[i].~T();
            }
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

// 0x8010471C
template <class T>
Struct_800CAB04<T>& Struct_800CAB04<T>::operator=(const Struct_800CAB04& v) {
    for (unsigned int i = 0; i < unk4; i++) {
        unk0[i].~T();
    }
    if (unk8 >= v.unk4) {
        unk4 = v.unk4;
        for (unsigned int i = 0; i < unk4; i++) {
            new (&unk0[i]) T(v.unk0[i]);
        }
        return *this;
    }
    if (unk0 != 0) {
        operator delete[](unk0);
        unk0 = 0;
    }
    unk4 = v.unk4;
    unk8 = v.unk4;
    if (unk8 != 0) {
        unk0 = (T*)operator new[](unk8 * sizeof(T));
        for (unsigned int i = 0; i < unk4; i++) {
            new (&unk0[i]) T(v.unk0[i]);
        }
    }
    return *this;
}

// A game in a group: its id, the ids of its name, help and instructions texts, and whether
// several characters can play it
struct Struct_800FD4DC_Game {
    /* 0x00 */ char unk0[0x20];
    /* 0x20 */ char unk20[0x40];
    /* 0x60 */ char unk60[0x20];
    /* 0x80 */ char unk80[0x20];
    /* 0xA0 */ int unkA0;
};

// A group of games, with the scripts' functions for it (SBGameGroup)
class Struct_800FD4DC {
public:
    Struct_800FD4DC() {
        unk34 = 0;
        unk4.fn_clear();
        unk38 = 0;
    }
    ~Struct_800FD4DC();
    // Writes it out, or reads it in
    virtual void fn_vt8(Struct_80098734* a);

    // Adds the game with the given id (false if there's none)
    bool fn_800FD790(const char* id);
    // The script's object for it (made the first time)
    gmUserObject* fn_800FD8A8();
    // Takes all the games out (and, if it is the picked profile's picked group, picks again)
    void fn_clear();
    void fn_removeAll();
    // Takes a game out (false if it isn't in the group)
    bool fn_remove(const char* id);
    // Lets go of the script's object
    void fn_release() {
        if (unk34 != 0) {
            unk34->m_user = 0;
            unk34 = 0;
        }
    }
    // The index of the game with the given id (-1 if there's none), and the game (0 if there's none)
    int fn_index(const char* id) {
        for (unsigned int i = 0; i < unk4.unk4; i++) {
            if (stricmp(unk4.unk0[i]->unk0, id) == 0) {
                return i;
            }
        }
        return -1;
    }
    Struct_800FD4DC_Game* fn_game(const char* id) {
        int i = fn_index(id);
        if (i == -1) {
            return 0;
        }
        return unk4.unk0[i];
    }

    /* 0x04 */ Struct_80009A94<Struct_800FD4DC_Game*> unk4;
    /* 0x14 */ char unk14[0x20];
    /* 0x34 */ gmUserObject* unk34;
    /* 0x38 */ int unk38;
};

// The first game of a group
extern int lbl_804E5870;

// The sound and the rumble settings
class Struct_800FE83C {
public:
    Struct_800FE83C() {
        unk12 = false;
        unk11 = false;
    }
    // Sets the defaults (the first time) and applies them
    void fn_800FE83C();
    // Applies the rumble settings to the pads and the sound settings
    bool fn_800FE8C4();
    void fn_800FE928();
    // Sets the sound's volumes and its mode
    void fn_800FE95C();
    // Turns the i'th pad's rumble on or off by its setting
    void fn_800FE9EC(int i);
    // Writes it out, or reads it in
    void fn_800FEA58(Struct_80098734* a);

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ bool unk8;
    /* 0x09 */ bool unk9[4];
    /* 0x0D */ bool unkD[4];
    /* 0x11 */ bool unk11;
    /* 0x12 */ bool unk12;
};

// A player: its name, its score in each game (by the game's number), ...
class Struct_800FF250 {
public:
    // Writes it out, or reads it in
    void fn_800FEE0C(Struct_80098734* a);
    // Its score in a game (the game being played if the name is empty), and sets it
    float fn_800FF250(const char* name);
    void fn_800FF3C4(float v, const char* name);
    // The sum of its scores
    float fn_800FF2D8();
    // Sets its name
    void fn_800FF370(const char* name);
    // Starts it over
    void fn_reset(const char* name, int a) {
        fn_800FF370(name);
        for (int i = 0; i < 0x20; i++) {
            unk20[i] = 0.0f;
        }
        unkA0 = 0.5f;
        unkA8 = a;
        unkA4 = 0.0f;
    }

    /* 0x00 */ char unk0[0x20];
    /* 0x20 */ float unk20[0x20];
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ int unkA8;
};

// A profile: its players, the groups of games (and the one and the game picked), and the players
// that are doing best
class Struct_800FFF6C {
public:
    Struct_800FFF6C();
    ~Struct_800FFF6C();
    // Whether there's an i'th player, and the player (0 if there's no such player)
    bool fn_isPlayer(int i) { return i >= 0 && i < 4; }
    Struct_800FF250* fn_player(int i) { return fn_isPlayer(i) ? &unk0[i] : 0; }
    // Starts it over (the first profile has its first player picked)
    void fn_800FF500(int index);
    void fn_800FF520(int index);
    // Takes out the groups and the players that are doing best
    void fn_800FF990();
    // Writes it out, or reads it in
    void fn_800FF9E4(Struct_80098734* a);
    // The player with the given name
    Struct_800FF250* fn_800FFF6C(const char* name);
    // The game that best player picks, from how many are doing best
    int fn_800FFFEC();
    // Works out which players are doing best
    void fn_80100054();
    // The number of the i'th game of the picked group
    int fn_80100368(int i) const;
    // Adds a group (0 if it has no name or there is one)
    Struct_800FD4DC* fn_8010043C(const char* name);
    // Takes out all the groups
    bool fn_8010057C();
    // How many games there are in all the groups, and whether the picked game is the group's last
    int fn_801007DC();
    bool fn_801008CC();
    // Whether there is no game after the picked one
    bool fn_80100908();
    // The game after (or before) the picked one, and the group it's in
    int fn_80100954(int* group, bool back);
    // Whether there's an i'th group
    // The player with the given index (0 if there's none)
    Struct_800FF250* fn_playerAt(int i) {
        bool valid = i >= 0;
        if (valid) {
            valid = i < 4;
        }
        return valid ? &unk0[i] : 0;
    }
    Struct_800FD4DC* fn_group(unsigned int i) const { return unk2C0.unk0[i]; }
    // The group with the given index (0 if there's none)
    Struct_800FD4DC* fn_groupAt(unsigned int i) { return i < unk2C0.unk4 ? unk2C0.unk0[i] : 0; }
    bool fn_isGroup(int i) { return i >= 0 && i < (int)unk2C0.unk4; }
    // Picks a group (the first if there's no such), and a game
    void fn_setGroup(int i) { unk2D4 = fn_isGroup(i) ? i : 0; }
    void fn_setGame(int i) { unk2D0 = lbl_804E5870 > i ? lbl_804E5870 : i; }
    // The next group that has any games (or the one before), or -1 if there's none
    int fn_nextGroup(bool back) {
        int group = unk2D4;
        int step = back ? -1 : 1;
        int last = back ? 0 : unk2C0.unk4 - 1;
        bool found = false;
        while (group * step < last) {
            group += step;
            if (fn_group(group)->unk4.unk4 != 0) {
                found = true;
                break;
            }
        }
        return found ? group : -1;
    }
    // Picks the next game, and the one before
    int fn_80100AC4();
    void fn_80100CB4();
    // The group with the given name (-1 if there's none)
    int fn_80100DB0(const char* name);
    // Whether any player has picked a character
    bool fn_80100E3C() const;

    /* 0x00 */ Struct_800FF250 unk0[4];
    /* 0x2B0 */ Struct_80009A94<int> unk2B0;
    /* 0x2C0 */ Struct_80009A94<Struct_800FD4DC*> unk2C0;
    /* 0x2D0 */ int unk2D0;
    /* 0x2D4 */ int unk2D4;
    /* 0x2D8 */ unsigned int unk2D8;
};

// What has been unlocked of a game: whether it can be played, and three more things
struct Struct_80104274 {
    // 0x80104274
    Struct_80104274() {
        unk0 = 0;
        unk1 = 0;
        unk2 = 0;
        unk3 = 0;
    }

    /* 0x00 */ bool unk0;
    /* 0x01 */ bool unk1;
    /* 0x02 */ bool unk2;
    /* 0x03 */ bool unk3;
};

// What a prize unlocks: a game's id, and which of the three things
struct Struct_80100E9C_Entry {
    void fn_set(const char* id, int kind) {
        unk0 = id;
        unk4 = kind;
    }

    /* 0x00 */ const char* unk0;
    /* 0x04 */ int unk4;
};

// What has been unlocked, how many games have each thing, and what each prize unlocks
class Struct_80100E9C {
public:
    Struct_80100E9C();
    // Locks everything again
    void fn_80101328();
    // Unlocks the games a new game has
    void fn_801013F8();
    // Unlocks (and locks) the games for each of the ways of playing
    void fn_801014C0();
    void fn_801016EC();
    // Unlocks what the table has of the first kind, and of the second
    void fn_80101A48();
    void fn_80101BCC();
    void fn_80101D50();
    void fn_80101DD4();
    // Fills in the table
    void fn_80101F9C();
    // Writes it out, or reads it in
    void fn_80100EF0(Struct_80098734* a);
    // Whether there's such a game
    bool fn_isGame(int game) { return game > -1 && game < 0x20; }
    // Unlocks each of a game's things (if it isn't already)
    void fn_set0(int game) {
        if (fn_isGame(game) && !unk0[game].unk0) {
            unk84 = true;
            unk0[game].unk0 = true;
            unk85[0]++;
        }
    }
    void fn_set1(int game) {
        if (fn_isGame(game) && !unk0[game].unk1) {
            unk84 = true;
            unk0[game].unk1 = true;
            unk85[1]++;
        }
    }
    void fn_set2(int game) {
        if (fn_isGame(game) && !unk0[game].unk2) {
            unk84 = true;
            unk0[game].unk2 = true;
            unk85[2]++;
        }
    }
    void fn_set3(int game) {
        if (fn_isGame(game) && !unk0[game].unk3) {
            unk84 = true;
            unk0[game].unk3 = true;
            unk85[3]++;
        }
    }
    // Locks a game
    void fn_clear0(int game) {
        if (fn_isGame(game) && unk0[game].unk0) {
            unk0[game].unk0 = false;
            unk85[0]--;
        }
    }
    // Unlocks what a prize does
    void fn_unlock(Struct_80100E9C_Entry e) {
        int game = fn_800C5BF0(e.unk0);
        switch (e.unk4) {
        case 0:
            fn_set1(game);
            break;
        case 1:
            fn_set2(game);
            break;
        case 2:
            fn_set3(game);
            break;
        }
    }

    /* 0x00 */ Struct_80104274 unk0[0x20];
    /* 0x80 */ int unk80;
    /* 0x84 */ bool unk84;
    /* 0x85 */ unsigned char unk85[4];
    /* 0x8C */ Struct_80100E9C_Entry unk8C[0x37];
};

// The strings a movie's segments refer to their roles and characters by
class Struct_801021C8 {
public:
    Struct_801021C8() {
        unk0 = 0;
        unk404 = "";
    }
    // Writes it out, or reads it in
    void fn_sync(Struct_80098734* a);
    // Where it has the string (adding it if it hasn't)
    short fn_801021C8(const char* s);
    // The string at i (the empty one if i is negative)
    const char* fn_8010229C(int i);

    /* 0x00 */ short unk0;
    /* 0x02 */ char unk2[0x400];
    /* 0x404 */ Struct_8009A2A8 unk404;
};

// A movie's segment: who plays each role, the names of the roles and of the characters that play
// them
struct Struct_801027E4_Segment {
    Struct_801027E4_Segment();
    // Writes it out, or reads it in
    void fn_801022BC(Struct_80098734* a);

    /* 0x00 */ Struct_8009A2A8 unk0[0x1A];
    /* 0x68 */ short unk68;
    /* 0x6A */ short unk6A[0x1A];
    /* 0x9E */ short unk9E[0x1A];
    /* 0xD4 */ Struct_801021C8* unkD4;
    /* 0xD8 */ bool unkD8;
    /* 0xD9 */ bool unkD9;
};

// A movie: its segments
class Struct_801027E4 {
public:
    Struct_801027E4();
    ~Struct_801027E4() { unk4.fn_800CAB04(); }
    // Adds a segment
    void fn_801027E4(const char* name);
    // The segment with the given name, and the i'th one
    Struct_801027E4_Segment* fn_8010296C(const char* name);
    Struct_801027E4_Segment* fn_80102A1C(unsigned int i);
    // Whether all its segments are done
    bool fn_80102A40();
    // Writes it out, or reads it in
    void fn_80102A8C(Struct_80098734* a);

    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ Struct_800CAB04<Struct_801027E4_Segment> unk4;
    /* 0x14 */ Struct_801021C8 unk14;
};

// How a game is tuned: its number, the best score, and how it scales by difficulty
class Struct_80103BA8 {
public:
    // Writes it out, or reads it in (or skips it)
    void fn_801032AC(Struct_80098734* a);
    void fn_801036E8(Struct_80098734* a);

    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8[3];
    /* 0x14 */ float unk14[3];
    /* 0x20 */ float unk20;
};

// The movies (emptied when they go)
class Struct_80102F18_Movies : public Struct_800CAB04<Struct_801027E4> {
public:
    Struct_80102F18_Movies(unsigned int step) : Struct_800CAB04<Struct_801027E4>(step) {}
    ~Struct_80102F18_Movies() { fn_800CAB04(); }
};

// The game's data
class Struct_80102F18 {
public:
    Struct_80102F18();
    Struct_800FFF6C* fn_profile() { return &unk38[unkB10]; }
    // Starts everything over
    void fn_800FE4CC();
    void fn_800FE540();
    void fn_800FE58C();
    // Writes it all out, or reads it all in
    void fn_800FE608(Struct_80098734* a);
    void fn_800FE6A8(Struct_80098734* a);
    // The movies: adds one, finds one, and writes them out or reads them in
    void fn_80102F18(const char* name);
    Struct_801027E4* fn_80103010(const char* name);
    void fn_801030A0(Struct_80098734* a);
    // How the games are tuned: writes them out or reads them in, adds one and finds one
    void fn_801038E8(Struct_80098734* a);
    void fn_80103AE8(int game, float a, float b, float c, float d, float e, float f, float g,
                     float h);
    Struct_80103BA8* fn_80103BA8(int game);
    // The best game for the profile's players (0 if none)
    bool fn_80103BF0(Struct_8009A2A8* name);
    // Whether the movie with the given name can be played
    bool fn_80103EB0(const char* name);

    /* 0x00 */ Struct_80102F18_Movies unk0;
    /* 0x10 */ Struct_80009A94<Struct_80103BA8> unk10;
    /* 0x20 */ int unk20;
    /* 0x24 */ Struct_800FE83C unk24;
    /* 0x38 */ Struct_800FFF6C unk38[3];
    /* 0x8CC */ Struct_80100E9C unk8CC;
    /* 0xB10 */ int unkB10;
    /* 0xB14 */ bool unkB14;
};

// The game's data
extern Struct_80102F18* lbl_804E69C0;
// The sizes the level's memory is worked out from (the first two are its rooms and the objects in
// each)
extern unsigned int lbl_804E6A08;
extern unsigned int lbl_804E6A0C;
extern int lbl_804E6A10;

// Registers the scripts' functions for a group
void fn_800FE3B8(gmMachine* a_machine);

#endif
