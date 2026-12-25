// The file name is made up (the original's isn't known).
// Makes the shared, reference-counted wrapper round a RenderWare animation (released in
// unk_8001BE4C.cpp). The names are made up.
// NON-MATCHING: only the literal pool's name differs. This file also emits a weak copy of the
// array's destructor the original's linker dropped.
#include "engine/animation/unk_8001BDBC.h"
#include "engine/memory/unk_8009597C.h"
#include <new>

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

// A new one for anim, on the engine heap
Struct_8001BDBC* fn_8001BDBC(RtAnimAnimation* anim) {
    Struct_8001BDBC* p = new (fn_800959F4(sizeof(Struct_8001BDBC), 0)) Struct_8001BDBC;
    p->unk3C = anim;
    return p;
}
