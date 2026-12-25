#ifndef GAME_UNK_8015CA78_H
#define GAME_UNK_8015CA78_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"

// Goo-ladiators: The object of type 0x4B (unk_8015CA78.cpp): it finds the 0x4E object with the name
// it's given, and has the goo part (unk_8015C524.cpp). The names are made up.

// An object that points at the 0x4E object with the same name as its own (type 0x4B)
struct Struct_8015CA78_Data : public Struct_80027AC4 {
    // The name it looks for, and two numbers the part keeps
    /* 0x78 */ const char* unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
};

class Struct_8015CA78 : public Struct_80027A14 {
public:
    Struct_8015CA78(const Struct_80026CAC& h);
    virtual ~Struct_8015CA78();
    // Sets it up from its data: the name, and the part
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    // Finds the object it points at, then hides the ones with its name
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();

    // Gives the object it points at a handle
    void fn_8015CCA0(const Struct_80026CAC& h) const;
    // The handle of the object it points at
    // (an inline accessor; it has no address of its own)
    Struct_80026CAC fn_target() const {
        // NON-MATCHING: first draft
        return unk74;
    }

    /* 0x70 */ const char* unk70;
    // The 0x4E object it points at (a handle)
    /* 0x74 */ Struct_80026CAC unk74;
};

#endif
