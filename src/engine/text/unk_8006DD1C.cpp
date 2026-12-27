// The file name is made up (the original's isn't known).
// The list of loaded string tables: loading and unloading them by name, and looking text up in all
// of them. The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80098F50.h"
#include <string.h>

// The list of loaded tables
Struct_8006DD1C_Head* lbl_804E6810;

// 0x8006DD1C
void fn_8006DD1C() {
    lbl_804E6810 = new Struct_8006DD1C_Head;
}

// Where an iteration is: a table's link and the list's head (nothing until it's given them)
struct Struct_8006DD1C_Pos {
    Struct_8006DD1C_Pos() {
        unk0 = 0;
        unk4 = 0;
    }

    /* 0x00 */ Struct_8006DD1C* unk0;
    /* 0x04 */ Struct_8006DD1C* unk4;
};

// Goes through the list of loaded tables
struct Struct_8006DD1C_Iter : public Struct_8006DD1C_Pos {
    Struct_8006DD1C_Iter(Struct_8006DD1C* node, Struct_8006DD1C* head) {
        unk0 = node;
        unk4 = head;
    }
    bool fn_valid() const {
        const Struct_8006DD1C_Iter* it = this;
        Struct_8006DD1C* end = it->unk4;
        return end != 0 && it->unk0 != end;
    }
    Struct_8006E47C* fn_get() const { return (Struct_8006E47C*)unk0; }
    Struct_8006DD1C_Iter& fn_next() {
        unk0 = fn_get()->unk0;
        return *this;
    }
};

// Drops a user of a table (freeing it with the last one)
static inline void fn_release(Struct_8006E47C* t) {
    if (--t->unk10 == 0) {
        delete t;
    }
}

inline Struct_8006DD1C_Head::~Struct_8006DD1C_Head() {
    while (unk0 != this) {
        fn_release((Struct_8006E47C*)unk0);
    }
}

// 0x8006DD54
void fn_8006DD54() {
    if (lbl_804E6810 != 0) {
        delete lbl_804E6810;
        lbl_804E6810 = 0;
    }
}

static inline void fn_pushBack(Struct_8006DD1C* list, Struct_8006DD1C* t) {
    t->unk4 = list->unk4;
    t->unk0 = list;
    list->unk4->unk0 = t;
    list->unk4 = t;
}

// 0x8006DDC0
bool fn_8006DDC0(const char* name) {
    Struct_8009A2A8 path(name);
    path.fn_8009B5E0(true);
    for (Struct_8006DD1C_Iter it(lbl_804E6810->unk0, lbl_804E6810); it.fn_valid(); it.fn_next()) {
        Struct_8006E47C* t = it.fn_get();
        if (strcmp(t->unk8.unk0, path.unk0) == 0) {
            t->unk10++;
            return true;
        }
    }
    Struct_8006E47C* t = new Struct_8006E47C;
    t->unkC = new Struct_8006D244;
    fn_pushBack(lbl_804E6810, t);
    if (t->unkC->fn_8006D494(path.unk0)) {
        t->unk8 = path;
        return true;
    }
    fn_release(t);
    return false;
}

// 0x8006DF34
bool fn_8006DF34(const char* name) {
    Struct_8009A2A8 path(name);
    path.fn_8009B5E0(true);
    for (Struct_8006DD1C_Iter it(lbl_804E6810->unk0, lbl_804E6810); it.fn_valid(); it.fn_next()) {
        Struct_8006E47C* t = it.fn_get();
        if (strcmp(t->unk8.unk0, path.unk0) == 0) {
            fn_release(t);
            return true;
        }
    }
    return false;
}

// 0x8006E018
bool fn_8006E018(const char* name, const unsigned short** text, Struct_8004C728* waves) {
    unsigned int id;
    if (fn_8006DC58(name, &id)) {
        return fn_8006E07C(id, text, waves);
    }
    *text = 0;
    return false;
}

// 0x8006E07C
bool fn_8006E07C(unsigned int id, const unsigned short** text, Struct_8004C728* waves) {
    for (Struct_8006DD1C_Iter it(lbl_804E6810->unk0, lbl_804E6810); it.fn_valid(); it.fn_next()) {
        if (it.fn_get()->unkC->fn_8006D2F0(id, text, waves)) {
            return true;
        }
    }
    *text = 0;
    return false;
}

// 0x8006E144
bool fn_8006E144(const char* name, const unsigned short** text, float* value) {
    unsigned int id;
    if (fn_8006DC58(name, &id)) {
        for (Struct_8006DD1C_Iter it(lbl_804E6810->unk0, lbl_804E6810); it.fn_valid(); it.fn_next()) {
            if (it.fn_get()->unkC->fn_8006D408(id, text, value)) {
                return true;
            }
        }
    }
    *text = 0;
    return false;
}

// 0x8006E210
Struct_8009A2A8 fn_8006E210(const char* name) {
    const unsigned short* text = 0;
    if (!fn_8006E018(name, &text, 0)) {
        return Struct_8009A2A8(name);
    }
    int n = 0;
    for (const unsigned short* c = text; *c != 0; c++, n++) {
    }
    if (n > 0) {
        Struct_8009A2A8 s;
        char* p = s.fn_8009BB80(n);
        for (int i = 0; i < n; i++) {
            p[i] = text[i];
        }
        s.fn_8009BC10(-1);
        return s;
    }
    // The empty string (unk_8009A140.h has it as a char*: it's really a Struct_8009A2A8)
    return *(const Struct_8009A2A8*)&Struct_8009A2A8::lbl_804E68E8;
}

// 0x8006E47C
Struct_8006E47C::Struct_8006E47C() {
    unkC = 0;
    unk10 = 1;
    unk4 = 0;
    unk0 = 0;
}

// 0x8006E4B0
Struct_8006E47C::~Struct_8006E47C() {
    if (unkC != 0) {
        delete unkC;
        unkC = 0;
    }
    if (unk0 != 0) {
        unk0->unk4 = unk4;
        unk4->unk0 = unk0;
        unk4 = 0;
        unk0 = 0;
    }
}
