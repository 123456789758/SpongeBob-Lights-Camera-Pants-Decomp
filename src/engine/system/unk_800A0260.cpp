// The file name is made up (the original's isn't known).
// Starting up and shutting down the engine's systems: each one's start-up function in turn, and
// the shutdowns in the opposite order. The names are made up.
#include "engine/memory/unk_8009597C.h"

extern "C" {
void fn_800A144C();
void fn_800A146C();
void fn_8009A140();
void fn_8009A144();
void fn_80096AA4();
void fn_80096AA8();
}
void fn_800994B0();
void fn_800994B4();
void fn_800978BC();
void fn_800978F4();

// 0x800A0260
// Starts the systems
void fn_800A0260() {
    fn_8009597C();
    fn_800A144C();
    fn_8009A140();
    fn_80096AA4();
    fn_800994B0();
    fn_800978BC();
}

// 0x800A0294
// Shuts them down
void fn_800A0294() {
    fn_800978F4();
    fn_800994B4();
    fn_80096AA8();
    fn_8009A144();
    fn_800A146C();
    fn_800959B8();
}
