// Tethered & Weathered: A state machine class that runs states defined by other parts (their enter,
// leave and step functions are pointers to members, kept by name in tables of definitions). The file
// name and the names in it are made up.
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/minigames/bonus/tetheredandweathered/unk_8011154C.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/memory/unk_8009597C.h"
#include <new>
#include <string.h>

extern "C" {
int stricmp(const char* a, const char* b);
}

// The one table of definitions
Struct_80125D00_Table* lbl_804E6A28;

// 0x801257B8
// A state, with the functions it runs
Struct_80125D00_State::Struct_80125D00_State(const Struct_8009A2A8& name, Struct_80125D00_Begin enter,
                                             Struct_80125D00_Begin leave, Struct_80125D00_Step step) {
    unk0 = name;
    unk4 = enter;
    unk10 = leave;
    unk1C = step;
}

// 0x8012586C
// Whether a state's name is the given one, and whether it isn't
bool fn_8012586C(const Struct_80125D00_State* s, const char* name) {
    return stricmp(s->unk0.fn_80069074(), name) == 0;
}

// 0x80125898
bool fn_80125898(const Struct_80125D00_State* s, const char* name) {
    return stricmp(s->unk0.fn_80069074(), name) != 0;
}

// 0x801258C8
// Adds a state under its name
void Struct_80125D00_Def::fn_801258C8(const Struct_8009A2A8& name, Struct_80125D00_State* state) {
    unk0->fn_insert(name, state);
}

// 0x801258F4
// The state with the name (0 if there isn't one)
Struct_80125D00_State* Struct_80125D00_Def::fn_801258F4(const Struct_8009A2A8& name) {
    Struct_80125D00_State** s = unk0->fn_find(name);
    if (s != 0) {
        return *s;
    }
    return 0;
}

// 0x8012592C
// Makes the table of definitions
void fn_8012592C() {
    lbl_804E6A28 = new Struct_80125D00_Table;
}

// 0x80125964
// Lets go of the table of definitions
void fn_80125964() {
    delete lbl_804E6A28;
    lbl_804E6A28 = 0;
}

// 0x801259C0
Struct_80125D00_Table* fn_801259C0() {
    return lbl_804E6A28;
}

// 0x801259C8
// Makes the definition with that name: a copy of from's states, or an empty one
Struct_80125D00_Def* Struct_80125D00_Table::fn_801259C8(const Struct_8009A2A8& name,
                                                        Struct_80125D00_Def* from) {
    if (unk0 == 0) {
        unk0 = new Struct_80126020<Struct_80125D00_Def*>(0x40);
    }
    Struct_80125D00_Def* def;
    if (from != 0) {
        def = new Struct_80125D00_Def(*from);
    } else {
        def = new Struct_80125D00_Def;
    }
    unk0->fn_insert(name, def);
    return def;
}

// 0x80125BC0
// Takes the definition with that name out, with its states (and the table when it's empty)
void Struct_80125D00_Table::fn_80125BC0(const Struct_8009A2A8& name) {
    Struct_80125D00_Def* def = fn_80125CB8(name);
    unk0->fn_remove(name);
    delete def;
    if (unk0->unk4 == 0) {
        delete unk0;
        unk0 = 0;
    }
}

// 0x80125CB8
// The definition with that name (0 if there isn't one)
Struct_80125D00_Def* Struct_80125D00_Table::fn_80125CB8(const Struct_8009A2A8& name) {
    if (unk0 == 0) {
        return 0;
    }
    Struct_80125D00_Def** d = unk0->fn_find(name);
    if (d != 0) {
        return *d;
    }
    return 0;
}

// 0x80125D00
Struct_80125D00::Struct_80125D00() {
    unk4 = false;
    unk8 = 0;
    unkC = 0;
    unk10 = 0;
    unk14 = 0;
    unk18 = 0.0f;
}

// 0x80125D30
Struct_80125D00::~Struct_80125D00() {
}

// 0x80125D78
// Gives it the states it can be in
void Struct_80125D00::fn_80125D78(Struct_80125D00_Def* def) {
    fn_80125D98(def);
}

// 0x80125D98
void Struct_80125D00::fn_80125D98(Struct_80125D00_Def* def) {
    fn_80125DD4();
    unk8 = def;
}

// 0x80125DD4
// Leaves the state it's in and stops
void Struct_80125D00::fn_80125DD4() {
    unk4 = false;
    if (unk10 != 0 && unk10->unk10 != 0) {
        (this->*unk10->unk10)();
    }
    unkC = 0;
    unk10 = 0;
    unk14 = 0;
}

// 0x80125E44
// Tells it to go to the state with that name (at once, or after the delay; with force it only
// cancels the wait when it's in that state already)
void Struct_80125D00::fn_vt0C(const Struct_8009A2A8& name, bool force, float delay) {
    Struct_80125D00_State* s = unk8->fn_801258F4(name);
    if (force && s == unk10) {
        if (unk14 != 0) {
            unk14 = 0;
        }
    } else {
        unk14 = s;
        unk18 = delay;
        unk4 = true;
    }
}

// 0x80125EE0
// Steps it on by dt: leaves the state it's in when another is waiting, enters it when the wait is
// over, and runs the step of the one it's in
void Struct_80125D00::fn_80125EE0(float dt) {
    if (unk18 > 0.0f) {
        unk18 -= dt;
    }
    if (unk4) {
        if (unk10 != 0 && unk14 != 0) {
            if (unk10->unk10 != 0) {
                (this->*unk10->unk10)();
            }
            unkC = unk10;
            unk10 = 0;
        }
        if (unk10 == 0 && unk14 != 0 && unk18 <= 0.0f) {
            unk10 = unk14;
            unk14 = 0;
            if (unk10->unk4 != 0) {
                (this->*unk10->unk4)();
            }
        }
        if (unk10 != 0 && unk10->unk1C != 0) {
            (this->*unk10->unk1C)(dt);
        }
    }
}

// 0x80126020, 0x801261A0
template <class T>
Struct_80126020<T>::Struct_80126020(unsigned int buckets) {
    unk8 = buckets;
    unk0 = new Node*[buckets];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x80126090, 0x80126210
template <class T>
Struct_80126020<T>::~Struct_80126020() {
    fn_clear();
    delete[] unk0;
}

// 0x801260E8, 0x80126268
template <class T>
T* Struct_80126020<T>::fn_find(const Struct_8009A2A8& name) {
    Node** p = &unk0[(unk8 - 1) & fn_hash(name.unk0)];
    while (*p != 0) {
        int c = strcmp((*p)->unk0.unk0, name.unk0);
        if (c == 0) {
            return &(*p)->unk4;
        }
        if (c > 0) {
            return 0;
        }
        p = &(*p)->unk8;
    }
    return 0;
}

// 0x801266A0, 0x80126414
template <class T>
bool Struct_80126020<T>::fn_insert(const Struct_8009A2A8& name, const T& value) {
    Node** p = &unk0[(unk8 - 1) & fn_hash(name.unk0)];
    while (*p != 0) {
        int c = strcmp(name.unk0, (*p)->unk0.unk0);
        if (c == 0) {
            return false;
        }
        if (c < 0) {
            break;
        }
        p = &(*p)->unk8;
    }
    Node* n = new (fn_800959F4(sizeof(Node), 0)) Node;
    n->unk0 = name;
    n->unk4 = value;
    n->unk8 = *p;
    *p = n;
    unk4++;
    return true;
}

// 0x801265AC, 0x80126320
template <class T>
bool Struct_80126020<T>::fn_remove(const Struct_8009A2A8& name) {
    Node** p = &unk0[(unk8 - 1) & fn_hash(name.unk0)];
    while (*p != 0) {
        int c = strcmp((*p)->unk0.unk0, name.unk0);
        if (c == 0) {
            unk4--;
            Node* n = *p;
            *p = n->unk8;
            n->~Node();
            fn_80095A24(n);
            return true;
        }
        if (c > 0) {
            return false;
        }
        p = &(*p)->unk8;
    }
    return false;
}

// 0x801267A4, 0x80126518
template <class T>
void Struct_80126020<T>::fn_clear() {
    for (int i = unk8; i-- != 0;) {
        Node* n = unk0[i];
        while (n != 0) {
            Node* next = n->unk8;
            n->~Node();
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}
