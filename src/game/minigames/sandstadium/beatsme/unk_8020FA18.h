#ifndef GAME_UNK_8020FA18_H
#define GAME_UNK_8020FA18_H

// Beats Me: A value that may be unset. The names are made up.
template <class T>
struct Struct_8020FA18 {
    // 0x8020FA18
    Struct_8020FA18() : unk4(false) {}

    // Sets it to v
    void fn_set(const T& v) {
        unk0 = v;
        unk4 = true;
    }

    /* 0x00 */ T unk0;
    /* 0x04 */ bool unk4;  // whether it's set
};

#endif
