// The file name is made up (the original's isn't known).
// The game's saved data: the sound and rumble settings, the three profiles (each with the four
// players' scores in every game, the groups of games the script sets up and the game picked), what
// has been unlocked, the movies' segments and how the games are tuned, with all of it written to
// and read from a save. The scripts' functions for the groups of games (SBGameGroup: AddGame,
// RemoveGame and so on) are here too. The names are made up.
#include "game/system/unk_800FD4DC.h"
#include "game/system/unk_800C5BDC.h"
#include "game/unk_ids.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/system/unk_8002096C.h"
#include "engine/input/unk_80029550.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/sound/unk_8007490C.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "gmUserObject.h"
#include <dolphin/os.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

gmType lbl_804E6A00;
gmType lbl_804E6A04;
unsigned int lbl_804E6A08;
unsigned int lbl_804E6A0C;
int lbl_804E6A10;

// The game picked first for each of the ways of playing
#pragma explicit_zero_data on
int lbl_804E5870 = 0;
#pragma explicit_zero_data off
// (with the ids of texts and of games that aren't used by name: other files have the same list)
const char* lbl_804E5874 = "mg_0003";
const char* lbl_804E5878 = "mg_0097";
// A number the other way round
static inline unsigned int fn_swap(unsigned int v) {
    return (v << 24) | ((v & 0xFF00) << 8) | ((v >> 8) & 0xFF00) | (v >> 24);
}

static inline int fn_swap(int v) {
    return (v << 24) | ((v & 0xFF00) << 8) | ((v >> 8) & 0xFF00) | ((v >> 24) & 0xFF);
}

static inline short fn_swap(short v) {
    return (v << 8) | ((v >> 8) & 0xFF);
}

// A value in the save's order (turned round if the save is the other way round)
static inline int fn_order(Struct_80098734* a, int v) {
    if (a->unk10 != 0) {
        v = fn_swap(v);
    }
    return v;
}

static inline unsigned int fn_order(Struct_80098734* a, unsigned int v) {
    long turned = a->unk10;
    if (turned != 0) {
        v = fn_swap(v);
    }
    return v;
}

static inline short fn_order(Struct_80098734* a, short v) {
    if (a->unk10 != 0) {
        v = fn_swap(v);
    }
    return v;
}

static inline float fn_order(Struct_80098734* a, float v) {
    if (a->unk10 != 0) {
        *(unsigned int*)&v = fn_swap(*(unsigned int*)&v);
    }
    return v;
}

// Writes a value out
template <class T>
static inline void fn_writeValue(Struct_80098734* a, const T& v) {
    T t = fn_order(a, v);
    a->fn_write(&t, sizeof(T));
}

static inline void fn_writeValue(Struct_80098734* a, unsigned int v) {
    unsigned int t = fn_order(a, v);
    a->fn_write(&t, sizeof(t));
}

static inline void fn_writeValue(Struct_80098734* a, short v) {
    short t = fn_order(a, v);
    a->fn_write(&t, sizeof(t));
}

static inline void fn_writeByte(Struct_80098734* a, char c) {
    a->fn_write(&c, 1);
}

// Reads a value in
static inline void fn_readValue(Struct_80098734* a, unsigned int& v) {
    a->fn_read(&v, 4);
    if (a->unk10 != 0) {
        v = fn_swap(v);
    }
}

static inline void fn_readValue(Struct_80098734* a, int& v) {
    a->fn_read(&v, 4);
    if (a->unk10 != 0) {
        v = fn_swap(v);
    }
}

static inline void fn_readValue(Struct_80098734* a, short& v) {
    a->fn_read(&v, 2);
    if (a->unk10 != 0) {
        v = fn_swap(v);
    }
}

static inline void fn_readValue(Struct_80098734* a, float& v) {
    a->fn_read(&v, 4);
    if (a->unk10 != 0) {
        *(unsigned int*)&v = fn_swap(*(unsigned int*)&v);
    }
}

static inline void fn_readByte(Struct_80098734* a, char& c) {
    a->fn_read(&c, 1);
}

static inline char fn_readByte(Struct_80098734* a) {
    char c;
    a->fn_read(&c, 1);
    return c;
}

// Copies a name into a buffer of size n (always ending it)
static inline void fn_copyName(char* dst, const char* src, int n) {
    strncpy(dst, src, n - 1);
    if (strlen(src) > n - 1) {
        dst[n - 1] = 0;
    }
}

// The scripts' functions for a group of games

// GM_CHECK_STRING_PARAM, giving the string object instead of its characters
#define GM_CHECK_STRING_OBJECT_PARAM(VAR, PARAM) \
    if (GM_THREAD_ARG->ParamType((PARAM)) != GM_STRING) { return GM_EXCEPTION; } \
    gmStringObject* VAR = (gmStringObject*)GM_OBJECT(GM_THREAD_ARG->ParamRef((PARAM)));

// The group of the script's this (0 if it isn't one)
static inline Struct_800FD4DC* fn_groupOf(gmThread* a_thread) {
    return (Struct_800FD4DC*)a_thread->ThisUserCheckType(lbl_804E6A04);
}

Struct_800FD4DC::~Struct_800FD4DC() {
    fn_release();
    fn_removeAll();
}

// Takes out the games (without the profile knowing)
void Struct_800FD4DC::fn_clear() {
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        delete unk4.unk0[i];
    }
    unk4.fn_clear();
    unk38 = 0;
    lbl_804E6A08 = unk38;
}

// Takes out the games, and if this is the picked profile's group, picks the group's first game
void Struct_800FD4DC::fn_removeAll() {
    fn_clear();
    int i = lbl_804E69C0->fn_profile()->fn_80100DB0(unk14);
    if (i >= 0) {
        Struct_800FFF6C* profile = lbl_804E69C0->fn_profile();
        if (profile->unk2D4 == i) {
            profile->fn_80100CB4();
        }
    }
}

// Takes out the game with the id (false if there's none), and if this is the picked profile's group,
// picks the game before if it was the one picked or before it
bool Struct_800FD4DC::fn_remove(const char* id) {
    int i = fn_index(id);
    if (i == -1) {
        return false;
    }
    unk4.fn_eraseOrdered(i);
    unk38 = unk4.unk4;
    lbl_804E6A08 = unk38;
    int group = lbl_804E69C0->fn_profile()->fn_80100DB0(unk14);
    if (group >= 0) {
        Struct_800FFF6C* profile = lbl_804E69C0->fn_profile();
        if (profile->unk2D4 == group) {
            int game = profile->unk2D0;
            if (unk38 == 0) {
                profile->fn_80100CB4();
            } else if (i < game) {
                profile->fn_setGame(game - 1);
            } else if (i == game) {
                if (i == 0) {
                    profile->fn_80100CB4();
                } else {
                    profile->fn_setGame(game - 1);
                }
            }
        }
    }
    return true;
}

// Whether the movies can't be played
extern unsigned char lbl_804E69BC;

// 0x800FD4DC
// Writes the group out, or reads it in
void Struct_800FD4DC::fn_vt8(Struct_80098734* a) {
    if (a->unk18) {
        const char* name = unk14;
        for (int i = 0; i < 0x20; i++) {
            fn_writeByte(a, name[i]);
        }
        int count = unk38;
        fn_writeValue(a, (unsigned int)count);
        Struct_80009A94<Struct_800FD4DC_Game*> games = unk4;
        for (int i = 0; i < count; i++) {
            const char* id = games[i]->unk0;
            for (int j = 0; j < 0x20; j++) {
                fn_writeByte(a, id[j]);
            }
        }
    } else {
        int count;
        fn_readValue(a, count);
        for (int i = 0; i < count; i++) {
            char c;
            char id[0x20];
            for (int j = 0; j < 0x20; j++) {
                fn_readByte(a, c);
                id[j] = c;
            }
            fn_800FD790(id);
        }
    }
}

// 0x800FD790
// Adds the game with the id (false if there is none)
bool Struct_800FD4DC::fn_800FD790(const char* id) {
    int i = fn_800C5BF0(id);
    if (i != -1) {
        const Struct_80397438* src = fn_800C5BDC(i);
        Struct_800FD4DC_Game* g = new Struct_800FD4DC_Game;
        strncpy(g->unk0, src->unk0, 0x1F);
        g->unk0[0x1F] = 0;
        strncpy(g->unk20, src->unk20, 0x3F);
        g->unk20[0x1F] = 0; //! @bug: ends the name at 0x1F, not at 0x3F
        strncpy(g->unk60, src->unk60, 0x1F);
        g->unk0[0x1F] = 0; //! @bug: ends the id again, not the help id
        strncpy(g->unk80, src->unk80, 0x1F);
        g->unk0[0x1F] = 0; //! @bug: ends the id again, not the instructions id
        g->unkA0 = src->unkE0;
        unk4.fn_80009A94(g);
        unk38 = unk4.unk4;
        lbl_804E6A08 = unk38;
        return true;
    }
    return false;
}

// 0x800FD8A8
// The script's object for the group (made the first time)
gmUserObject* Struct_800FD4DC::fn_800FD8A8() {
    if (unk34 != 0) {
        return unk34;
    }
    unk34 = lbl_804E6770->AllocUserObject(this, lbl_804E6A00);
    return unk34;
}

// 0x800FD8F8
// Adds a game to the group: AddGame(id)
static int fn_800FD8F8(gmThread* a_thread) {
    Struct_800FD4DC* g = (Struct_800FD4DC*)a_thread->ThisUserCheckType(lbl_804E6A04);
    if (g != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_OBJECT_PARAM(id, 0);
        if (g->fn_800FD790(*id)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800FDAA0
// Takes a game out of the group: RemoveGame(id)
static int fn_800FDAA0(gmThread* a_thread) {
    Struct_800FD4DC* g = fn_groupOf(a_thread);
    if (g != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(id, 0);
        if (g->fn_remove(id)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800FDCCC
// Takes all the games out of the group: RemoveAllGames()
static int fn_800FDCCC(gmThread* a_thread) {
    Struct_800FD4DC* g = fn_groupOf(a_thread);
    if (g != 0) {
        GM_CHECK_NUM_PARAMS(0);
        g->fn_removeAll();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800FDE18
// Gives the id of the name of the game with the given id
static int fn_800FDE18(gmThread* a_thread) {
    Struct_800FD4DC* g = (Struct_800FD4DC*)a_thread->ThisUserCheckType(lbl_804E6A04);
    if (g != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_OBJECT_PARAM(id, 0);
        Struct_800FD4DC_Game* game = g->fn_game(*id);
        if (game != 0) {
            a_thread->PushNewString(game->unk20);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800FDF78
// Gives the id of the help of the game with the given id
static int fn_800FDF78(gmThread* a_thread) {
    Struct_800FD4DC* g = (Struct_800FD4DC*)a_thread->ThisUserCheckType(lbl_804E6A04);
    if (g != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_OBJECT_PARAM(id, 0);
        Struct_800FD4DC_Game* game = g->fn_game(*id);
        if (game != 0) {
            a_thread->PushNewString(game->unk60);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800FE0D8
// Gives the id of the instructions of the game with the given id
static int fn_800FE0D8(gmThread* a_thread) {
    Struct_800FD4DC* g = (Struct_800FD4DC*)a_thread->ThisUserCheckType(lbl_804E6A04);
    if (g != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_OBJECT_PARAM(id, 0);
        Struct_800FD4DC_Game* game = g->fn_game(*id);
        if (game != 0) {
            a_thread->PushNewString(game->unk80);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800FE238
// Whether the game with the given id can be played by several characters
static int fn_800FE238(gmThread* a_thread) {
    Struct_800FD4DC* g = (Struct_800FD4DC*)a_thread->ThisUserCheckType(lbl_804E6A04);
    if (g != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_OBJECT_PARAM(id, 0);
        Struct_800FD4DC_Game* game = g->fn_game(*id);
        if (game != 0) {
            a_thread->PushInt(game->unkA0);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

static gmFunctionEntry lbl_8039B9B0[] = {
    {"AddGame", fn_800FD8F8},
    {"RemoveGame", fn_800FDAA0},
    {"RemoveAllGames", fn_800FDCCC},
    {"GetGameNameStringId", fn_800FDE18},
    {"GetGameHelpStringId", fn_800FDF78},
    {"GetGameInstructionsStringId", fn_800FE0D8},
    {"GetGameHasMultiCharacter", fn_800FE238},
};

// 0x800FE38C
// The script lets go of a group (nothing is marked)
static void fn_800FE38C(gmMachine* a_machine, gmUserObject* a_object, unsigned int a_mark) {
}

// 0x800FE390
static void fn_800FE390(gmMachine* a_machine, gmUserObject* a_object, unsigned int a_mark) {
    if (a_object->m_user != 0) {
        static_cast<Struct_800FD4DC*>(a_object->m_user)->fn_release();
    }
}

// 0x800FE3B8
// Registers the groups' type with its functions
void fn_800FE3B8(gmMachine* a_machine) {
    lbl_804E6A04 = a_machine->CreateUserType("SBGameGroup");
    lbl_804E6A00 = lbl_804E6A04;
    a_machine->RegisterTypeLibrary(lbl_804E6A00, lbl_8039B9B0, 7);
    a_machine->RegisterUserCallbacks(lbl_804E6A00, fn_800FE38C, fn_800FE390, 0);
}

// 0x800FE430
Struct_80102F18::Struct_80102F18() : unk0(8) {
    unkB10 = 0;
    unkB14 = false;
    unk20 = 0;
}

// 0x800FE4CC
// Puts everything back as a new game has it
void Struct_80102F18::fn_800FE4CC() {
    unk24.fn_800FE83C();
    for (unsigned int i = 0; i < 3; i++) {
        unk38[i].fn_800FF500(i);
    }
    unk8CC.fn_80101328();
    unk20 = 0;
}

// 0x800FE540
// Takes the groups out of every profile
void Struct_80102F18::fn_800FE540() {
    for (unsigned int i = 0; i < 3; i++) {
        unk38[i].fn_800FF990();
    }
}

// 0x800FE58C
// Puts the profiles back as a new game has them, and forgets the movies
void Struct_80102F18::fn_800FE58C() {
    for (unsigned int i = 0; i < 3; i++) {
        unk38[i].fn_800FF520(i);
    }
    unk8CC.fn_80101328();
    unk0.fn_800CAB04();
    unkB10 = 0;
    unkB14 = false;
    unk20 = 0;
}

// 0x800FE608
// Writes the data out, or reads it in
void Struct_80102F18::fn_800FE608(Struct_80098734* a) {
    unk24.fn_800FEA58(a);
    for (unsigned int i = 0; i < 3; i++) {
        unk38[i].fn_800FF9E4(a);
    }
    unk8CC.fn_80100EF0(a);
    fn_800FE6A8(a);
    fn_801030A0(a);
    fn_801038E8(a);
}

// 0x800FE6A8
// Writes out (or reads in) the profile picked
void Struct_80102F18::fn_800FE6A8(Struct_80098734* a) {
    if (a->unk18) {
        fn_writeValue(a, (unsigned int)unkB10);
        a->fn_write(&unkB14, sizeof(unkB14));
    } else {
        unsigned int type = 0;
        fn_readValue(a, type);
        unkB10 = type;
        a->fn_read(&unkB14, sizeof(unkB14));
    }
}

// 0x800FE83C
// The sound and the rumble: the defaults if it has none yet, then as it is
void Struct_800FE83C::fn_800FE83C() {
    if (!unk12) {
        unk0 = 1.0f;
        unk4 = 1.0f;
        unk8 = OSGetSoundMode() == 1;
        for (int i = 0; i < 4; i++) {
            unkD[i] = 0;
            unk9[i] = 1;
        }
        unk12 = 1;
    }
    fn_800FE928();
}

// 0x800FE8C4
// Applies the rumble settings to the pads, and the sound
bool Struct_800FE83C::fn_800FE8C4() {
    if (unk11) {
        for (int i = 0; i < 4; i++) {
            fn_800FE9EC(i);
        }
    }
    fn_800FE95C();
    return true;
}

// 0x800FE928
void Struct_800FE83C::fn_800FE928() {
    fn_800FE95C();
    unk11 = 1;
}

// 0x800FE95C
// The sound's volumes and whether it's in stereo
void Struct_800FE83C::fn_800FE95C() {
    Struct_8007490C* const sound = lbl_804E6758;
    sound->fn_vt84(unk0);
    sound->fn_vt80(unk4);
    sound->fn_vtAC(unk8);
    OSSetSoundMode(unk8 != 0);
}

// 0x800FE9EC
// Turns the rumble of a pad on or off (once the pad is there)
void Struct_800FE83C::fn_800FE9EC(int i) {
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, -1);
    if (pad != 0) {
        pad->fn_80029938(4, unk9[i]);
        unk11 = 0;
    }
}

// 0x800FEA58
// Writes the settings out, or reads them in
void Struct_800FE83C::fn_800FEA58(Struct_80098734* a) {
    if (a->unk18) {
        fn_writeValue(a, unk0);
        fn_writeValue(a, unk4);
        fn_writeByte(a, unk8);
        for (int i = 0; i < 4; i++) {
            fn_writeByte(a, unkD[i]);
            fn_writeByte(a, unk9[i]);
        }
    } else {
        char c;
        fn_readValue(a, unk0);
        fn_readValue(a, unk4);
        // (the sound mode isn't taken from the save)
        fn_readByte(a, c);
        for (int i = 0; i < 4; i++) {
            fn_readByte(a, c);
            unkD[i] = c != 0;
            fn_readByte(a, c);
            unk9[i] = c != 0;
        }
    }
}

// 0x800FEE0C
// Writes the player out, or reads it in
void Struct_800FF250::fn_800FEE0C(Struct_80098734* a) {
    if (a->unk18) {
        for (int i = 0; i < 0x20; i++) {
            fn_writeByte(a, unk0[i]);
        }
        for (int i = 0; i < 0x20; i++) {
            fn_writeValue(a, unk20[i]);
        }
        fn_writeValue(a, unkA0);
        fn_writeValue(a, unkA8);
        fn_writeValue(a, unkA4);
    } else {
        char c;
        for (int i = 0; i < 0x20; i++) {
            fn_readByte(a, c);
            unk0[i] = c;
        }
        for (int i = 0; i < 0x20; i++) {
            fn_readValue(a, unk20[i]);
        }
        fn_readValue(a, unkA0);
        fn_readValue(a, unkA8);
        fn_readValue(a, unkA4);
    }
}

// 0x800FF250
// The player's score in a game (the one being played if the id is empty)
float Struct_800FF250::fn_800FF250(const char* id) {
    if (strlen(id) != 0) {
        return unk20[fn_800C5BF0(id)];
    }
    if (lbl_804E67C8 != 0) {
        return unk20[fn_800C5BF0(lbl_804E67C8->unk14->unkC)];
    }
    return 0.0f;
}

// 0x800FF2D8
// The sum of the player's scores
float Struct_800FF250::fn_800FF2D8() {
    float total = 0.0f;
    for (int i = 0; i < 0x20; i++) {
        total += unk20[i];
    }
    return total;
}

// 0x800FF370
void Struct_800FF250::fn_800FF370(const char* name) {
    fn_copyName(unk0, name, 0x20);
}

// 0x800FF3C4
void Struct_800FF250::fn_800FF3C4(float v, const char* id) {
    if (strlen(id) != 0) {
        unk20[fn_800C5BF0(id)] = v;
        return;
    }
    if (lbl_804E67C8 != 0) {
        unk20[fn_800C5BF0(lbl_804E67C8->unk14->unkC)] = v;
    }
}

// 0x800FF450
Struct_800FFF6C::Struct_800FFF6C() {
    unk2D8 = 0;
    lbl_804E6A10 = 0;
}

// 0x800FF480
Struct_800FFF6C::~Struct_800FFF6C() {
    fn_800FF990();
}

// 0x800FF500
void Struct_800FFF6C::fn_800FF500(int index) {
    fn_800FF520(index);
}

// 0x800FF520
// Starts the profile over: each player has its name and no scores, and (but in the first
// profile) none has picked a character
void Struct_800FFF6C::fn_800FF520(int index) {
    if (index != 0) {
        unk0[0].fn_reset("SpongeBob", 0);
    } else {
        unk0[0].fn_reset("SpongeBob", -1);
    }
    unk0[1].fn_reset("Squidward", -1);
    unk0[2].fn_reset("Sandy", -1);
    unk0[3].fn_reset("Plankton", -1);
    unk2B0.fn_clear();
    lbl_804E6A0C = 0;
    unk2D0 = -1;
    unk2D4 = -1;
}

// 0x800FF990
// Takes out the groups and the best players
void Struct_800FFF6C::fn_800FF990() {
    fn_8010057C();
    unk2B0.fn_clear();
    lbl_804E6A10 = 0;
}

// 0x800FF9E4
// Writes the profile out, or reads it in
void Struct_800FFF6C::fn_800FF9E4(Struct_80098734* a) {
    for (int i = 0; i < 4; i++) {
        unk0[i].fn_800FEE0C(a);
    }
    if (a->unk18) {
        fn_writeValue(a, unk2D0);
        fn_writeValue(a, unk2D4);
        unsigned int count = unk2B0.unk4;
        fn_writeValue(a, count);
        for (unsigned int i = 0; i < count; i++) {
            fn_writeValue(a, unk2B0.unk0[i]);
        }
        unsigned int groups = unk2D8;
        fn_writeValue(a, groups);
        for (unsigned int i = 0; i < groups; i++) {
            fn_group(i)->fn_vt8(a);
        }
    } else {
        fn_8010057C();
        fn_readValue(a, unk2D0);
        fn_readValue(a, unk2D4);
        unsigned int count = 0;
        fn_readValue(a, count);
        for (unsigned int i = 0; i < count; i++) {
            int player = -1;
            fn_readValue(a, player);
            unk2B0.fn_80009A94(player);
        }
        lbl_804E6A10 = count;
        unsigned int groups = 0;
        fn_readValue(a, groups);
        for (unsigned int i = 0; i < groups; i++) {
            char c;
            char name[0x20];
            for (int j = 0; j < 0x20; j++) {
                fn_readByte(a, c);
                name[j] = c;
            }
            fn_8010043C(name)->fn_vt8(a);
        }
    }
}

// 0x800FFF6C
// The player with the given name (0 if there's none)
Struct_800FF250* Struct_800FFF6C::fn_800FFF6C(const char* name) {
    for (int i = 0; i < 4; i++) {
        if (stricmp(name, unk0[i].unk0) == 0) {
            return &unk0[i];
        }
    }
    return 0;
}

// 0x800FFFEC
// The game that's picked when several players are doing best (-1 if they aren't)
int Struct_800FFF6C::fn_800FFFEC() {
    fn_80100054();
    if (lbl_804E6A10 == 3) {
        return fn_800C5BF0("mg_0098");
    }
    if (lbl_804E6A10 == 2 || lbl_804E6A10 == 4) {
        return fn_800C5BF0("mg_0099");
    }
    return -1;
}

// Adds up the i'th player's scores in a group's games
static inline void fn_addScores(Struct_800FFF6C* profile, Struct_800FD4DC* g, int i,
                                float& total) {
    for (int j = 0; j < g->unk38; j++) {
        Struct_800FF250* player = profile->fn_playerAt(i);
        total += player->fn_800FF250(g->unk4[j]->unk0);
    }
}

// 0x80100054
// Works out which players have the highest score in the picked group's games
void Struct_800FFF6C::fn_80100054() {
    float total;
    int bestPlayer = -1;
    int i;
    float best = 0.0f;
    for (i = 0; i < 4; i++) {
        if (lbl_804E69C0->unkB10 == 2) {
            total = fn_playerAt(i)->fn_800FF250("");
        } else {
            total = 0.0f;
            int group = lbl_804E69C0->fn_profile()->unk2D4;
            if (group >= 0 && group < fn_800C5D10()) {
                Struct_800FD4DC* g = lbl_804E69C0->fn_profile()->fn_group(group);
                fn_addScores(this, g, i, total);
            }
        }
        if (total > best) {
            unk2B0.fn_clear();
            best = total;
            bestPlayer = i;
            lbl_804E6A10 = 0;
        } else if (total == best) {
            if (unk2B0.unk4 == 0 && bestPlayer >= 0 && bestPlayer < 4) {
                unk2B0.fn_80009A94(bestPlayer);
                lbl_804E6A10++;
            }
            if (i >= 0 && i < 4) {
                unk2B0.fn_80009A94(i);
                lbl_804E6A10++;
            }
        }
    }
}

// 0x80100368
// The number of the i'th game in the group picked
int Struct_800FFF6C::fn_80100368(int i) const {
    int game = 0;
    Struct_80009A94<Struct_800FD4DC_Game*> games = fn_group(unk2D4)->unk4;
    if (i >= 0 && i < (int)games.unk4) {
        game = fn_800C5BF0(games.unk0[i]->unk0);
    }
    return game;
}

// 0x8010043C
// Adds a group with the given name (0 if it has none, or there's one)
Struct_800FD4DC* Struct_800FFF6C::fn_8010043C(const char* name) {
    if (strlen(name) == 0) {
        return 0;
    }
    if (fn_80100DB0(name) != -1) {
        return 0;
    }
    Struct_800FD4DC* g = new Struct_800FD4DC;
    strcpy(g->unk14, name);
    unk2C0.fn_80009A94(g);
    int count = unk2C0.unk4;
    if (count > 0) {
        unk2D8 = count;
        int last = count - 1;
        lbl_804E6A0C = unk2D8;
        return fn_group(last);
    }
    return 0;
}

// 0x8010057C
// Takes out all the groups
bool Struct_800FFF6C::fn_8010057C() {
    while (unk2C0.unk4 != 0) {
        Struct_800FD4DC* g = fn_group(0);
        g->fn_removeAll();
        unk2C0.fn_removeAt(0);
        delete g;
    }
    unk2C0.fn_clear();
    unk2D8 = 0;
    lbl_804E6A0C = unk2D8;
    unk2D0 = -1;
    unk2D4 = -1;
    return true;
}

// 0x801007DC
// How many games there are in the groups
int Struct_800FFF6C::fn_801007DC() {
    int total = 0;
    for (unsigned int i = 0; i < unk2C0.unk4; i++) {
        total += fn_group(i)->unk4.unk4;
    }
    return total;
}

// 0x801008CC
// Whether the game picked is the last of its group
bool Struct_800FFF6C::fn_801008CC() {
    bool last = false;
    int game = unk2D0;
    if (unk2D4 < 0 || game == (int)fn_group(unk2D4)->unk4.unk4 - 1) {
        last = true;
    }
    return last;
}

// 0x80100908
// Whether there is no game after the one picked
bool Struct_800FFF6C::fn_80100908() {
    int group = unk2D4;
    if (group == -1) {
        return false;
    }
    return fn_80100954(&group, false) == -1;
}

// 0x80100954
// The game after (or before) the one picked, and the group it's in (-1 if there's none)
int Struct_800FFF6C::fn_80100954(int* group, bool back) {
    int game = unk2D0;
    if (back) {
        if (game <= 0) {
            *group = fn_nextGroup(back);
            if (*group == -1) {
                return -1;
            }
            return fn_group(*group)->unk4.unk4 - 1;
        }
        return game - 1;
    }
    if (unk2D4 < 0 || game == (int)fn_group(unk2D4)->unk4.unk4 - 1) {
        *group = fn_nextGroup(false);
        if (*group == -1) {
            return -1;
        }
        return 0;
    }
    return game + 1;
}

// 0x80100AC4
// Picks the next game (its number, or 0 if there's none)
int Struct_800FFF6C::fn_80100AC4() {
    int group = unk2D4;
    int game = fn_80100954(&group, false);
    if (group == -1) {
        unk2D0 = -1;
        unk2D4 = -1;
        return 0;
    }
    fn_setGroup(group);
    if (game == -1) {
        unk2D0 = -1;
        return 0;
    }
    fn_setGame(game);
    Struct_80009A94<Struct_800FD4DC_Game*> games = fn_group(group)->unk4;
    int number = fn_800C5BF0(games.unk0[game]->unk0);
    if (number < 0) {
        return 0;
    }
    return number;
}

// 0x80100CB4
// Picks the game before the one picked
void Struct_800FFF6C::fn_80100CB4() {
    int group = -1;
    int game = fn_80100954(&group, true);
    if (game == -1 || group == -1) {
        unk2D0 = -1;
        unk2D4 = -1;
        return;
    }
    fn_setGame(game);
    fn_setGroup(group);
}

// 0x80100DB0
// The index of the group with the given name (-1 if there's none)
int Struct_800FFF6C::fn_80100DB0(const char* name) {
    for (unsigned int i = 0; i < unk2C0.unk4; i++) {
        if (stricmp(fn_group(i)->unk14, name) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x80100E3C
// Whether any of the players has picked a character
bool Struct_800FFF6C::fn_80100E3C() const {
    const Struct_800FF250* player = unk0;
    for (int i = 0; i < 4; i++, player++) {
        if (player->unkA8 >= 0) {
            return true;
        }
    }
    return false;
}

// 0x80100E9C
Struct_80100E9C::Struct_80100E9C() {
    fn_80101328();
    fn_80101F9C();
}

// 0x80100EF0
// Writes what's unlocked out, or reads it in
void Struct_80100E9C::fn_80100EF0(Struct_80098734* a) {
    if (a->unk18) {
        for (int i = 0; i < 0x20; i++) {
            fn_writeByte(a, unk0[i].unk0);
            fn_writeByte(a, unk0[i].unk1);
            fn_writeByte(a, unk0[i].unk2);
            fn_writeByte(a, unk0[i].unk3);
        }
        fn_writeValue(a, (unsigned int)unk80);
    } else {
        char c;
        unk85[0] = unk85[1] = unk85[2] = unk85[3] = 0;
        for (int i = 0; i < 0x20; i++) {
            fn_readByte(a, c);
            unk0[i].unk0 = c != 0;
            if (unk0[i].unk0) {
                unk85[0]++;
            }
            fn_readByte(a, c);
            unk0[i].unk1 = c != 0;
            if (unk0[i].unk1) {
                unk85[1]++;
            }
            fn_readByte(a, c);
            unk0[i].unk2 = c != 0;
            if (unk0[i].unk2) {
                unk85[2]++;
            }
            fn_readByte(a, c);
            unk0[i].unk3 = c != 0;
            if (unk0[i].unk3) {
                unk85[3]++;
            }
        }
        unsigned int type = 0;
        fn_readValue(a, type);
        unk80 = type;
    }
}

// 0x80101328
// Locks everything
void Struct_80100E9C::fn_80101328() {
    for (int i = 0; i < 0x20; i++) {
        unk0[i].unk0 = false;
        unk0[i].unk1 = false;
        unk0[i].unk2 = false;
        unk0[i].unk3 = false;
    }
    unk84 = false;
    unk85[0] = 0;
    unk85[1] = 0;
    unk85[2] = 0;
    unk85[3] = 0;
    unk80 = 0;
    fn_801013F8();
}

// 0x801013F8
// Unlocks the games a new game starts with
void Struct_80100E9C::fn_801013F8() {
    const char* games[3] = {"mg_0001", "mg_0018", "mg_0043"};
    for (int i = 0; i < 3; i++) {
        fn_set0(fn_800C5BF0(games[i]));
    }
}

// 0x801014C0
// Unlocks the games for the first way of playing
void Struct_80100E9C::fn_801014C0() {
    int count = fn_800C5C64();
    for (int i = 0; i < count; i++) {
        fn_set0(i);
        fn_set1(i);
    }
    unk80 = 1;
    fn_set0(fn_800C5BF0(lbl_804E5874));
    fn_clear0(fn_800C5BF0("mg_0097"));
    fn_clear0(fn_800C5BF0("mg_0008"));
    fn_clear0(fn_800C5BF0("mg_0046"));
    fn_800C8668();
}

// 0x801016EC
// Unlocks the games for the second way of playing, as well
void Struct_80100E9C::fn_801016EC() {
    fn_801014C0();
    for (int i = 0; i < fn_800C5C64(); i++) {
        fn_set2(i);
    }
    unk80 = 2;
    fn_set0(fn_800C5BF0(lbl_804E5878));
    fn_set0(fn_800C5BF0("mg_0008"));
    fn_800C8668();
}

// 0x80101A48
// Unlocks what the table has for the first 28 of its entries
void Struct_80100E9C::fn_80101A48() {
    for (int i = 0; i < 0x1C; i++) {
        fn_unlock(unk8C[i]);
    }
    unk80 = 0;
    fn_800C8668();
}

// 0x80101BCC
// Unlocks what the table has for the rest of its entries
void Struct_80100E9C::fn_80101BCC() {
    for (int i = 0; i < 0x1B; i++) {
        fn_unlock(unk8C[0x1C + i]);
    }
    unk80 = 0;
    fn_800C8668();
}

// 0x80101D50
void Struct_80100E9C::fn_80101D50() {
    fn_set3(fn_800C5BF0("mg_0046"));
}

// 0x80101DD4
// Unlocks everything
void Struct_80100E9C::fn_80101DD4() {
    fn_801016EC();
    int count = fn_800C5C64();
    for (int i = 0; i < count; i++) {
        fn_set0(i);
        fn_set1(i);
        fn_set2(i);
        fn_set3(i);
    }
    unk80 = 2;
    fn_80101D50();
    fn_800C8668();
}

// 0x80101F9C
// Fills in the table of what each game unlocks (by the kind of unlock: 0, 1 or 2)
void Struct_80100E9C::fn_80101F9C() {
    unk8C[0x00].fn_set("mg_0010", 2);
    unk8C[0x01].fn_set("mg_0044", 0);
    unk8C[0x02].fn_set("mg_0017", 1);
    unk8C[0x03].fn_set("mg_0032", 1);
    unk8C[0x04].fn_set("mg_0003", 1);
    unk8C[0x05].fn_set("mg_0042", 2);
    unk8C[0x06].fn_set("mg_0032", 0);
    unk8C[0x07].fn_set("mg_0017", 0);
    unk8C[0x08].fn_set("mg_0026", 2);
    unk8C[0x09].fn_set("mg_0010", 0);
    unk8C[0x0A].fn_set("mg_0043", 2);
    unk8C[0x0B].fn_set("mg_0026", 1);
    unk8C[0x0C].fn_set("mg_0044", 1);
    unk8C[0x0D].fn_set("mg_0044", 2);
    unk8C[0x0E].fn_set("mg_0042", 0);
    unk8C[0x0F].fn_set("mg_0013", 1);
    unk8C[0x10].fn_set("mg_0003", 2);
    unk8C[0x11].fn_set("mg_0003", 0);
    unk8C[0x12].fn_set("mg_0010", 1);
    unk8C[0x13].fn_set("mg_0026", 0);
    unk8C[0x14].fn_set("mg_0008", 2);
    unk8C[0x15].fn_set("mg_0017", 2);
    unk8C[0x16].fn_set("mg_0013", 0);
    unk8C[0x17].fn_set("mg_0043", 1);
    unk8C[0x18].fn_set("mg_0013", 2);
    unk8C[0x19].fn_set("mg_0032", 2);
    unk8C[0x1A].fn_set("mg_0043", 0);
    unk8C[0x1B].fn_set("mg_0042", 1);
    unk8C[0x1C].fn_set("mg_0001", 2);
    unk8C[0x1D].fn_set("mg_0005", 2);
    unk8C[0x1E].fn_set("mg_0012", 2);
    unk8C[0x1F].fn_set("mg_0002", 2);
    unk8C[0x20].fn_set("mg_0002", 0);
    unk8C[0x21].fn_set("mg_0012", 0);
    unk8C[0x22].fn_set("mg_0011", 2);
    unk8C[0x23].fn_set("mg_0036", 2);
    unk8C[0x24].fn_set("mg_0027", 0);
    unk8C[0x25].fn_set("mg_0046", 2);
    unk8C[0x26].fn_set("mg_0005", 0);
    unk8C[0x27].fn_set("mg_0019", 2);
    unk8C[0x28].fn_set("mg_0001", 0);
    unk8C[0x29].fn_set("mg_0036", 0);
    unk8C[0x2A].fn_set("mg_0027", 2);
    unk8C[0x2B].fn_set("mg_0002", 1);
    unk8C[0x2C].fn_set("mg_0001", 1);
    unk8C[0x2D].fn_set("mg_0005", 1);
    unk8C[0x2E].fn_set("mg_0012", 1);
    unk8C[0x2F].fn_set("mg_0097", 2);
    unk8C[0x30].fn_set("mg_0011", 0);
    unk8C[0x31].fn_set("mg_0019", 1);
    unk8C[0x32].fn_set("mg_0036", 1);
    unk8C[0x33].fn_set("mg_0027", 1);
    unk8C[0x34].fn_set("mg_0097", 1);
    unk8C[0x35].fn_set("mg_0011", 1);
    unk8C[0x36].fn_set("mg_0019", 0);
}

// 0x801021C8
// The offset of a string in the pool (adding it if it isn't there)
short Struct_801021C8::fn_801021C8(const char* s) {
    if (unk0 > 0) {
        const char* p = unk2;
        int i = 0;
        while (i < unk0) {
            if (strcmp(p, s) == 0) {
                return i;
            }
            i += strlen(p) + 1;
            p = &unk2[i];
        }
    }
    strcpy(&unk2[unk0], s);
    short offset = unk0;
    short length = strlen(s);
    unk0 += length + 1;
    return offset;
}

// 0x8010229C
// The string at an offset of the pool (the empty one if it is negative)
const char* Struct_801021C8::fn_8010229C(int i) {
    if (i >= 0) {
        return &unk2[i];
    }
    return unk404.fn_80069074();
}

Struct_801027E4_Segment::Struct_801027E4_Segment() {
    unk68 = -1;
    unkD4 = 0;
    for (int i = 0; i < 0x1A; i++) {
        unk6A[i] = -1;
        unk9E[i] = -1;
        unk0[i] = "";
    }
    unkD8 = 0;
    unkD9 = 0;
}

// 0x801022BC
// Writes the segment out, or reads it in
void Struct_801027E4_Segment::fn_801022BC(Struct_80098734* a) {
    if (a->unk18) {
        int i;
        int j;
        fn_writeValue(a, unk68);
        for (i = 0; i < 0x1A; i++) {
            fn_writeValue(a, unk6A[i]);
        }
        for (i = 0; i < 0x1A; i++) {
            fn_writeValue(a, unk9E[i]);
        }
        for (i = 0; i < 0x1A; i++) {
            char s[0x20];
            strcpy(s, unk0[i].fn_80069074());
            for (j = 0; j < 8; j++) {
                fn_writeByte(a, s[j]);
            }
        }
        fn_writeByte(a, unkD8);
        fn_writeByte(a, unkD9);
    } else {
        int i;
        int j;
        short v;
        char c;
        fn_readValue(a, v);
        unk68 = v;
        for (i = 0; i < 0x1A; i++) {
            fn_readValue(a, v);
            unk6A[i] = v;
        }
        for (i = 0; i < 0x1A; i++) {
            fn_readValue(a, v);
            unk9E[i] = v;
        }
        for (i = 0; i < 0x1A; i++) {
            char s[8];
            for (j = 0; j < 8; j++) {
                fn_readByte(a, c);
                s[j] = c;
            }
            unk0[i] = s;
        }
        fn_readByte(a, c);
        unkD8 = c != 0;
        fn_readByte(a, c);
        unkD9 = c != 0;
    }
}

Struct_801027E4::Struct_801027E4() {
    unk0 = "";
    unk4.unkC = 0x10;
}

// Writes the strings out, or reads them in
inline void Struct_801021C8::fn_sync(Struct_80098734* a) {
    if (a->unk18) {
        fn_writeValue(a, unk0);
        for (int i = 0; i < 0x400; i++) {
            fn_writeByte(a, unk2[i]);
        }
    } else {
        short v;
        fn_readValue(a, v);
        unk0 = v;
        for (int i = 0; i < 0x400; i++) {
            unk2[i] = fn_readByte(a);
        }
        printf("Done\n");
    }
}

// 0x801027E4
// Adds a segment with the given name
void Struct_801027E4::fn_801027E4(const char* name) {
    Struct_801027E4_Segment* s = unk4.fn_add();
    s->unkD4 = &unk14;
    s->unk68 = s->unkD4->fn_801021C8(name);
}

// 0x8010296C
// The segment with the given name (0 if there's none)
Struct_801027E4_Segment* Struct_801027E4::fn_8010296C(const char* name) {
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        int at = unk4.unk0[i].unk68;
        if (stricmp(unk4.unk0[i].unkD4->fn_8010229C(at), name) == 0) {
            return &unk4.unk0[i];
        }
    }
    return 0;
}

// 0x80102A1C
// The i'th segment (0 if there's no such)
Struct_801027E4_Segment* Struct_801027E4::fn_80102A1C(unsigned int i) {
    if (i <= unk4.unk4) {
        return &unk4.unk0[i];
    }
    return 0;
}

// 0x80102A40
// Whether all the segments are done
bool Struct_801027E4::fn_80102A40() {
    if (unk4.unk4 == 0) {
        return false;
    }
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        if (!unk4.unk0[i].unkD9) {
            return false;
        }
    }
    return true;
}

// 0x80102A8C
// Writes the movie out, or reads it in
void Struct_801027E4::fn_80102A8C(Struct_80098734* a) {
    unk14.fn_sync(a);
    if (a->unk18) {
        unsigned int count = unk4.unk4;
        fn_writeValue(a, count);
        char name[0x20];
        strcpy(name, unk0.fn_80069074());
        for (int i = 0; i < 0x20; i++) {
            fn_writeByte(a, name[i]);
        }
        for (unsigned int i = 0; i < count; i++) {
            unk4.unk0[i].fn_801022BC(a);
        }
    } else {
        unk4.fn_800CAB04();
        unsigned int count;
        fn_readValue(a, count);
        char c;
        char name[0x20];
        for (int i = 0; i < 0x20; i++) {
            fn_readByte(a, c);
            name[i] = c;
        }
        unk0 = name;
        for (unsigned int i = 0; i < count; i++) {
            Struct_801027E4_Segment* s = unk4.fn_add();
            s->unkD4 = &unk14;
            s->fn_801022BC(a);
        }
    }
}

// 0x80102F18
// Adds a movie with the given name
void Struct_80102F18::fn_80102F18(const char* name) {
    Struct_801027E4* m = unk0.fn_add();
    m->unk0 = name;
}

// 0x80103010
// The movie with the given name (0 if there's none)
Struct_801027E4* Struct_80102F18::fn_80103010(const char* name) {
    for (unsigned int i = 0; i < unk0.unk4; i++) {
        if (stricmp(unk0.unk0[i].unk0.fn_80069074(), name) == 0) {
            return &unk0.unk0[i];
        }
    }
    return 0;
}

// 0x801030A0
// Writes the movies out, or reads them in
void Struct_80102F18::fn_801030A0(Struct_80098734* a) {
    if (a->unk18) {
        unsigned int count = unk0.fn_count();
        fn_writeValue(a, count);
        for (unsigned int i = 0; i < count; i++) {
            unk0.unk0[i].fn_80102A8C(a);
        }
    } else {
        unk0.fn_800CAB04();
        unsigned int count;
        fn_readValue(a, count);
        for (unsigned int i = 0; i < count; i++) {
            unk0.fn_add()->fn_80102A8C(a);
        }
    }
}

// 0x801032AC
// Writes the tuning out, or reads it in
void Struct_80103BA8::fn_801032AC(Struct_80098734* a) {
    if (a->unk18) {
        fn_writeValue(a, unk0);
        fn_writeValue(a, unk4);
        for (int i = 0; i < 3; i++) {
            fn_writeValue(a, unk8[i]);
            fn_writeValue(a, unk14[i]);
        }
        fn_writeValue(a, unk20);
    } else {
        fn_readValue(a, unk0);
        fn_readValue(a, unk4);
        for (int i = 0; i < 3; i++) {
            fn_readValue(a, unk8[i]);
            fn_readValue(a, unk14[i]);
        }
        fn_readValue(a, unk20);
    }
}

// 0x801036E8
// Reads the tuning in, but only keeps its number and the best score
void Struct_80103BA8::fn_801036E8(Struct_80098734* a) {
    if (!a->unk18) {
        float v;
        fn_readValue(a, unk0);
        fn_readValue(a, unk4);
        for (int i = 0; i < 3; i++) {
            fn_readValue(a, v);
            fn_readValue(a, v);
        }
        fn_readValue(a, v);
    }
}

// 0x801038E8
// Writes how the games are tuned out, or reads it in
void Struct_80102F18::fn_801038E8(Struct_80098734* a) {
    if (a->unk18) {
        unsigned int count = unk10.unk4;
        fn_writeValue(a, count);
        for (unsigned int i = 0; i < unk10.unk4; i++) {
            unk10.unk0[i].fn_801032AC(a);
        }
    } else {
        unsigned int count;
        fn_readValue(a, count);
        if (unk20 == 0) {
            unk10.fn_clear();
            for (unsigned int i = 0; i < count; i++) {
                unk10.fn_add().fn_801032AC(a);
            }
        } else {
            for (unsigned int i = 0; i < count; i++) {
                unk10.unk0[i].fn_801036E8(a);
            }
        }
    }
}

// 0x80103AE8
// Adds how a game is tuned
void Struct_80102F18::fn_80103AE8(int game, float a, float b, float c, float d, float e, float f,
                                  float g, float h) {
    Struct_80103BA8* t = &unk10.fn_add();
    t->unk0 = game;
    t->unk4 = a;
    t->unk8[0] = b;
    t->unk8[1] = c;
    t->unk8[2] = d;
    t->unk14[0] = e;
    t->unk14[1] = f;
    t->unk14[2] = g;
    t->unk20 = h;
}

// 0x80103BA8
// How a game is tuned (0 if there's no such)
Struct_80103BA8* Struct_80102F18::fn_80103BA8(int game) {
    for (unsigned int i = 0; i < unk10.unk4; i++) {
        if (unk10.unk0[i].unk0 == game) {
            return &unk10.unk0[i];
        }
    }
    return 0;
}

// The group the profile being used has picked
static inline int fn_pickedGroup() {
    int group = lbl_804E69C0->fn_profile()->unk2D4;
    return group;
}

// 0x80103BF0
// The name of the player that's doing best in the picked group, if their score is what it ought
// to be (the games' tuning added up)
bool Struct_80102F18::fn_80103BF0(Struct_8009A2A8* name) {
    int group = fn_pickedGroup();
    if (group >= 0 && group < fn_800C5D10()) {
        float totals[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        int difficulty = lbl_804E69C0->unk8CC.fn_difficulty();
        float tuned = 0.0f;
        Struct_800FD4DC* g = lbl_804E69C0->fn_profile()->unk2C0[group];
        for (int i = 0; i < g->unk38; i++) {
            const char* id = g->unk4[i]->unk0;
            Struct_80103BA8* t = fn_80103BA8(fn_800C5BF0(id));
            tuned += t->unk20 * t->unk14[difficulty];
            for (int p = 0; p < 4; p++) {
                totals[p] += lbl_804E69C0->fn_profile()->fn_player(p)->fn_800FF250(id);
            }
        }
        float best = 0.0f;
        int bestPlayer = -1;
        for (int p = 0; p < 4; p++) {
            if (totals[p] > best) {
                best = totals[p];
                bestPlayer = p;
            }
        }
        if (bestPlayer >= 0 && best >= tuned) {
            *name = lbl_804E69C0->fn_profile()->fn_player(bestPlayer)->unk0;
            return true;
        }
    }
    return false;
}

// 0x80103EB0
// Tells whether the movie with the given name can be played with the profile picked: any can with
// profile 2, and with profile 1 the ones in the list the profile has picked
bool Struct_80102F18::fn_80103EB0(const char* name) {
    if (!fn_800C8C24(name)) {
        return false;
    }
    if (unkB10 == 2) {
        return true;
    }
    if (unkB10 == 1) {
        if (lbl_804E69BC != 0) {
            return false;
        }
        Struct_800FFF6C* profile = fn_profile();
        if (profile->unk2D4 != -1) {
            Struct_800FD4DC* group = profile->fn_groupAt(profile->unk2D4);
            if (group != 0 && group->fn_game(name) != 0) {
                return true;
            }
        }
    }
    return false;
}
