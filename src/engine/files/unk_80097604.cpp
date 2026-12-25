// The file name is made up (the original's isn't known).
// Modules: code and data loaded from "rad0" files (sections, the symbols they import and export, and
// the pointers to patch), linked against each other through a hash table of symbols, with a fallback
// for symbols none of them has. The names are made up.
// NON-MATCHING: 4 of 23 functions differ (fn_80097C24: the same instructions, with most registers
// numbered differently; the others by one instruction).
#include "engine/files/unk_80097604.h"
#include "engine/files/unk_80098F50.h"
#include <string.h>

// What a symbol none of the modules has is looked up with
void* (*lbl_804E68E0)(const char* name);
// The modules
Struct_80097924* lbl_804E68E4;

// What the sections are allocated and freed with
void* (*lbl_804E5688)(const char* name, int size, unsigned int align) = fn_80097604;
void (*lbl_804E568C)(const char* name, void* p) = fn_8009765C;

void* fn_80097604(const char* name, int size, unsigned int align) {
    if (align < 4) {
        align = 4;
    }
    char* p = new char[size + (align + 3)];
    char** r = (char**)((unsigned int)(p + (align + 3)) & ~(align - 1));
    r[-1] = p;
    return r;
}

void fn_8009765C(const char* name, void* p) {
    delete[] ((char**)p)[-1];
}

Struct_80097A70* fn_80097680(Struct_80098C90* s, const char* name) {
    Struct_80097A70* m = new Struct_80097A70;
    if (m->fn_80097C24(s, name)) {
        Struct_80008A8C* head = &lbl_804E68E4->unkC;
        m->unk0.unk4 = head;
        m->unk0.unk0 = head->unk0;
        head->unk0->unk4 = &m->unk0;
        head->unk0 = &m->unk0;
        return m;
    }
    delete m;
    return 0;
}

bool fn_80097724(Struct_80097A70* m) {
    for (Struct_80049D3C_Iter<Struct_80008A8C> it(&lbl_804E68E4->unkC); it.fn_valid(); ++it) {
        if (it.unk0 == &m->unk0) {
            m->unk0.unk0->unk4 = m->unk0.unk4;
            m->unk0.unk4->unk0 = m->unk0.unk0;
            delete m;
            return true;
        }
    }
    return false;
}

bool fn_800977BC(Struct_80097A70* m) {
    for (Struct_80049D3C_Iter<Struct_80008A8C> it(&lbl_804E68E4->unkC); it.fn_valid(); ++it) {
        if (it.unk0 == &m->unk0) {
            return m->fn_80098288();
        }
    }
    return false;
}

void* fn_80097834(const char* name) {
    Struct_8009845C* s = lbl_804E68E4->unk0.fn_800985A8(name);
    if (s != 0) {
        return s->unk8;
    }
    if (lbl_804E68E0 != 0) {
        return lbl_804E68E0(name);
    }
    return 0;
}

void fn_800978BC() {
    lbl_804E68E4 = new Struct_80097924;
}

void fn_800978F4() {
    delete lbl_804E68E4;
    lbl_804E68E4 = 0;
}

Struct_80097924::Struct_80097924() : unk0(0x80) {
    unkC.unk0 = &unkC;
    unkC.unk4 = &unkC;
}

Struct_80097924::~Struct_80097924() {
    // NON-MATCHING: small differences
    Struct_80008A8C* n = unkC.unk0;
    while (n != &unkC) {
        Struct_80097A70* m = (Struct_80097A70*)n;
        n = n->unk0;
        delete m;
    }
    unkC.unk0 = &unkC;
    unkC.unk4 = &unkC;
    Struct_80098398::Iterator it(&unk0);
    while (it.unk4 != 0) {
        Struct_8009845C* s = unk0.fn_80098654(&it);
        delete s;
    }
}

Struct_80097A70::Struct_80097A70() {
    unk88 = false;
    for (int i = 0; i < 8; i++) {
        unk8[i].unk0 = 0;
        unk8[i].unk4 = 0;
        unk8[i].unk8 = false;
    }
}

Struct_80097A70::~Struct_80097A70() {
    fn_8009817C();
}

// A module file's header: "rad0", its size, and where its names, sections and relocations are
struct Struct_80097C24_Header {
    int unk0;
    char unk4;
    char unk5;
    unsigned int unk8;
    int unkC;
    int unk10;
    int unk14;
};

// A section in a module file: which, whether it can be freed on its own, its name, alignment,
// offset and size
struct Struct_80097C24_Section {
    int unk0;
    int unk4;
    int unk8;
    unsigned int unkC;
    int unk10;
    unsigned int unk14;
};

bool Struct_80097A70::fn_80097C24(Struct_80098C90* s, const char*) {
    // NON-MATCHING: register allocation
    if (unk88) {
        return false;
    }
    char* data = 0;
    Struct_80097C24_Header h;
    if (s->fn_vt18(&h, sizeof(h)) == sizeof(h) && h.unk0 == 'rad0' && h.unk4 == 0 &&
        h.unk5 == ' ') {
        h.unk8 -= sizeof(h);
        data = new char[h.unk8];
        if (h.unk8 == s->fn_vt18(data, h.unk8)) {
            const char* names = &data[h.unkC - sizeof(h)];
            unsigned int count = *(unsigned int*)&data[h.unk10 - sizeof(h)];
            int* r = (int*)&data[h.unk14 - sizeof(h)];
            Struct_80097C24_Section* e =
                (Struct_80097C24_Section*)&data[h.unk10 - sizeof(h) + sizeof(int)];
            for (unsigned int i = 0; i < count; i++) {
                Section* sec = &unk8[e->unk0];
                sec->unk8 = e->unk4 != 0;
                sec->unkC = names + e->unk8;
                sec->unk0 = lbl_804E5688(sec->unkC.unk0, e->unk14, e->unkC);
                if (sec->unk0 == 0) {
                    goto fail;
                }
                s->fn_vtC(e->unk10, 0);
                if (e->unk14 != s->fn_vt18(sec->unk0, e->unk14)) {
                    goto fail;
                }
                e++;
            }
            bool done = false;
            while (!done) {
                int tag = *r++;
                switch (tag) {
                case 'ptch': {
                    Section* to = &unk8[r[0]];
                    Section* from = &unk8[r[1]];
                    unsigned int n = r[2];
                    r += 3;
                    for (unsigned int i = 0; i < n; i++) {
                        int offset = *r++;
                        *(int*)((char*)to->unk0 + offset) += (int)from->unk0;
                    }
                    break;
                }
                case 'expl': {
                    Section* sec = &unk8[r[0]];
                    unsigned int n = r[1];
                    r += 2;
                    for (unsigned int i = 0; i < n; i++) {
                        int name = r[0];
                        int offset = r[1];
                        r += 2;
                        const char* symName = names + name;
                        char* addr = (char*)sec->unk0 + offset;
                        Struct_80097924* lib = lbl_804E68E4;
                        Struct_8009845C* sym = lib->fn_find(symName);
                        if (sym != 0) {
                            // Already there: only the program's own symbols can be filled in
                            if (this == 0) {
                                if (sym->unk10 != 0) {
                                    sym = 0;
                                } else {
                                    sym->unk8 = addr;
                                }
                            } else {
                                sym = 0;
                            }
                        } else {
                            sym = new Struct_8009845C;
                            sym->unk4 = symName;
                            sym->unkC = 0;
                            sym->unk8 = addr;
                            sym->unk10 = this;
                            lib->unk0.fn_8009845C(sym);
                        }
                        if (sym != 0) {
                            sym->unkC = sec->unk4;
                            sec->unk4 = sym;
                        }
                    }
                    break;
                }
                case 'impl': {
                    int index = r[0];
                    unsigned int n = r[1];
                    r += 2;
                    for (unsigned int i = 0; i < n; i++) {
                        int name = r[0];
                        int offset = r[1];
                        r += 2;
                        *(void**)((char*)unk8[index].unk0 + offset) =
                            fn_80097834(names + name);
                    }
                    break;
                }
                case 'done':
                    done = true;
                    break;
                default:
                    goto fail;
                }
            }
            unk88 = true;
            if (data != 0) {
                delete data;
            }
            return true;
        }
    }
fail:
    if (data != 0) {
        delete data;
    }
    return false;
}

bool Struct_80097A70::fn_8009817C() {
    // NON-MATCHING: small differences
    if (unk88) {
        for (int i = 0; i < 8; i++) {
            Section* sec = &unk8[i];
            Struct_8009845C* e = sec->unk4;
            while (e != 0) {
                Struct_8009845C* next = e->unkC;
                lbl_804E68E4->fn_remove(e->unk4.unk0, this);
                e = next;
            }
            sec->unk4 = 0;
            if (sec->unk0 != 0) {
                lbl_804E568C(sec->unkC.unk0, sec->unk0);
                sec->unk0 = 0;
            }
        }
        unk88 = false;
        return true;
    }
    return false;
}

bool Struct_80097A70::fn_80098288() {
    // NON-MATCHING: small differences
    if (unk88) {
        for (int i = 0; i < 8; i++) {
            Section* sec = &unk8[i];
            if (sec->unk8) {
                Struct_8009845C* e = sec->unk4;
                while (e != 0) {
                    Struct_8009845C* next = e->unkC;
                    lbl_804E68E4->fn_remove(e->unk4.unk0, this);
                    e = next;
                }
                sec->unk4 = 0;
                if (sec->unk0 != 0) {
                    lbl_804E568C(sec->unkC.unk0, sec->unk0);
                    sec->unk0 = 0;
                }
            }
        }
        return true;
    }
    return false;
}

Struct_80098398::Struct_80098398(int size) {
    unk8 = size;
    unk0 = new Struct_8009845C*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

Struct_80098398::~Struct_80098398() {
    delete[] unk0;
}

Struct_8009845C* Struct_80098398::fn_8009845C(Struct_8009845C* s) {
    Struct_8009845C** link;
    for (link = &unk0[fn_hash(s->unk4.unk0) & (unk8 - 1)]; *link != 0; link = &(*link)->unk0) {
        int d = strcmp(s->unk4.unk0, (*link)->unk4.unk0);
        if (d == 0) {
            return *link;
        }
        if (d < 0) {
            break;
        }
    }
    s->unk0 = *link;
    *link = s;
    unk4++;
    return 0;
}

Struct_8009845C* Struct_80098398::fn_80098528(Struct_8009845C* s) {
    Struct_8009845C** link = &unk0[fn_hash(s->unk4.unk0) & (unk8 - 1)];
    for (; *link != 0; link = &(*link)->unk0) {
        if (s == *link) {
            *link = s->unk0;
            unk4--;
            return s;
        }
    }
    return 0;
}

Struct_8009845C* Struct_80098398::fn_800985A8(const Struct_8009A2A8& name) {
    for (Struct_8009845C* s = unk0[fn_hash(name.unk0) & (unk8 - 1)]; s != 0; s = s->unk0) {
        int d = strcmp(s->unk4.unk0, name.unk0);
        if (d == 0) {
            return s;
        }
        if (d > 0) {
            return 0;
        }
    }
    return 0;
}

Struct_8009845C* Struct_80098398::fn_80098654(Iterator* it) {
    if (it->unk4 != 0) {
        Struct_8009845C* s = it->unk4;
        it->fn_next();
        return fn_80098528(s);
    }
    return 0;
}
