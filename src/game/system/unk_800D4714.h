#ifndef GAME_UNK_800D4714_H
#define GAME_UNK_800D4714_H

#include "engine/files/unk_80098F50.h"

// The game's save (unk_800D4714.cpp). Placeholder names throughout.

// The game's save: two streams of the data (the one saved and the one played)
class Struct_800D49D8 {
public:
    Struct_800D49D8();
    ~Struct_800D49D8();
    // Makes room for size bytes in each, and frees them
    bool fn_800D4714(int size);
    void fn_800D4788();
    // Copies one stream to the other (the first to the second if toSecond)
    void fn_800D48AC(bool toSecond);

    /* 0x00 */ int unk0;
    /* 0x04 */ char* unk4;
    /* 0x08 */ Struct_80098CF0 unk8;
    /* 0x28 */ Struct_80098CF0 unk28;
};

// The save's streams
Struct_800D49D8* fn_800D47F0();

// The format of the date a save was made (as strftime takes it)
extern const char* lbl_804E57D8;

// The movie being played and its segment (what the scripts last said to play; defined in
// unk_800D4A20.cpp)
extern char lbl_804C3148[32];
extern char lbl_804C3168[32];

#endif
