// The file name is made up (the original's isn't known).
// The movies' system: it steps the movie screen on each frame and draws it. The names are made up.
#include "game/movies/unk_800B18E0.h"
#include "game/movies/unk_800B3784.h"
#include "dolphin/gx.h"
#include "dolphin/mtx.h"

// 0x800B18E0
// Starts the movie system (the base gives it an empty name)
Struct_800B18E0::Struct_800B18E0() {
}

// 0x800B1928
// Closes the movie screen
Struct_800B18E0::~Struct_800B18E0() {
    if (lbl_804E6760 != 0) {
        lbl_804E6760->fn_vt10();
    }
}

// 0x800B19BC
// Steps the movie screen on (and closes it if it's gone wrong)
bool Struct_800B18E0::fn_vt10(float dt) {
    if (lbl_804E6760 != 0) {
        int before = lbl_804E6760->fn_vt28();
        lbl_804E6760->fn_vt20();
        int after = lbl_804E6760->fn_vt28();
        if (before != after && after == -1) {
            lbl_804E6760->fn_vt10();
        }
    }
    return true;
}

// 0x800B1A50
// Draws the movie screen
bool Struct_800B18E0::fn_vt14(float dt) {
    lbl_804E6760->fn_vt24();
    return true;
}

// 0x800B1A84
// Opens a movie and plays it (once, or looping if loop is set)
bool Struct_800B18E0::fn_800B1A84(const char* name, bool loop, int x) {
    if (lbl_804E6760->fn_vt0C(name)) {
        if (loop) {
            lbl_804E6760->fn_vt18(x);
        } else {
            lbl_804E6760->fn_vt14(x);
        }
        return true;
    }
    return false;
}

// 0x800B1B1C
// Stops the movie
bool Struct_800B18E0::fn_800B1B1C(bool x) {
    lbl_804E6760->fn_vt1C(x);
    return true;
}

// 0x800B1B50
// Starts
bool Struct_800B18E0::fn_vt0C() {
    return true;
}

// 0x800B1B58
bool Struct_800B18E0::fn_vt18() {
    return true;
}
