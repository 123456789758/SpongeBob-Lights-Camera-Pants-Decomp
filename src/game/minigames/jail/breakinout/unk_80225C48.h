#ifndef GAME_UNK_80225C48_H
#define GAME_UNK_80225C48_H

#include "engine/objects/unk_80027A14.h"

// Breakin' Out: The manager (unk_80225C48.cpp): the object, which keeps lists of the other objects
// and a mode part made from its data. The names are made up.

class Struct_802350B4;

// The manager (type 0x72): it keeps lists of the minigame's objects
class Struct_80225C48 : public Struct_80027A14 {
public:
    Struct_80225C48(const Struct_80026CAC& h);
    virtual ~Struct_80225C48();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // Its mode part
    Struct_802350B4* fn_80225E2C();
    // Adds or takes out an object of one of its lists
    void fn_80225E34(const Struct_80026CAC& h, bool add);
    void fn_80225F94(const Struct_80026CAC& h, bool add);
    void fn_802260F4(const Struct_80026CAC& h, bool add);
    void fn_80226268(const Struct_80026CAC& h, bool add);
    // 0x802263D8
    // Its type
    virtual unsigned int fn_vt44() { return 0x72; }

    /* 0x70 */ Struct_80009A94<Struct_80026CAC> unk70;  // the watch lights
    /* 0x80 */ Struct_80009A94<Struct_80026CAC> unk80;  // the springpads
    /* 0x90 */ Struct_80009A94<Struct_80026CAC> unk90;  // the players
    /* 0xA0 */ Struct_80009A94<Struct_80026CAC> unkA0;  // the inmates
};

#endif
