// The file name is made up (the original's isn't known).
// The platform hooks: starting up and shutting down the file system, a few checks that are always
// true on this platform, and debug drawing that does nothing in this build. The names are made up.
#include "engine/unk_types.h"

extern "C" {
void fn_800A044C();
void fn_800A04B0();

void fn_800A144C() {
    fn_800A044C();
}

void fn_800A146C() {
    fn_800A04B0();
}
}

bool fn_800A148C() {
    return true;
}

bool fn_800A1494() {
    return true;
}

extern "C" {
bool fn_800A149C() {
    return true;
}

bool fn_800A14A4() {
    return true;
}
}

// Debug drawing: a mark (a color), a sphere, a line, a triangle and a box
void fn_800A14AC(unsigned int color) {}

void fn_800A14B0(const Struct_80007C74* center, int color, float radius) {}

void fn_800A14B4(const Struct_80007C74* a, const Struct_80007C74* b) {}

void fn_800A14B8(const Struct_80007C74* a, const Struct_80007C74* b, const Struct_80007C74* c) {}

void fn_800A14BC(const Struct_80007C74* min, const Struct_80007C74* max) {}
