// The file name is made up (the original's isn't known).
// A spatial index of collidable objects: a hash table from object to entry, and a k-d tree whose
// nodes list the entries straddling their split (or lying in a leaf). Objects are added, removed and
// re-sorted after moving; queries collect the objects (passing a filter) touching a box or a
// segment. The names are made up.
// This file also emits a weak copy of the vector's default constructor, which the original calls in
// unk_80007BC8.cpp (see below).
#include <cstring>
#include "engine/physics/unk_80008514.h"

// In this file the vector's default constructor is known (and inlined); unk_80007BC8.cpp has the
// copy that's linked.
inline Struct_80007C74::Struct_80007C74() {}

// 0x80008514
Struct_80008514::Struct_80008514(int unk30, const Struct_80007C74& min,
                                 const Struct_80007C74& max)
    : unkC(0x40), unk18(sizeof(Struct_80009BD8), 0x18), unk34(min, max, 7, 2.5f) {
    this->unk30 = unk30;
}

// 0x800085B0
Struct_80008514::~Struct_80008514() {}

// 0x80008644
// Adds object o
void Struct_80008514::fn_80008644(Struct_80009DAC* o) {
    Struct_80009BD8* e = static_cast<Struct_80009BD8*>(unk18.fn_alloc());
    e->unkC = o;
    unkC.fn_800098DC(e);
    unk34.fn_80008AAC(e);
}

// 0x800086C0
// Removes object o
bool Struct_80008514::fn_800086C0(Struct_80009DAC* o) {
    Struct_80009BD8* e = unkC.fn_800099A8(o);
    unkC.fn_80009948(e);
    unk34.fn_80008A8C(e);
    unk18.fn_free(e);
    return true;
}

// 0x80008738
// Re-sorts object o after it's moved
bool Struct_80008514::fn_80008738(Struct_80009DAC* o) {
    Struct_80009BD8* e = unkC.fn_800099A8(o);
    return unk34.fn_800089B8(e);
}

// 0x80008780
// The objects passing f in the box (center, half extents), added to out; true if there were any
bool Struct_80008514::fn_80008780(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out) {
    return unk34.fn_80008914(center, extent, f, out);
}

// 0x800087A4
// The objects passing f touching the segment (start, end), added to out; true if there were any
bool Struct_80008514::fn_800087A4(const Struct_80007C74* start, const Struct_80007C74* end,
                                  const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out) {
    return unk34.fn_80008888(start, end, f, out);
}
