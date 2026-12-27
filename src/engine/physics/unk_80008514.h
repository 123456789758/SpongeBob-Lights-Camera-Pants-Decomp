#ifndef ENGINE_UNK_80008514_H
#define ENGINE_UNK_80008514_H

#include "engine/physics/unk_80009BD8.h"
#include "engine/physics/unk_80009818.h"
#include "engine/physics/unk_80008B68.h"
#include "engine/memory/unk_8009597C.h"

// The spatial index of collidable objects (unk_80008514.cpp) and its parts. Placeholder names
// throughout.

// A free list over a pool of blocks of one size (a freed block's first word links it to the next):
// the spatial index's entries, the script parts (unk_80046E6C.cpp)
struct Struct_800087C8 {
    Struct_800087C8(int size, int count) : unk4(size, count) { unk0 = 0; }
    // 0x800087C8
    ~Struct_800087C8() {
        unk0 = 0;
        unk4.fn_80095B54();
    }

    void* fn_alloc() {
        void* p = unk0;
        if (unk0 != 0) {
            unk0 = *(void**)p;
        } else {
            p = unk4.fn_80095BC8();
        }
        return p;
    }

    void fn_free(void* p) {
        if (p != 0) {
            *(void**)p = unk0;
            unk0 = p;
        }
    }

    /* 0x00 */ void* unk0;
    /* 0x04 */ Struct_80095A70 unk4;
};

// The spatial index (kept in the world's list through the link it starts with)
class Struct_80008514 : public Struct_80008A8C {
public:
    Struct_80008514(int unk30, const Struct_80007C74& min, const Struct_80007C74& max);
    virtual ~Struct_80008514();
    virtual void fn_80008644(Struct_80009DAC* o);
    virtual bool fn_800086C0(Struct_80009DAC* o);
    virtual bool fn_80008738(Struct_80009DAC* o);
    virtual bool fn_80008780(const Struct_80007C74* center, const Struct_80007C74* extent,
                             const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out);
    virtual bool fn_800087A4(const Struct_80007C74* start, const Struct_80007C74* end,
                             const Struct_80009BF8* f, Struct_80009A94<Struct_80009DAC*>* out);

    /* 0x0C */ Struct_80009818<Struct_80009BD8> unkC;
    /* 0x18 */ Struct_800087C8 unk18;
    /* 0x30 */ int unk30;
    /* 0x34 */ Struct_80008B68<Struct_80009BD8> unk34;
};

#endif
