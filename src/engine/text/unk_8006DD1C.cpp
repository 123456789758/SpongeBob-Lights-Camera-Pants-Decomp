// The file name is made up (the original's isn't known).
// The list of loaded string tables: loading and unloading them by name, and looking text up in all
// of them. The names are made up.
// NON-MATCHING: the table list's lookups are 94-99% (the list iterator temporary is put in different
// registers).
#include "engine/objects/unk_80021BB0.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80098F50.h"
#include <string.h>

// The list of loaded tables
Struct_8006DD1C* lbl_804E6810;

void fn_8006DD1C() {
    lbl_804E6810 = new Struct_8006DD1C_Head;
}

// Goes through the list of loaded tables
struct Struct_8006DD1C_Iter {
    Struct_8006DD1C_Iter() {
        unk0 = 0;
        unk4 = 0;
    }
    Struct_8006DD1C_Iter(Struct_8006DD1C* head) {
        unk0 = head->unk0;
        unk4 = head;
    }
    bool fn_valid() const {
        const Struct_8006DD1C_Iter* it = this;
        return it->unk4 != 0 && it->unk0 != it->unk4;
    }
    Struct_8006E47C* fn_get() const { return (Struct_8006E47C*)unk0; }
    Struct_8006DD1C_Iter& fn_next() {
        unk0 = unk0->unk0;
        return *this;
    }

    Struct_8006DD1C* unk0;
    Struct_8006DD1C* unk4;
};

// Drops a user of a table (freeing it with the last one)
static inline void fn_release(Struct_8006E47C* t) {
    if (--t->unk10 == 0) {
        delete t;
    }
}

void fn_8006DD54() {
    // NON-MATCHING: register moves, branch layout; register allocation
    Struct_8006DD1C* list = lbl_804E6810;
    if (list != 0) {
        Struct_8006DD1C* l;
        while ((l = list->unk0) != list) {
            fn_release((Struct_8006E47C*)l);
        }
        delete list;
        lbl_804E6810 = 0;
    }
}

bool fn_8006DDC0(const char* name) {
    // NON-MATCHING: loads and stores; register allocation (4 more instructions than the original)
    Struct_8009A2A8 path(name);
    path.fn_8009B5E0(true);
    Struct_8006DD1C_Iter it;
    for (it = Struct_8006DD1C_Iter(lbl_804E6810); it.fn_valid(); it.fn_next()) {
        Struct_8006E47C* t = it.fn_get();
        if (strcmp(t->unk8.unk0, path.unk0) == 0) {
            t->unk10++;
            return true;
        }
    }
    Struct_8006E47C* t = new Struct_8006E47C;
    t->unkC = new Struct_8006D244;
    t->unk4 = lbl_804E6810->unk4;
    t->unk0 = lbl_804E6810;
    lbl_804E6810->unk4->unk0 = t;
    lbl_804E6810->unk4 = t;
    if (t->unkC->fn_8006D494(path.unk0)) {
        t->unk8 = path;
        return true;
    }
    fn_release(t);
    return false;
}

bool fn_8006DF34(const char* name) {
    // NON-MATCHING: loads and stores; register allocation (1 more instruction than the original)
    Struct_8009A2A8 path(name);
    path.fn_8009B5E0(true);
    Struct_8006DD1C_Iter it;
    for (it = Struct_8006DD1C_Iter(lbl_804E6810); it.fn_valid(); it.fn_next()) {
        Struct_8006E47C* t = it.fn_get();
        if (strcmp(t->unk8.unk0, path.unk0) == 0) {
            fn_release(t);
            return true;
        }
    }
    return false;
}

bool fn_8006E018(const char* name, const unsigned short** text, Struct_8004C728* waves) {
    unsigned int id;
    if (fn_8006DC58(name, &id)) {
        return fn_8006E07C(id, text, waves);
    }
    *text = 0;
    return false;
}

bool fn_8006E07C(unsigned int id, const unsigned short** text, Struct_8004C728* waves) {
    // NON-MATCHING: instruction order; register allocation
    Struct_8006DD1C_Iter it;
    for (it = Struct_8006DD1C_Iter(lbl_804E6810); it.fn_valid(); it.fn_next()) {
        if (it.fn_get()->unkC->fn_8006D2F0(id, text, waves)) {
            return true;
        }
    }
    *text = 0;
    return false;
}

bool fn_8006E144(const char* name, const unsigned short** text, float* value) {
    // NON-MATCHING: register allocation
    unsigned int id;
    if (fn_8006DC58(name, &id)) {
        Struct_8006DD1C_Iter it;
        for (it = Struct_8006DD1C_Iter(lbl_804E6810); it.fn_valid(); it.fn_next()) {
            if (it.fn_get()->unkC->fn_8006D408(id, text, value)) {
                return true;
            }
        }
    }
    *text = 0;
    return false;
}

Struct_8009A2A8 fn_8006E210(const char* name) {
    // NON-MATCHING: register allocation, offsets or constants
    const unsigned short* text = 0;
    if (!fn_8006E018(name, &text, 0)) {
        return Struct_8009A2A8(name);
    }
    int n = 0;
    for (const unsigned short* c = text; *c != 0; c++) {
        n++;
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

Struct_8006E47C::Struct_8006E47C() {
    unkC = 0;
    unk10 = 1;
    unk4 = 0;
    unk0 = 0;
}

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
