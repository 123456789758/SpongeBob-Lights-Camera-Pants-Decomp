#ifndef ENGINE_UNK_80026CAC_H
#define ENGINE_UNK_80026CAC_H

#include "engine/unk_types.h"

class Struct_80021F3C;

// The slot a handle points at: its object, its generation, and the next free slot
struct Struct_80026ADC {
    // The object, if the slot is still the generation's
    Struct_80021F3C* fn_get(unsigned short generation) { return unk4 == generation ? unk0 : 0; }

    /* 0x00 */ Struct_80021F3C* unk0;
    /* 0x04 */ unsigned short unk4;
    /* 0x06 */ unsigned short unk6;
};

// The slots
extern Struct_80009A94<Struct_80026ADC> lbl_803ABC94;

// A handle to an object: its slot's generation (a slot's handles go stale when its object is freed)
// and the slot
union Struct_80026CAC {
    // 0x80044B6C
    Struct_80026CAC() { unk0 = 0; }
    // A copy of h (a handle made for a call is passed as it is, without another copy)
    Struct_80026CAC(const Struct_80026CAC& h) { unk0 = h.unk0; }
    // A handle to o
    Struct_80026CAC(Struct_80021F3C* o);
    Struct_80026CAC(const Struct_80021F3C& o);
    // Makes it a handle to o (or to nothing), and whether it's a handle to o
    Struct_80026CAC& operator=(Struct_80021F3C* o);
    bool operator==(Struct_80021F3C* o) const;
    // 0x800615C8
    // Whether it's the same handle as h
    bool operator==(const Struct_80026CAC& h) const { return unk0 == h.unk0; }
    // The object, looked up in the slot table (0 if it's been freed): what fn_getObject does,
    // through the slot's own method. Where this is used, the original's code reads the slot before
    // the call's other arguments.
    Struct_80021F3C* fn_get() const { return lbl_803ABC94.unk0[unk0s.unk2].fn_get(unk0s.unk0); }

    /* 0x00 */ unsigned int unk0;
    // Its generation and its slot
    /* 0x00 */ struct {
        /* 0x00 */ unsigned short unk0;
        /* 0x02 */ unsigned short unk2;
    } unk0s;
};

// The object h is a handle to (0 if that's been freed)
inline Struct_80021F3C* fn_getObject(const Struct_80026CAC& h) {
    const Struct_80026ADC& slot = lbl_803ABC94.unk0[h.unk0s.unk2];
    return slot.unk4 == h.unk0s.unk0 ? slot.unk0 : 0;
}
// The same, written with an if
inline Struct_80021F3C* fn_findObject(const Struct_80026CAC& h) {
    const Struct_80026ADC& slot = lbl_803ABC94.unk0[h.unk0s.unk2];
    if (slot.unk4 == h.unk0s.unk0) {
        return slot.unk0;
    }
    return 0;
}
// The same, through a copy of the handle
inline Struct_80021F3C* fn_getObjectCopy(const Struct_80026CAC& handle) {
    Struct_80026CAC h = handle;
    return fn_getObject(h);
}
// The object h is a handle to, as a T (0 if it's been freed)
template <class T>
inline T* fn_deref(Struct_80026CAC h) {
    T* o = static_cast<T*>(fn_findObject(h));
    return o != 0 ? o : 0;
}

#endif
