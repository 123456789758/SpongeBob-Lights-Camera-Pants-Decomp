// The file name is made up (the original's isn't known).
// An object's script part: running its script functions when it's switched on, killing its
// threads when it's switched off, and a table of values for its script (set from the object's
// data). The parts come from a pool. The names are made up.
// NON-MATCHING: fn_80046EA8 (97.9%): the new-expression takes the constructor's result where the
// target keeps the allocation in a register.
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/physics/unk_80008514.h"
#include "engine/memory/unk_8009597C.h"
#include "gmThread.h"
#include "gmMachine.h"

// Script functions of the object's resources, and their threads waiting on them
void fn_8006C540(Struct_80021F3C* o);
void fn_8006C770(Struct_80021F3C* o);

extern gmMachine* lbl_804E6770;
extern gmType lbl_804E6800;

// Kills the threads of the object ctx (unk_80044B78.cpp)
bool fn_80046E6C(gmThread* a_thread, void* ctx);

// The script parts' pool
Struct_800087C8 lbl_803ABCEC(sizeof(Struct_8004729C), 0x40);

// The object's script part, from its data (the names of the functions run when it's switched on)
// and its chunk of values
Struct_80023F8C* fn_80046EA8(Struct_80021F3C* o, Struct_80024768* data, Struct_80022270_Chunk* chunk) {
    // NON-MATCHING: register moves; register allocation (1 more instruction than the original)
    Struct_8004729C* p = new (lbl_803ABCEC.fn_alloc()) Struct_8004729C;
    p->fn_vt10(o);
    p->unk10 = chunk;
    if (data != 0) {
        const char** names = (const char**)data;
        p->unk8 = o->fn_80064600(names[0]);
        p->unkC = o->fn_80064600(names[1]);
        p->unk14_80 = names[2] == 0;
    }
    return p;
}

bool Struct_8004729C::fn_vt14() {
    if (unk14_40) {
        return true;
    }
    unk14_40 = true;
    if (unk10 != 0) {
        fn_80047464(unk10);
    }
    if (unk8 != -1) {
        gmFunctionObject* f = static_cast<gmFunctionObject*>(unk4->fn_800646AC(unk8));
        if (f != 0) {
            fn_800473AC(f, true);
        }
    }
    if (unkC != -1) {
        gmFunctionObject* f = static_cast<gmFunctionObject*>(unk4->fn_800646AC(unkC));
        if (f != 0) {
            fn_800473AC(f, true);
        }
    }
    if (!unk14_80 || unk14_20) {
        fn_800471B4();
    }
    return true;
}

void Struct_8004729C::fn_vt18() {
    if (unkC != -1 || unk8 != -1) {
        fn_8006C770(unk4);
    }
    unk14_40 = false;
    lbl_804E6770->ForEachThread(fn_80046E6C, unk4);
    unk18.Destruct(lbl_804E6770);
    if (unk34 != 0) {
        unk34->m_user = 0;
        unk34 = 0;
    }
}

void Struct_8004729C::fn_vt1C(bool show) {
    unk14_20 = show;
    if (show) {
        if (unk14_80 && unk14_40) {
            fn_800471B4();
        }
    } else if (unk14_80) {
        lbl_804E6770->ForEachThread(fn_80046E6C, unk4);
    }
}

void Struct_8004729C::fn_800471B4() {
    if (unkC != -1 || unk8 != -1) {
        fn_8006C540(unk4);
    }
}

void Struct_8004729C::fn_vt0C() {
    this->~Struct_8004729C();
    lbl_803ABCEC.fn_free(this);
}

gmUserObject* Struct_8004729C::fn_8004724C() {
    if (unk34 != 0) {
        return unk34;
    }
    unk34 = lbl_804E6770->AllocUserObject(unk4, lbl_804E6800);
    return unk34;
}

Struct_8004729C::Struct_8004729C() {
    unk34 = 0;
    unk8 = -1;
    unkC = -1;
    unk14_80 = true;
    unk14_40 = false;
    unk14_20 = false;
    unk10 = 0;
}

Struct_8004729C::~Struct_8004729C() {
    fn_vt18();
}

void Struct_8004729C::fn_800473AC(gmFunctionObject* f, bool now) {
    gmVariable self;
    self.SetUser(fn_8004724C());
    int id = 0;
    if (lbl_804E6770->ExecuteFunction(f, &id, now, 0, &self)) {
        gmThread* t = lbl_804E6770->GetThread(id);
        if (t != 0) {
            t->m_user = (int)unk4;
        }
    }
}

// A chunk of values: each with its type (an int, a float or a string), its name and its value
struct Struct_80047464_Value {
    int unk0;
    const char* unk4;
    union {
        int i;
        float f;
        const char* s;
    } unk8;
};

struct Struct_80047464_Chunk : public Struct_80022270_Chunk {
    unsigned int unk8;
    Struct_80047464_Value* unkC;
};

void Struct_8004729C::fn_80047464(Struct_80022270_Chunk* chunk) {
    Struct_80047464_Chunk* c = (Struct_80047464_Chunk*)chunk;
    for (unsigned int i = 0; i < c->unk8; i++) {
        Struct_80047464_Value* v = &c->unkC[i];
        switch (v->unk0) {
        case 0:
            fn_80047530(v->unk4, v->unk8.i);
            break;
        case 1:
            fn_80047570(v->unk4, v->unk8.f);
            break;
        case 2:
        case 3:
            fn_800475AC(v->unk4, v->unk8.s);
            break;
        }
    }
}

void Struct_8004729C::fn_80047530(const char* key, int value) {
    unk18.Set(lbl_804E6770, key, gmVariable(value));
}

void Struct_8004729C::fn_80047570(const char* key, float value) {
    unk18.Set(lbl_804E6770, key, gmVariable(value));
}

void Struct_8004729C::fn_800475AC(const char* key, const char* value) {
    unk18.Set(lbl_804E6770, key, gmVariable(lbl_804E6770->AllocStringObject(value)));
}

int Struct_8004729C::fn_80047610(const char* key, int def) {
    gmVariable v = unk18.Get(lbl_804E6770, key);
    if (v.m_type == GM_INT) {
        return v.m_value.m_int;
    }
    return def;
}

float Struct_8004729C::fn_8004766C(const char* key, float def) {
    gmVariable v = unk18.Get(lbl_804E6770, key);
    if (v.m_type == GM_FLOAT) {
        return v.m_value.m_float;
    }
    return def;
}

const char* Struct_8004729C::fn_800476D4(const char* key, const char* def) {
    gmVariable v = unk18.Get(lbl_804E6770, key);
    if (v.m_type == GM_STRING) {
        return ((gmStringObject*)v.m_value.m_ref)->GetString();
    }
    return def;
}
