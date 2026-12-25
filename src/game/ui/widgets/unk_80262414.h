#ifndef GAME_UNK_80262414_H
#define GAME_UNK_80262414_H

// The option widget (unk_80262414.cpp): a list of named widgets of which one is shown at a time,
// between two arrows. The names are made up.

#include "game/ui/widgets/unk_801EB138.h"
#include "engine/sound/unk_8004C728.h"

class Struct_801F4F98;

// The smallest choice
extern int lbl_804E6030;

// A widget choosing one of a list
class Struct_80262414 : public Struct_801E8300 {
public:
    Struct_80262414(const Struct_8009A2A8& name);
    virtual ~Struct_80262414();
    virtual bool fn_vt10();
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt20(Struct_801E8300* dst);
    virtual void fn_vt28(bool visible);
    virtual int fn_vt2C();

    // Chooses an entry, showing it if asked
    void fn_802628E4(int index, bool show);
    // Adds the widget's name to the list, and returns its index (-1 if there's none)
    int fn_80262988(Struct_801E8300* w);
    int fn_802629BC(const Struct_8009A2A8& name);
    // Takes a name off the list
    void fn_80262A48(const Struct_8009A2A8& name);
    // The index of a name (-1 if it isn't there)
    int fn_80262B0C(const Struct_8009A2A8& name);
    // The name at an index, and the chosen one
    Struct_8009A2A8 fn_80262BAC(int index);
    Struct_8009A2A8 fn_80262C00();
    // Chooses the next and the previous entry
    void fn_80262C30();
    void fn_80262CD0();
    // Shows the chosen entry only
    void fn_80262E38();
    // Shows and hides an entry
    void fn_80262EA0(int index);
    void fn_80262EEC(int index);

    // i kept between lo and hi
    static int fn_limit(int i, int lo, int hi) {
        if (i < lo) {
            return lo;
        }
        if (i > hi) {
            return hi;
        }
        return i;
    }
    // Changes the choice (only inlined in its callers)
    void fn_select(int index, bool show) {
        // NON-MATCHING: first draft
        if (unk74.unk4 == 0) {
            unk8C = 0;
            return;
        }
        fn_80262EEC(unk8C);
        unk8C = fn_limit(index, lbl_804E6030, unk74.unk4 - 1);
        if (show) {
            fn_80262EA0(unk8C);
        }
    }

    /* 0x74 */ Struct_8004C728 unk74;  // the entries' widget names
    /* 0x84 */ Struct_801F4F98* unk84;  // the left arrow
    /* 0x88 */ Struct_801F4F98* unk88;  // the right one
    /* 0x8C */ int unk8C;  // the chosen entry
    /* 0x90 */ float unk90;  // the gap round the entry
};

#endif
