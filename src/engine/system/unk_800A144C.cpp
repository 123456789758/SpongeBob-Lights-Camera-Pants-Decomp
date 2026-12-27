// The file name is made up (the original's isn't known).
// The platform hooks: starting up and shutting down the file system, a few checks that are always
// true on this platform, and debug drawing that does nothing in this build. The names are made up.
#include "engine/unk_types.h"

extern "C" {
void fn_800A044C();
void fn_800A04B0();

// 0x800A144C
void fn_800A144C() {
    fn_800A044C();
}

// 0x800A146C
void fn_800A146C() {
    fn_800A04B0();
}
}

// 0x800A148C
bool fn_800A148C() {
    return true;
}

// 0x800A1494
bool fn_800A1494() {
    return true;
}

extern "C" {
// 0x800A149C
bool fn_800A149C() {
    return true;
}

// 0x800A14A4
bool fn_800A14A4() {
    return true;
}
}

// 0x800A14AC
// Debug drawing: a mark (a color), a sphere, a line, a triangle and a box
void fn_800A14AC(unsigned int color) {}

// 0x800A14B0
void fn_800A14B0(const Struct_80007C74* center, int color, float radius) {}

// 0x800A14B4
void fn_800A14B4(const Struct_80007C74* a, const Struct_80007C74* b) {}

// 0x800A14B8
void fn_800A14B8(const Struct_80007C74* a, const Struct_80007C74* b, const Struct_80007C74* c) {}

// 0x800A14BC
void fn_800A14BC(const Struct_80007C74* min, const Struct_80007C74* max) {}
