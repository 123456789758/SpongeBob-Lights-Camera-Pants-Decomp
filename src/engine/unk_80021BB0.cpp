// The file name is made up (the original's isn't known).
// The game objects: the fx files' loader, the groups objects are put in, and the base every object
// is (its parts, the rooms it's in, and the world's list of objects it's on). The names are made up.
// NON-MATCHING: 1 of 57 functions still differs (it has a note).
#include "engine/unk_80021BB0.h"
#include "engine/unk_80042014.h"
#include "engine/unk_8002A6E8.h"
#include "engine/unk_80030B20.h"
#include "engine/unk_80031DC8.h"
#include "engine/unk_80009DAC.h"
#include "engine/unk_80063AFC.h"
#include "engine/unk_8009A140.h"
#include "engine/unk_8005C3B0.h"
#include "engine/unk_8006E550.h"
#include <string.h>

// RenderWare (only the parts used)
struct RwStream;
struct RwStreamCustom;

extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
int RwStreamFindChunk(RwStream* stream, unsigned int type, unsigned int* length,
                      unsigned int* version);
}

// The stream the file being loaded is read through
extern RwStreamCustom lbl_804AFD20;

// An fx file (unk_800A61E8.cpp)
class Struct_800A62A4 {
public:
    int unk0;

    virtual ~Struct_800A62A4() {}
};

Struct_800A62A4* fn_800A62A4(RwStream* stream);

// Loads an fx file
static void* fn_80021BB0(void* x, void* y, int fileSize, const char* name, int* size) {
    Struct_800A62A4* fx = 0;
    RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
    if (stream != 0) {
        if (RwStreamFindChunk(stream, 0xCAFE66, (unsigned int*)size, 0) != 0) {
            fx = fn_800A62A4(stream);
        }
        RwStreamClose(stream, &lbl_804AFD20);
    }
    return fx;
}

// Frees one
static bool fn_80021C44(void* data) {
    Struct_800A62A4* fx = (Struct_800A62A4*)data;
    if (fx != 0) {
        delete fx;
    }
    return true;
}

void fn_80021C84() {
    fn_80067424("fx", "fx", 1, 9, fn_80021BB0, fn_80021C44, 0);
}

Struct_80021D14::Struct_80021D14(const Struct_8009A2A8& name) : unk18(name) {
    unk4 = 0;
    unk0 = 0;
}

bool Struct_80021D14::fn_80021D68(Struct_80021F3C* o) {
    if (unk8.fn_find(o) == -1) {
        unk8.fn_80009A94(o);
    }
    o->unk68 = this;
    return true;
}

bool Struct_80021D14::fn_80021E2C(Struct_80021F3C* o) {
    unk8.fn_removeAt(unk8.fn_find(o));
    o->unk68 = 0;
    if (unk8.unk4 == 0) {
        delete this;
    }
    return true;
}

Struct_80021F3C::Struct_80021F3C(const Struct_80026CAC& h, int type) {
    unk58 = h;
    unk54 = type | 1;
    unk4C = 0;
    unk5C = 0;
    unk50 = 0;
    unk6C = 0;
    unk24 = 0;
    unk28 = 0;
    unk2C = 0;
    unk30 = 0;
    unk34 = 0;
    unk38 = 0;
    unk3C = 0;
    unk40 = 0;
    unk44 = 0;
    unk68 = 0;
}

Struct_80021F3C::~Struct_80021F3C() {}

void Struct_80021F3C::fn_vt20() {
    if (unk68 != 0) {
        unk68->fn_80021E2C(this);
    }
    fn_80023250(0, 0);
    fn_80022FC8(true);
    fn_80022B14();
    fn_80022A7C();
    fn_800228B4();
    fn_80022900();
    fn_8002294C();
    fn_80022998();
    fn_800229E4();
    fn_80022A30();
    fn_80022AC8();
    if (unk50 != 0) {
        unk50->fn_vt44(this);
        unk50 = 0;
    }
    fn_80026E04(this);
    if (unk6C != 0) {
        RwFrameDestroy(unk6C);
        unk6C = 0;
    }
    fn_800644D4();
    delete this;
}

bool Struct_80021F3C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    unk50 = world;
    unk48 = data->unk48;
    fn_80064490(unk50->fn_8005F4CC(data->unk54));
    unk6C = RwFrameCreate();
    if (data != 0) {
        RwMatrix m;
        memcpy(&m, &data->unk8, sizeof(m));
        RwFrameTransform(unk6C, &m, 0);
    }
    unk4C = 0;
    return true;
}

void Struct_80021F3C::fn_vt28() {
    if (unk5C > 0) {
        for (int i = 0; i < unk5C; i++) {
            if ((unk60[i]->unk24 & 0x10) != 0x10) {
                return;
            }
        }
    }
    if (unk10) {
        if (unk34 != 0 && unk34->Struct_80008A8C::unk0 == 0) {
            fn_80023528(unk34, &unk50->unk110);
        }
        if (unk28 != 0 && unk28->Struct_80008A8C::unk0 == 0) {
            fn_80023528(unk28, &unk50->unk118);
        }
        if (unk30 != 0 && unk30->Struct_80008A8C::unk0 == 0) {
            fn_80023528(unk30, &unk50->unk120);
        }
        if (unk38 != 0 && unk38->Struct_80008A8C::unk0 == 0) {
            fn_80023528(unk38, &unk50->unk128);
        }
    }
}

void Struct_80021F3C::fn_vt2C() {
    if (unk34 != 0 && unk34->Struct_80008A8C::unk0 != 0) {
        fn_80023698(unk34);
    }
    if (unk28 != 0 && unk28->Struct_80008A8C::unk0 != 0) {
        fn_80023698(unk28);
    }
    if (unk30 != 0 && unk30->Struct_80008A8C::unk0 != 0) {
        fn_80023698(unk30);
    }
    if (unk38 != 0 && unk38->Struct_80008A8C::unk0 != 0) {
        fn_80023698(unk38);
    }
}

bool Struct_80021F3C::fn_vt30() {
    if ((unk4C & 1) != 1) {
        unk4C |= 1;
        return fn_80064504();
    }
    return true;
}

bool Struct_80021F3C::fn_vt34() {
    if ((unk4C & 1) == 1) {
        if (unk40 != 0) {
            unk40->fn_vt18();
        }
        fn_80022998();
        if (unk2C != 0) {
            unk2C->fn_vt18();
        }
        if (unk3C != 0) {
            unk3C->fn_vt18();
        }
        if (unk38 != 0) {
            unk38->fn_vt18();
        }
        if (unk28 != 0) {
            unk28->fn_vt18();
        }
        if (unk34 != 0) {
            unk34->fn_vt18();
        }
        if (unk24 != 0) {
            unk24->fn_vt18();
        }
        if (unk44 != 0) {
            unk44->fn_vt18();
        }
        unk4C &= ~1;
        fn_vt2C();
        return fn_8006454C();
    }
    return true;
}

void Struct_80021F3C::fn_vt0C() {
    if (unk40 != 0) {
        unk40->fn_vt14();
    }
    if (unk28 != 0) {
        unk28->fn_vt14();
    }
    if (unk38 != 0) {
        unk38->fn_vt14();
    }
    if (unk2C != 0) {
        unk2C->fn_vt14();
    }
    if (unk30 != 0) {
        unk30->fn_vt14();
    }
    if (unk34 != 0) {
        unk34->fn_vt14();
    }
    if (unk44 != 0) {
        unk44->fn_vt14();
    }
}

void Struct_80021F3C::fn_vt10() {
    if (unk3C != 0) {
        unk3C->fn_vt14();
    }
    if (unk24 != 0) {
        unk24->fn_vt14();
    }
    fn_vt28();
}

void Struct_80021F3C::fn_vt40(bool show) {
    bool shown = (unk4C >> 1) & 1;
    if (show && !shown) {
        unk4C |= 2;
        fn_vt28();
    } else if (!show && shown) {
        unk4C &= ~2;
        fn_vt2C();
    } else {
        return;
    }
    if (unk40 != 0) {
        unk40->fn_vt1C(show);
    }
    if (unk24 != 0) {
        unk24->fn_vt1C(show);
    }
    if (unk44 != 0) {
        unk44->fn_vt1C(show);
    }
}

void Struct_80021F3C::fn_800228B4() {
    if (unk24 != 0) {
        unk24->fn_vt0C();
        unk24 = 0;
    }
}

void Struct_80021F3C::fn_80022900() {
    if (unk28 != 0) {
        unk28->fn_vt0C();
        unk28 = 0;
    }
}

void Struct_80021F3C::fn_8002294C() {
    if (unk2C != 0) {
        unk2C->fn_vt0C();
        unk2C = 0;
    }
}

void Struct_80021F3C::fn_80022998() {
    if (unk30 != 0) {
        unk30->fn_vt0C();
        unk30 = 0;
    }
}

void Struct_80021F3C::fn_800229E4() {
    if (unk34 != 0) {
        unk34->fn_vt0C();
        unk34 = 0;
    }
}

void Struct_80021F3C::fn_80022A30() {
    if (unk38 != 0) {
        unk38->fn_vt0C();
        unk38 = 0;
    }
}

void Struct_80021F3C::fn_80022A7C() {
    if (unk3C != 0) {
        unk3C->fn_vt0C();
        unk3C = 0;
    }
}

void Struct_80021F3C::fn_80022AC8() {
    if (unk40 != 0) {
        unk40->fn_vt0C();
        unk40 = 0;
    }
}

void Struct_80021F3C::fn_80022B14() {
    if (unk44 != 0) {
        unk44->fn_vt0C();
        unk44 = 0;
    }
}

void Struct_80021F3C::fn_80022B60(Struct_80031DC8* p) {
    fn_80022900();
    unk28 = p;
    if (unk28 != 0) {
        if (unk10) {
            unk28->fn_vt14();
        }
        if ((unk4C & 2) == 2) {
            unk28->fn_vt1C(true);
        }
    }
}

void Struct_80021F3C::fn_80022C0C(Struct_8001DA18* p) {
    fn_80022998();
    unk30 = p;
    if (unk30 != 0) {
        if (unk10) {
            unk30->fn_vt14();
        }
        if ((unk4C & 2) == 2) {
            unk30->fn_vt1C(true);
        }
    }
}

void Struct_80021F3C::fn_80022CB8(Struct_8002CE84* p) {
    fn_800229E4();
    unk34 = p;
    if (unk34 != 0) {
        if (unk10) {
            unk34->fn_vt14();
        }
        if ((unk4C & 2) == 2) {
            unk34->fn_vt1C(true);
        }
    }
}

Struct_80023F8C* Struct_80021F3C::fn_80022D64() {
    if (unk24 == 0) {
        fn_set24(fn_80046EA8(this, 0, 0));
    }
    return unk24;
}

Struct_8002CF54* Struct_80021F3C::fn_80022E30() {
    if (unk3C == 0) {
        fn_set3C(fn_8002CF54(this));
    }
    return unk3C;
}

Struct_80023F8C* Struct_80021F3C::fn_80022EF4() {
    if (unk44 == 0) {
        fn_set44(fn_80048B6C(unk50->unk64, this, 0));
    }
    return unk44;
}

bool Struct_80021F3C::fn_80022FC8(bool update) {
    // NON-MATCHING: the list's count is kept in r7 instead of being loaded again into r3.
    if ((unk4C & 4) == 4 && unk50 != 0) {
        unk50->unk48.fn_remove(this);
        unk4C &= ~4;
        if (update) {
            if (!fn_80023760(false) && (unk4C & 1) == 1) {
                fn_vt34();
            }
            if (!fn_80023800(false) && (unk4C & 2) == 2) {
                fn_vt40(false);
            }
        }
        return true;
    }
    return false;
}

bool Struct_80021F3C::fn_80023128(bool update) {
    if ((unk4C & 4) != 4 && unk50 != 0) {
        unk50->unk48.fn_80009A94(this);
        unk4C |= 4;
        fn_80023250(0, 0);
        if (update && (unk4C & 1) != 1) {
            fn_80068914(true);
            fn_vt30();
            fn_80068914(false);
        }
        if (update && (unk4C & 2) != 2) {
            fn_vt40(true);
        }
        return true;
    }
    return true;
}

bool Struct_80021F3C::fn_80023250(Struct_8006E550* const* rooms, int count) {
    int nLeft = 0;
    int nEntered = 0;
    int left[2];
    int entered[2];
    int i;
    int j;

    if (unk3C != 0) {
        Struct_8002CF54* n = unk3C->fn_80023FC0();
        while (n != 0) {
            Struct_8002CF54* next = n->fn_80023FAC();
            n->fn_80023F9C()->fn_80023250(rooms, count);
            n = next;
        }
    }
    for (i = 0; i < unk5C; i++) {
        for (j = 0; j < count; j++) {
            if (unk60[i] == rooms[j]) {
                break;
            }
        }
        if (j == count) {
            left[nLeft++] = i;
        }
    }
    for (i = 0; i < count; i++) {
        for (j = 0; j < unk5C; j++) {
            if (unk60[j] == rooms[i]) {
                break;
            }
        }
        if (j == unk5C) {
            entered[nEntered++] = i;
        }
    }
    for (i = 0; i < nLeft; i++) {
        unk60[left[i]]->fn_vt30(this);
    }
    for (i = 0; i < nEntered; i++) {
        rooms[entered[i]]->fn_vt2C(this);
    }
    unk5C = count;
    memcpy(unk60, rooms, count * sizeof(Struct_8006E550*));
    bool b = fn_80023760(false);
    if (b && (unk4C & 1) != 1) {
        fn_80068914(true);
        fn_vt30();
        fn_80068914(false);
    } else if (!b && (unk4C & 1) == 1) {
        fn_vt34();
    }
    b = fn_80023800(false);
    if (b && (unk4C & 2) != 2) {
        fn_vt40(true);
    } else if (!b && (unk4C & 2) == 2) {
        fn_vt40(false);
    }
    return true;
}

bool Struct_80021F3C::fn_80023528(Struct_8002CE84* p, Struct_80008A8C* list) {
    if ((p->unk24 & 4) != 0 && fn_80023800(true)) {
        fn_addPart(p, list);
        return true;
    }
    if ((p->unk24 & 2) != 0 && fn_80023760(true)) {
        fn_addPart(p, list);
        return true;
    }
    if ((p->unk24 & 1) != 0) {
        fn_addPart(p, list);
        return true;
    }
    return false;
}

bool Struct_80021F3C::fn_80023698(Struct_8002CE84* p) {
    if (unk10) {
        if ((p->unk24 & 4) != 0 && fn_80023800(true)) {
            return false;
        }
        if ((p->unk24 & 2) != 0 && fn_80023760(true)) {
            return false;
        }
        if ((p->unk24 & 1) != 0) {
            return false;
        }
    }
    p->Struct_80008A8C::unk0->unk4 = p->Struct_80008A8C::unk4;
    p->Struct_80008A8C::unk4->unk0 = p->Struct_80008A8C::unk0;
    p->Struct_80008A8C::unk4 = 0;
    p->Struct_80008A8C::unk0 = 0;
    return true;
}

bool Struct_80021F3C::fn_80023760(bool loaded) {
    if ((unk4C & 4) == 4) {
        return true;
    }
    if (loaded) {
        for (int i = 0; i < unk5C; i++) {
            if ((unk60[i]->unk24 & 4) == 4 && unk60[i]->unk10) {
                return true;
            }
        }
    } else {
        for (int i = 0; i < unk5C; i++) {
            if ((unk60[i]->unk24 & 4) == 4) {
                return true;
            }
        }
    }
    return false;
}

bool Struct_80021F3C::fn_80023800(bool loaded) {
    if ((unk4C & 4) == 4) {
        return true;
    }
    if (loaded) {
        for (int i = 0; i < unk5C; i++) {
            if ((unk60[i]->unk24 & 2) == 2 && unk60[i]->unk10) {
                return true;
            }
        }
    } else {
        for (int i = 0; i < unk5C; i++) {
            if ((unk60[i]->unk24 & 2) == 2) {
                return true;
            }
        }
    }
    return false;
}

void Struct_80021F3C::fn_vt48() {
    if (unk38 != 0) {
        unk38->unk2C_10 = true;
    }
    if (unk3C != 0) {
        for (Struct_8002CF54* n = unk3C->fn_80023FC0(); n != 0; n = n->fn_80023FAC()) {
            n->fn_80023F9C()->fn_vt48();
        }
    }
}

void Struct_80021F3C::fn_80023934(bool b) {
    if (unk38 != 0) {
        unk38->fn_80023FD4(b);
    }
    if (unk3C != 0) {
        for (Struct_8002CF54* n = unk3C->fn_80023FC0(); n != 0; n = n->fn_80023FAC()) {
            n->fn_80023F9C()->fn_80023934(b);
        }
    }
}

void Struct_80021F3C::fn_80023B6C(bool on, const unsigned char* rgba) {
    if (unk38 != 0 && unk38->fn_vt40() <= 2) {
        unk38->fn_vt4C(on, rgba);
    }
    if (unk3C != 0) {
        for (Struct_8002CF54* n = unk3C->fn_80023FC0(); n != 0; n = n->fn_80023FAC()) {
            n->fn_80023F9C()->fn_80023B6C(on, rgba);
        }
    }
}
