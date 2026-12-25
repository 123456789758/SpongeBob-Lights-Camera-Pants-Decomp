#ifndef GAME_UNK_80138D50_H
#define GAME_UNK_80138D50_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/util/unk_8005CC4C.h"

// Flingin' & Swingin': The list of anchors (unk_80138D50.cpp): the object of type 0x43, which keeps
// the handles of the objects it's given and picks one of them by how far it is or which way it
// lies. Placeholder names throughout.

// The distance something is from where the list is picking from, and which it is
struct Struct_80138F34_Entry {
    /* 0x00 */ int unk0;
    /* 0x04 */ float unk4;
};

class Struct_80138D74 : public Struct_80027A14 {
public:
    Struct_80138D74(const Struct_80026CAC& h);
    virtual ~Struct_80138D74();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x8013A060
    // Its type
    virtual unsigned int fn_vt44() { return 0x43; }

    // Adds h to the list
    void fn_80138EB8(const Struct_80026CAC& h);
    // Picks one of the list's objects (not exclude, and not one already taken if skipTaken, and not
    // one farther than maxDist from pos if limit): they're put in order of how far each is from pos
    // and the one at pick of the way along (0 to 1) is taken
    Struct_80026CAC fn_80138F34(const Struct_80026CAC& exclude, const Struct_80007C74& pos,
                                bool skipTaken, bool limit, float pick, float maxDist);
    // Picks the one of the list's objects (within maxDist of pos) that's most in the direction dir
    // (the first one on the side dir leans to, if sideFirst)
    Struct_80026CAC fn_80139244(const Struct_80026CAC& exclude, const Struct_80007C74& pos,
                                const Struct_80007C74& dir, bool sideFirst, bool skipTaken,
                                float maxDist);
    // Finds the objects around h about dist away, one in each of the 8 directions around it
    void fn_80139718(const Struct_80026CAC& h, Struct_80026CAC* around, float dist);
    // Whether h is no farther than maxDist from pos
    bool fn_80139C40(const Struct_80026CAC& h, const Struct_80007C74& pos, float maxDist);
    // The object in the list that has the given number
    Struct_80026CAC fn_80139DFC(unsigned int number);

    // The handles it keeps
    /* 0x70 */ Struct_8005CC4C<Struct_80026CAC> unk70;
};

#endif
