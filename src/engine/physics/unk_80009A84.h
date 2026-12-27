#ifndef ENGINE_UNK_80009A84_H
#define ENGINE_UNK_80009A84_H

#include "engine/unk_types.h"

// An iterator over the entries (T) in a list
template <class T>
struct Struct_80009A84 {
    // 0x80009A84
    Struct_80009A84() {
        unk0 = 0;
        unk4 = 0;
    }
    // 0x80009A68
    Struct_80009A84(Struct_80008A8C* head) {
        unk0 = static_cast<T*>(head->unk0);
        unk4 = head;
    }
    // 0x80009A54
    // Through a copy of this: the original takes the iterator's address somewhere here, which keeps
    // the queries' iterators on the stack
    Struct_80009A84& operator=(const Struct_80009A84& it) {
        Struct_80009A84* p = this;
        p->unk0 = it.unk0;
        p->unk4 = it.unk4;
        return *p;
    }
    // 0x800099FC
    bool fn_800099FC() { return unk4 != 0 && static_cast<Struct_80008A8C*>(unk0) != unk4; }
    // 0x80009A30
    void operator++() { unk0 = static_cast<T*>(unk0->Struct_80008A8C::unk0); }
    // 0x80009A4C
    T* operator*() { return unk0; }

    /* 0x00 */ T* unk0;
    /* 0x04 */ Struct_80008A8C* unk4;
};

#endif
