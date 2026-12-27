// The file name is made up (the original's isn't known).
// A count of how many times each name was added: the names are kept in a table with their counts,
// and it remembers how many times it's changed. The names are made up.
#include "game/system/unk_800CACC4.h"

// 0x800CACC4
Struct_800CACC4::Struct_800CACC4() : unk8(0x40) {
    unk4 = 0;
}

// 0x800CAD10
Struct_800CACC4::~Struct_800CACC4() {
}

// 0x800CAD74
void Struct_800CACC4::fn_800CAD74() {
    unk8.fn_clear();
    unk4++;
}

// 0x800CADB0
bool Struct_800CACC4::fn_800CADB0(const Struct_8009A2A8& name) {
    Struct_800CACC4_Value* v = fn_800CAEDC(name.unk0);
    if (v == 0) {
        Struct_800CACC4_Value value;
        value.unk4 = 0;
        value.unk0 = name;
        value.unk8 = false;
        value.unk9 = false;
        unk8.fn_insert(name, value);
        v = fn_800CAEDC(name.unk0);
    }
    v->unk4++;
    unk4++;
    return true;
}

// 0x800CAE7C
bool Struct_800CACC4::fn_800CAE7C(const char* name) {
    Struct_800CACC4_Value* v = fn_800CAEDC(name);
    if (v != 0 && v->unk4 > 0) {
        v->unk4--;
        unk4++;
        return true;
    }
    return false;
}

// 0x800CAEDC
Struct_800CACC4_Value* Struct_800CACC4::fn_800CAEDC(const char* name) {
    Struct_800CACC4_Value* v = unk8.fn_find(Struct_8009A2A8(name));
    if (v != 0) {
        return v;
    }
    return 0;
}
