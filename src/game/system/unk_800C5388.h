#ifndef GAME_UNK_800C5388_H
#define GAME_UNK_800C5388_H

// The cookies the scripts keep (unk_800C5388.cpp): a number for each name, and the scripts' type
// for them. Placeholder names throughout.

class gmMachine;

// The cookies: a number for each name, kept by a hash of it (ignoring the case)
class Struct_800C53E0 {
public:
    Struct_800C53E0();
    ~Struct_800C53E0();
    // Takes them all out
    void fn_800C5428();
    // Gives the cookie its number (making it if there isn't one; false if there's no room)
    bool fn_800C5434(const char* name, int value);
    // The cookie's number (0 if there isn't one)
    int* fn_800C54F4(const char* name);
    // Where the cookie is (-1 if it isn't)
    int fn_800C553C(const char* name);
    // Takes the cookie out
    void fn_remove(const char* name);

    struct Entry {
        /* 0x00 */ int unk0;
        /* 0x04 */ int unk4;
    };
    /* 0x00 */ Entry unk0[0x80];
    /* 0x400 */ int unk400;
};

// The cookies
Struct_800C53E0& fn_800C5388();
// Makes the scripts' type for the cookies and the global "cookies" for it
void fn_800C5ABC(gmMachine* a_machine);

#endif
