// The file name is made up (the original's isn't known).
// A list of the systems run each frame: finding one by name, adding and taking out, and starting,
// stepping, drawing and stopping them all. The names are made up.
#include "engine/world/unk_80061FC8.h"
#include <string.h>

// 0x80061FC8
Struct_80061FC8::Struct_80061FC8() {}

// 0x80061FE4
Struct_80061FC8::~Struct_80061FC8() {}

// 0x8006202C
Struct_8002A6E8* Struct_80061FC8::fn_8006202C(const char* name) {
    Struct_80049D3C_Iter<Struct_8002A6E8> it;
    for (it.fn_begin(&unk4); it.fn_valid(); ++it) {
        if (strcmp((*it)->unk14.unk0, name) == 0) {
            return *it;
        }
    }
    return 0;
}

// 0x800620CC
bool Struct_80061FC8::fn_800620CC(Struct_8002A6E8* s, const Struct_8009A2A8& name) {
    s->unk4 = unk4.unk4;
    s->unk0 = &unk4;
    unk4.unk4->unk0 = s;
    unk4.unk4 = s;
    s->unk10 = this;
    s->unk14 = name;
    return true;
}

// 0x80062118
bool Struct_80061FC8::fn_80062118(Struct_8002A6E8* s) {
    if (s->unk10 == this) {
        s->unk0->unk4 = s->unk4;
        s->unk4->unk0 = s->unk0;
        s->unk10 = 0;
        return true;
    }
    return false;
}

// 0x80062154
bool Struct_80061FC8::fn_vt0C() {
    fn_8002A754();
    bool ok = true;
    Struct_80049D3C_Iter<Struct_8002A6E8> it;
    for (it.fn_begin(&unk4); it.fn_valid();) {
        if (!(*it)->fn_vt0C()) {
            (*it)->fn_vt18();
            ok = false;
            Struct_8002A6E8* s = *it;
            it++;
            fn_80068FC8(s);
        } else {
            ++it;
        }
    }
    return ok;
}

// 0x80062244
bool Struct_80061FC8::fn_vt10(float dt) {
    Struct_80049D3C_Iter<Struct_8002A6E8> it;
    for (it.fn_begin(&unk4); it.fn_valid();) {
        Struct_8002A6E8* s = *it;
        ++it;
        if (s->unkC) {
            s->fn_vt10(dt);
        }
    }
    return true;
}

// 0x800622E4
bool Struct_80061FC8::fn_vt14(float dt) {
    Struct_80049D3C_Iter<Struct_8002A6E8> it;
    for (it.fn_begin(&unk4); it.fn_valid(); ++it) {
        if ((*it)->unkD) {
            (*it)->fn_vt14(dt);
        }
    }
    return true;
}

// 0x80062388
bool Struct_80061FC8::fn_vt18() {
    // (the last one started first)
    bool ok = true;
    Struct_80049D3C_Iter<Struct_8002A6E8> it;
    for (it.fn_rbegin(&unk4); it.fn_valid(); --it) {
        if (!(*it)->fn_vt18()) {
            ok = false;
        }
    }
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
    return ok;
}
