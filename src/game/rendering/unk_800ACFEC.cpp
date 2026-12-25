// The file name is made up (the original's isn't known).
// The animated materials' manager: the name an entry is kept under (its material's texture's name),
// finding an entry (by the material's animations, or by a name), making one (put in the list in
// order, the tables by pointer and by name, and the list of the ones whose animations play) and
// letting go of one; and the two hash tables it keeps its entries in. The names are made up.
#include "game/rendering/unk_800AB6D8.h"
#include "game/rendering/unk_800ACFEC.h"
#include "engine/files/unk_80097604.h"
#include <string.h>

// The hash of a material's address, and which of two comes first (0 if they're the same)
static inline unsigned int fn_hash(const unsigned int& key) {
    return key >> 3;
}
static inline int fn_compare(const unsigned int& a, const unsigned int& b) {
    return a - b;
}

// 0x800ACFEC
Struct_800ACFEC::Struct_800ACFEC(int size) {
    unk8 = size;
    unk0 = new Struct_800AD0B4_Node*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x800AD05C
Struct_800ACFEC::~Struct_800ACFEC() {
    fn_800AD670();
    delete[] unk0;
}

// 0x800AD0B4
Struct_800ABC78_Entry** Struct_800ACFEC::fn_800AD0B4(const Struct_8009A2A8* key) {
    Struct_800AD0B4_Node** link = &unk0[(unk8 - 1) & fn_hash(key->unk0)];
    for (; *link != 0; link = &(*link)->unk8) {
        int d = strcmp((*link)->unk0.unk0, key->unk0);
        if (d == 0) {
            return &(*link)->unk4;
        }
        if (d > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x800AD16C
Struct_800AD16C::Struct_800AD16C(int size) {
    unk8 = size;
    unk0 = new Struct_800AD16C_Node*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x800AD1DC
Struct_800AD16C::~Struct_800AD16C() {
    fn_800AD3FC();
    delete[] unk0;
}

// 0x800AD234
Struct_800ABC78_Entry** Struct_800AD16C::fn_800AD234(const unsigned int* key) {
    unsigned int h = fn_hash(*key);
    Struct_800AD16C_Node** link = &unk0[(unk8 - 1) & h];
    for (; *link != 0; link = &(*link)->unk8) {
        int d = fn_compare((*link)->unk0, *key);
        if (d == 0) {
            return &(*link)->unk4;
        }
        if (d > 0) {
            return 0;
        }
    }
    return 0;
}

// 0x800AD294
bool Struct_800AD16C::fn_800AD294(const unsigned int* key) {
    unsigned int h = fn_hash(*key);
    Struct_800AD16C_Node** link = &unk0[(unk8 - 1) & h];
    for (; *link != 0; link = &(*link)->unk8) {
        int d = fn_compare((*link)->unk0, *key);
        if (d == 0) {
            unk4--;
            Struct_800AD16C_Node* n = *link;
            *link = n->unk8;
            fn_80095A24(n);
            return true;
        }
        if (d > 0) {
            return false;
        }
    }
    return false;
}

// 0x800AD328
bool Struct_800AD16C::fn_800AD328(const unsigned int* key, Struct_800ABC78_Entry* const* value) {
    unsigned int h = fn_hash(*key);
    Struct_800AD16C_Node** link = &unk0[(unk8 - 1) & h];
    for (; *link != 0; link = &(*link)->unk8) {
        int d = fn_compare(*key, (*link)->unk0);
        if (d == 0) {
            return false;
        }
        if (d < 0) {
            break;
        }
    }
    void* p = fn_800959F4(sizeof(Struct_800AD16C_Node), 0);
    Struct_800AD16C_Node* n = static_cast<Struct_800AD16C_Node*>(p);
    n->unk0 = *key;
    n->unk4 = *value;
    n->unk8 = *link;
    *link = n;
    unk4++;
    return true;
}

// 0x800AD3FC
void Struct_800AD16C::fn_800AD3FC() {
    for (int i = unk8; i-- != 0;) {
        Struct_800AD16C_Node* n = unk0[i];
        while (n != 0) {
            Struct_800AD16C_Node* next = n->unk8;
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x800AD478
bool Struct_800ACFEC::fn_800AD478(const Struct_8009A2A8* key) {
    unsigned int h = fn_hash(key->unk0);
    for (Struct_800AD0B4_Node** link = &unk0[(unk8 - 1) & h]; *link != 0; link = &(*link)->unk8) {
        int d = strcmp((*link)->unk0.unk0, key->unk0);
        if (d == 0) {
            unk4--;
            Struct_800AD0B4_Node* n = *link;
            *link = n->unk8;
            n->~Struct_800AD0B4_Node();
            fn_80095A24(n);
            return true;
        }
        if (d > 0) {
            return false;
        }
    }
    return false;
}

// 0x800AD56C
bool Struct_800ACFEC::fn_800AD56C(const Struct_8009A2A8* key, Struct_800ABC78_Entry* const* value) {
    unsigned int h = fn_hash(key->unk0);
    Struct_800AD0B4_Node** link;
    for (link = &unk0[(unk8 - 1) & h]; *link != 0; link = &(*link)->unk8) {
        int d = strcmp(key->unk0, (*link)->unk0.unk0);
        if (d == 0) {
            return false;
        }
        if (d < 0) {
            break;
        }
    }
    Struct_800AD0B4_Node* n = new (fn_800959F4(sizeof(Struct_800AD0B4_Node), 0)) Struct_800AD0B4_Node;
    n->unk0 = *key;
    n->unk4 = *value;
    n->unk8 = *link;
    *link = n;
    unk4++;
    return true;
}

// 0x800AD670
void Struct_800ACFEC::fn_800AD670() {
    for (int i = unk8; i-- != 0;) {
        Struct_800AD0B4_Node* n = unk0[i];
        while (n != 0) {
            Struct_800AD0B4_Node* next = n->unk8;
            n->~Struct_800AD0B4_Node();
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}
