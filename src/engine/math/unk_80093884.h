#ifndef ENGINE_UNK_80093884_H
#define ENGINE_UNK_80093884_H

#include "engine/physics/unk_80007BC8.h"

struct RwMatrix;
struct RtQuat;

// An entry of Struct_80093884: its key and value, flags (bit 0 set while it's in use) and the next
// entry in its chain
struct Struct_80093910 {
    void* unk0;
    void* unk4;
    unsigned int unk8;
    Struct_80093910* unkC;
};

// A hash table (chained in its own entries, a power of two of them): built from the fewest entries
// it keeps, the key's hash function and a key compare (0 for equal keys)
class Struct_80093884 {
public:
    Struct_80093884(unsigned int min, unsigned int (*hash)(const void* key),
                    int (*compare)(const void* a, const void* b));
    ~Struct_80093884();
    // Empties the table
    void fn_80093910();
    // Adds value under key; if the key is in already, its value is replaced (if replace is set)
    // and the old one returned (else value is returned)
    void* fn_800939BC(void* key, void* value, bool replace);
    // The value under key (0 if none)
    void* fn_80093B94(const void* key);
    // Doubles the number of entries (grow), else halves it (not below the fewest); false if it
    // didn't change
    bool fn_80093C48(int grow);

    Struct_80093910* unk0;
    // The next free entry (going down from the end)
    Struct_80093910* unk4;
    unsigned int unk8;
    unsigned int unkC;
    unsigned int unk10;
    unsigned int (*unk14)(const void* key);
    int (*unk18)(const void* a, const void* b);
};

// Transforms: from a quaternion (unk_80039F30.h has it, C linkage), looking from eye at target
// (two ways), turned from one pair of axes to another and looking, and turned by a quaternion
// (after, or before, what it does)
void fn_80093ED4(RwMatrix* m, const Struct_80007C74* eye, const Struct_80007C74* target,
                 const Struct_80007C74* up);
void fn_800941A4(Struct_80007BC8* m, const Struct_80007C74* eye, const Struct_80007C74* target,
                 const Struct_80007C74* up);
void fn_80094480(RwMatrix* m, const Struct_80007C74* eye, const Struct_80007C74* target,
                 const Struct_80007C74* up, int axisA, int axisB);
void fn_800945B8(RwMatrix* m, const RtQuat* q);
void fn_800946A0(RwMatrix* m, const RtQuat* q);
// Inverts a transform with no scale (in place), any transform (in place)
void fn_80094788(Struct_80007BC8* m);
void fn_80094840(RwMatrix* m);
// out = a's inverse, then b
void fn_80094AF4(Struct_80007BC8* out, const Struct_80007BC8* a, const Struct_80007BC8* b);
// Takes the scale out of the axes (into scale, if it's given); the scale of each axis
void fn_80094B58(Struct_80007BC8* m, Struct_80007C74* scale);
void fn_80094F10(const RwMatrix* m, Struct_80007C74* scale);
// m followed by b, b followed by m (both into m), and b followed by a into out
void fn_800951F8(RwMatrix* m, const RwMatrix* b);
void fn_800953D0(RwMatrix* m, const RwMatrix* b);
void fn_80095608(Struct_80007BC8* out, const Struct_80007BC8* a, const Struct_80007BC8* b);

// The identity transform and a zero one
extern Struct_80007BC8 lbl_804BFEA0;
extern Struct_80007BC8 lbl_804BFEE0;

#endif
