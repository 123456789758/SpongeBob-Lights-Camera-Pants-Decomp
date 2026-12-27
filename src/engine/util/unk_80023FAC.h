#ifndef ENGINE_UNK_80023FAC_H
#define ENGINE_UNK_80023FAC_H

// Lists whose nodes know the list they're in. Placeholder names throughout.

template <class T>
struct Struct_80023FC0;

// A node in a list: the list it's in, and the next and previous nodes
template <class T>
struct Struct_80023FAC {
    Struct_80023FAC() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
    }
    // 0x80023FAC
    // The next one (0 at the end)
    T* fn_80023FAC() { return static_cast<T*>(unk4); }
    // Takes it out of the list it's in
    void fn_remove() {
        if (unk0 != 0) {
            if (unk8 != 0) {
                unk8->unk4 = unk4;
            }
            if (unk4 != 0) {
                unk4->unk8 = unk8;
            }
            if (static_cast<Struct_80023FC0<T>*>(unk0)->unkC == this) {
                static_cast<Struct_80023FC0<T>*>(unk0)->unkC = unk4;
            }
            if (static_cast<Struct_80023FC0<T>*>(unk0)->unk10 == this) {
                static_cast<Struct_80023FC0<T>*>(unk0)->unk10 = unk8;
            }
        }
        unk4 = 0;
        unk8 = 0;
        unk0 = 0;
    }

    /* 0x00 */ Struct_80023FAC* unk0;
    /* 0x04 */ Struct_80023FAC* unk4;
    /* 0x08 */ Struct_80023FAC* unk8;
};

// A node with a list of its own (the first and last nodes in it)
template <class T>
struct Struct_80023FC0 : public Struct_80023FAC<T> {
    Struct_80023FC0() {
        unkC = 0;
        unk10 = 0;
    }
    // Takes n out of the list it's in, and adds it at the end of this one
    void fn_add(Struct_80023FAC<T>* n) {
        if (n->unk0 != 0) {
            n->fn_remove();
        }
        n->unk8 = unk10;
        n->unk4 = 0;
        if (n->unk8 != 0) {
            n->unk8->unk4 = n;
        } else {
            unkC = n;
        }
        unk10 = n;
        n->unk0 = this;
    }
    // 0x80023FC0
    // The first one (0 if there are none)
    T* fn_80023FC0() { return static_cast<T*>(unkC); }

    /* 0x0C */ Struct_80023FAC<T>* unkC;
    /* 0x10 */ Struct_80023FAC<T>* unk10;
};

#endif
