// The file name is made up (the original's isn't known).
// The game objects: the groups they're put in, and the base every object is (its parts, the rooms
// it's in, and the world's list of objects it's on). The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/util/unk_8009A140.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/sound/unk_80047788.h"
#include "engine/objects/parts/unk_8002EAFC.h"
#include <string.h>

// 0x80021D14
Struct_80021D14::Struct_80021D14(const Struct_8009A2A8& name) : unk18(name) {
    unk4 = 0;
    unk0 = 0;
}

// 0x80021D68
bool Struct_80021D14::fn_80021D68(Struct_80021F3C* o) {
    if (unk8.fn_find(o) == -1) {
        unk8.fn_80009A94(o);
    }
    o->unk68 = this;
    return true;
}

// 0x80021E2C
bool Struct_80021D14::fn_80021E2C(Struct_80021F3C* o) {
    unk8.fn_removeAt(unk8.fn_find(o));
    o->unk68 = 0;
    if (unk8.unk4 == 0) {
        delete this;
    }
    return true;
}

// 0x80021F3C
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

// 0x80022004
Struct_80021F3C::~Struct_80021F3C() {}

// 0x8002207C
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

// 0x80022270
bool Struct_80021F3C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    unk50 = world;
    unk48 = data->unk48;
    fn_80064490(unk50->fn_8005F4CC(data->unk54));
    unk6C = RwFrameCreate();
    if (data != 0) {
        RwMatrixTag m;
        memcpy(&m, &data->unk8, sizeof(m));
        RwFrameTransform(unk6C, &m, 0);
    }
    unk4C = 0;
    return true;
}

// 0x80022308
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

// 0x80022410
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

// 0x800224B4
bool Struct_80021F3C::fn_vt30() {
    if ((unk4C & 1) != 1) {
        unk4C |= 1;
        return fn_80064504();
    }
    return true;
}

// 0x80022500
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

// 0x80022650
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

// 0x8002273C
void Struct_80021F3C::fn_vt10() {
    if (unk3C != 0) {
        unk3C->fn_vt14();
    }
    if (unk24 != 0) {
        unk24->fn_vt14();
    }
    fn_vt28();
}

// 0x800227B0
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

// 0x800228B4
void Struct_80021F3C::fn_800228B4() {
    if (unk24 != 0) {
        unk24->fn_vt0C();
        unk24 = 0;
    }
}

// 0x80022900
void Struct_80021F3C::fn_80022900() {
    if (unk28 != 0) {
        unk28->fn_vt0C();
        unk28 = 0;
    }
}

// 0x8002294C
void Struct_80021F3C::fn_8002294C() {
    if (unk2C != 0) {
        unk2C->fn_vt0C();
        unk2C = 0;
    }
}

// 0x80022998
void Struct_80021F3C::fn_80022998() {
    if (unk30 != 0) {
        unk30->fn_vt0C();
        unk30 = 0;
    }
}

// 0x800229E4
void Struct_80021F3C::fn_800229E4() {
    if (unk34 != 0) {
        unk34->fn_vt0C();
        unk34 = 0;
    }
}

// 0x80022A30
void Struct_80021F3C::fn_80022A30() {
    if (unk38 != 0) {
        unk38->fn_vt0C();
        unk38 = 0;
    }
}

// 0x80022A7C
void Struct_80021F3C::fn_80022A7C() {
    if (unk3C != 0) {
        unk3C->fn_vt0C();
        unk3C = 0;
    }
}

// 0x80022AC8
void Struct_80021F3C::fn_80022AC8() {
    if (unk40 != 0) {
        unk40->fn_vt0C();
        unk40 = 0;
    }
}

// 0x80022B14
void Struct_80021F3C::fn_80022B14() {
    if (unk44 != 0) {
        unk44->fn_vt0C();
        unk44 = 0;
    }
}

// 0x80022B60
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

// 0x80022C0C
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

// 0x80022CB8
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

// 0x80022D64
Struct_8004729C* Struct_80021F3C::fn_80022D64() {
    if (unk24 == 0) {
        fn_set24(fn_80046EA8(this, 0, 0));
    }
    return unk24;
}

// 0x80022E30
Struct_8002CF54* Struct_80021F3C::fn_80022E30() {
    if (unk3C == 0) {
        fn_set3C(fn_8002CF54(this));
    }
    return unk3C;
}

// 0x80022EF4
Struct_80047DF8* Struct_80021F3C::fn_80022EF4() {
    if (unk44 == 0) {
        fn_set44(fn_80048B6C(unk50->unk64, this, 0));
    }
    return static_cast<Struct_80047DF8*>(unk44);
}

// 0x80022FC8
bool Struct_80021F3C::fn_80022FC8(bool update) {
    if ((unk4C & 4) == 4 && unk50 != 0) {
        unsigned int i = unk50->unk48.fn_find(this);
        if (i != -1) {
            unk50->unk48.fn_removeAt(i);
        }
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

// 0x80023128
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

// 0x80023250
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

// Puts p at the end of list
inline void Struct_80021F3C::fn_addPart(Struct_8002CE84* p, Struct_80008A8C* list) {
    p->Struct_8002CE84_Base::unk4 = unk50->unk130;
    p->Struct_80008A8C::unk4 = list->unk4;
    p->Struct_80008A8C::unk0 = list;
    list->unk4->unk0 = p;
    list->unk4 = p;
}

// 0x80023528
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

// 0x80023698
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

// 0x80023760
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

// 0x80023800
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

// 0x800238A0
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

// 0x80023934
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

// 0x80023B6C
void Struct_80021F3C::fn_80023B6C(bool on, unsigned char* rgba) {
    if (unk38 != 0 && unk38->fn_vt40() <= 2) {
        unk38->fn_vt4C(on, rgba);
    }
    if (unk3C != 0) {
        for (Struct_8002CF54* n = unk3C->fn_80023FC0(); n != 0; n = n->fn_80023FAC()) {
            n->fn_80023F9C()->fn_80023B6C(on, rgba);
        }
    }
}
