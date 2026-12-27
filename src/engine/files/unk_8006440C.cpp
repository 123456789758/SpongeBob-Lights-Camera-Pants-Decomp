// The file name is made up (the original's isn't known).
// The sets of resources objects take: a set knows its resources by name, and tells the objects using
// it when they've all loaded. The names are made up.
#include "engine/files/unk_80063AFC.h"
#include "engine/files/unk_80098F50.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/util/unk_8009C08C.h"
#include "gmThread.h"
#include "dolphin/os.h"

extern "C" {
int stricmp(const char* a, const char* b);
}

// The sets of resources

// 0x8006440C
Struct_8006440C::Struct_8006440C() {
    unk10 = false;
    unk11 = false;
    unkC = 0;
    unk4 = 0;
    unk0 = 0;
}

// 0x80064434
Struct_8006440C::~Struct_8006440C() {
    fn_800644D4();
}

// 0x80064490
void Struct_8006440C::fn_80064490(Struct_8006477C* r) {
    fn_800644D4();
    r->fn_80064D00(this);
}

// 0x800644D4
void Struct_8006440C::fn_800644D4() {
    if (unkC != 0) {
        unkC->fn_80064D30(this);
    }
}

// 0x80064504
bool Struct_8006440C::fn_80064504() {
    if (unkC != 0 && !unk10) {
        unkC->fn_80064E40(this);
        return true;
    }
    return false;
}

// 0x8006454C
bool Struct_8006440C::fn_8006454C() {
    if (unkC != 0 && unk10) {
        unkC->fn_8006500C(this);
        return true;
    }
    return false;
}

// 0x80064594
void Struct_8006440C::fn_80064594() {
    if (unk10 && unk11) {
        fn_vt0C();
        fn_vt10();
    }
    unk11 = false;
}

// 0x80064600
int Struct_8006440C::fn_80064600(const char* name) {
    if (name != 0) {
        for (unsigned int i = 0; i < unkC->unk34->unk4; i++) {
            if (stricmp(unkC->unk34->unk8[i].unk0, name) == 0) {
                return i;
            }
        }
    }
    return -1;
}

// 0x80064694
const char* Struct_8006440C::fn_80064694(int i) {
    return unkC->unk34->unk8[i].unk0;
}

// 0x800646AC
void* Struct_8006440C::fn_800646AC(int i) {
    return unkC->fn_80065128(i);
}

// 0x800646D0
void* Struct_8006440C::fn_800646D0(const char* name) {
    int i = fn_80064600(name);
    if (i != -1) {
        return unkC->fn_80065128(i);
    }
    return 0;
}

// 0x8006477C
Struct_8006477C::Struct_8006477C() {
    unk34 = 0;
    unk38 = false;
    unk39 = false;
    unk4 = 0;
    unk0 = 0;
    unk8 = 0;
}

// 0x800647D0
Struct_8006477C::Struct_8006477C(Struct_8006477C_Desc* desc) {
    unk34 = desc;
    unk24.fn_resize(desc->unk4);
    for (unsigned int i = 0; i < desc->unk4; i++) {
        unk24.unk0[i].unk0 = 0;
        unk24.unk0[i].unk4 = false;
    }
    unk38 = false;
    unk39 = false;
    unk4 = 0;
    unk0 = 0;
    unk8 = 0;
}

// 0x800648C4
Struct_8006477C::~Struct_8006477C() {
    if (unk38) {
        fn_80064C40();
    }
    if (unk0 != 0) {
        unk0->unk4 = unk4;
        unk4->unk0 = unk0;
        unk4 = 0;
        unk0 = 0;
    }
}

// 0x80064964
bool Struct_8006477C::fn_80064964(void* x) {
    if (unkC.fn_count() == 0 && unk14.fn_count() == 0 && unk1C.fn_count() == 0) {
        if (unk38) {
            fn_80064C40();
        }
        Struct_8006477C_Desc* desc = (Struct_8006477C_Desc*)x;
        unk34 = desc;
        unk24.fn_resize(desc->unk4);
        for (unsigned int i = 0; i < desc->unk4; i++) {
            unk24.unk0[i].unk0 = 0;
            unk24.unk0[i].unk4 = false;
        }
        unk38 = false;
        unk39 = false;
        return true;
    }
    return false;
}

// 0x80064AA8
int Struct_8006477C::fn_80064AA8() {
    if (unk38 == true && !unk39) {
        bool loaded = true;
        if (unk24.unk4 != 0) {
            for (int i = unk24.unk4 - 1; i >= 0; i--) {
                if (!unk24[i].unk4) {
                    if (unk24[i].unk0->fn_80067BF8() == 1) {
                        loaded = false;
                        break;
                    }
                    unk24[i].unk4 = true;
                }
            }
        }
        if (loaded) {
            unk39 = true;
            if (unk0 != 0) {
                unk0->unk4 = unk4;
                unk4->unk0 = unk0;
                unk4 = 0;
                unk0 = 0;
            }
            while (unk14.unk0 != &unk14) {
                Struct_8006440C* u = static_cast<Struct_8006440C*>(unk14.fn_popFront());
                unk1C.fn_pushFront(u);
                u->unk10 = true;
                if (!u->unk11) {
                    u->fn_vt0C();
                    u->fn_vt10();
                }
            }
            return 0;
        }
        return 1;
    }
    return 0;
}

// 0x80064C40
bool Struct_8006477C::fn_80064C40() {
    if (unk24.unk4 != 0) {
        for (int i = unk24.unk4 - 1; i >= 0; i--) {
            if (unk24[i].unk0 != 0) {
                unk24[i].unk0->fn_80067BCC();
            }
            unk24[i].unk0 = 0;
        }
    }
    unk38 = false;
    unk39 = false;
    if (unk0 != 0) {
        unk0->unk4 = unk4;
        unk4->unk0 = unk0;
        unk4 = 0;
        unk0 = 0;
    }
    return true;
}

// 0x80064D00
bool Struct_8006477C::fn_80064D00(Struct_8006440C* u) {
    unkC.fn_pushBack(u);
    u->unkC = this;
    u->unk10 = false;
    return true;
}

// 0x80064D30
void Struct_8006477C::fn_80064D30(Struct_8006440C* u) {
    fn_80068FC8(u);
    u->unk4 = 0;
    u->unk0 = 0;
    u->unkC = 0;
    u->unk10 = false;
    if (unk1C.fn_80069018() && unk14.fn_80069018() && unk38) {
        fn_80064C40();
    }
}

inline void Struct_8006477C::fn_load() {
    for (unsigned int i = 0; i < unk24.unk4; i++) {
        Struct_8006477C_Item* item = &unk34->unk8[i];
        Struct_80065730* type = fn_80067554(item->unk4);
        unk24[i].unk4 = false;
        if (type != 0) {
            unk24[i].unk0 = fn_80067744(item->unk0, type, (int)item->unk0);
        } else {
            unk24[i].unk0 = fn_80067588(item->unk0, (int)item->unk0);
        }
        if (unk24[i].unk0 == 0) {
            unk24[i].unk4 = true;
        }
    }
    unk38 = true;
    unk39 = false;
    if (unk8 != 0 && unk0 == 0) {
        unk8->fn_pushBack(this);
    }
}

// 0x80064E40
void Struct_8006477C::fn_80064E40(Struct_8006440C* u) {
    fn_80068FC8(u);
    u->unk4 = 0;
    u->unk0 = 0;
    if (unk39) {
        unk1C.fn_pushFront(u);
        u->unk10 = true;
        if (!u->unk11) {
            u->fn_vt0C();
            u->fn_vt10();
        }
    } else {
        unk14.fn_pushFront(u);
        if (!unk38) {
            fn_load();
        }
    }
}

// 0x8006500C
void Struct_8006477C::fn_8006500C(Struct_8006440C* u) {
    fn_80068FC8(u);
    u->unk4 = 0;
    u->unk0 = 0;
    unkC.fn_pushFront(u);
    u->unk10 = false;
    if (unk1C.fn_80069018() && unk14.fn_80069018()) {
        fn_80064C40();
    }
}

// 0x80065128
void* Struct_8006477C::fn_80065128(int i) {
    if (i >= 0 && i < (int)unk24.unk4 && unk24.unk0[i].unk0 != 0) {
        return unk24.unk0[i].unk0->fn_80067BF0();
    }
    return 0;
}

// 0x80065178
void Struct_8006440C::fn_vt0C() {}
