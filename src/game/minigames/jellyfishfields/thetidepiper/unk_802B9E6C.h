#ifndef GAME_UNK_802B9E6C_H
#define GAME_UNK_802B9E6C_H

#include "game/objects/unk_80127590.h"

// The Tide Piper: King Jellyfish's object (type 0x92, unk_802B9E6C.cpp), whose part is in
// unk_802B8354.cpp. The names are made up.

// King Jellyfish
class Struct_802B9E6C : public Struct_80127590 {
public:
    Struct_802B9E6C(const Struct_80026CAC& h, int type);
    virtual ~Struct_802B9E6C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x802BA05C
    virtual unsigned int fn_vt44() { return 0x92; }

    /* 0x70 */ const char* unk70;
    /* 0x74 */ float unk74;  // how high it hovers
    /* 0x78 */ float unk78;  // how far it bobs
    /* 0x7C */ float unk7C;  // how fast it bobs
    /* 0x80 */ const char* unk80;  // two corners of where it wanders
    /* 0x84 */ const char* unk84;
    /* 0x88 */ float unk88;  // how near it saves
    /* 0x8C */ float unk8C;  // how near it zaps
    /* 0x90 */ float unk90;  // how long after a zap before the next
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;  // how far it looks for targets
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;  // how often it picks a new place
    /* 0xA8 */ float unkA8;  // how long it stays after a zap
    /* 0xAC */ const char* unkAC;  // where it starts, and where the sentinel hover ends
    /* 0xB0 */ const char* unkB0;
    /* 0xB4 */ float unkB4;  // the weights a target is scored by
    /* 0xB8 */ float unkB8;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
};

#endif
