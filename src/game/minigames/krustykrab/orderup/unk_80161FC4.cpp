// Order Up: The food manager: it makes up orders, keeps three places for trays (and the list of
// orders waiting), the spindle the finished trays go on and the score, and tells the object's
// script about it all (OnAddTrayToStack, OnDisplayNewOrder, OnSpindleEmpty, ...). Also the trays
// (what's on them) and the scripts' functions for the manager. The file name and the names in it
// are made up.
// NON-MATCHING: 7 functions
#include "game/minigames/krustykrab/orderup/unk_80161FC4.h"
#include "game/minigames/krustykrab/orderup/unk_8015CD60.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/krustykrab/orderup/unk_80172180.h"
#include "engine/system/unk_80020014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/world/unk_8006E550.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <new>
#include "gmArrayLib.h"

// 0x80161FC4
// 0 if the tray is the order, -1 if there's no order, -2 if it's for another place and -3 if what's
// on it is different
int Struct_80161FC4::fn_80161FC4(const Struct_80165060_Order* order) const {
    // NON-MATCHING: first draft
    if (order == 0) {
        return -1;
    }
    if (unkC != order->unkC) {
        return -2;
    }
    for (int i = 0; i < 3; i++) {
        if (unk0[i] != order->unk0[i]) {
            return -3;
        }
    }
    return 0;
}

// 0x8016203C
// Puts the tray away
void Struct_80161FC4::fn_8016203C() {
    Struct_80021F3C* o = fn_getObject(unk14);
    if (o != 0) {
        o->fn_vt20();
    }
    unk18.fn_clear();
}

// 0x801620D0
// Puts the food on the tray: it hangs from the tray's object at the place the number of foods on it
// says, and the tray remembers it
void Struct_80161FC4::fn_801620D0(Struct_80021F3C* food, int kind) {
    // NON-MATCHING: first draft
    int n = unk18.unk4;
    if (food != 0) {
        Struct_80021F3C* tray = fn_getObject(unk14);
        if (tray != 0) {
            Struct_8002CF54* tree = tray->fn_80022E30();
            int i = 0;
            for (Struct_8002CF54* c = tree->fn_80023FC0(); c != 0; c = c->fn_80023FAC(), i++) {
                if (i == n) {
                    Struct_80031DC8_Matrix m = c->fn_80023F9C()->unk6C->unk10;
                    tree->fn_8002D240(food->fn_80022E30(), "");
                    m.unkC &= ~0x20000;
                    RwFrameTransform(food->unk6C, &m, 0);
                    unk0[kind]++;
                    Struct_80161FC4_Item item;
                    item.unk0 = food->unk58;
                    item.unk4 = kind;
                    unk18.fn_80009A94(item);
                    return;
                }
            }
        }
        food->fn_vt20();
    }
}

// 0x801622DC
// Takes the last food off the tray: returns its handle, and which food it was
Struct_80026CAC Struct_80161FC4::fn_801622DC(int* kind) {
    Struct_80161FC4_Item item = unk18.unk0[unk18.unk4 - 1];
    Struct_80021F3C* food = fn_getObject(item.unk0);
    if (food != 0) {
        food->unk3C->fn_8002D3D4();
    }
    unk0[item.unk4]--;
    unk18.unk4--;
    *kind = item.unk4;
    return item.unk0;
}

// 0x801623B0
// Drops all the trays (and the place they're on)
void Struct_801623B0::fn_801623B0() {
    for (unsigned int i = 0; i < unkC.unk4; i++) {
        Struct_80161FC4* tray = unkC.unk0[i];
        tray->fn_8016203C();
        delete tray;
    }
    unkC.fn_clear();
    delete unk0;
}

// Where a matrix puts things
// (inlined wherever it's used; it has no address of its own)
static inline Struct_80007C74 fn_posOf(const Struct_80104D88_Matrix& m) {
    return Struct_80007C74(m.unk0.unk30.x, m.unk0.unk30.y, m.unk0.unk30.z);
}

// Sets where a matrix puts things, but for the z
// (inlined wherever it's used; it has no address of its own)
static inline void fn_setXY(Struct_80104D88_Matrix& m, const Struct_80007C74& p) {
    m.unk0.unkC &= ~0x20000;
    m.unk0.unk30.x = p.x;
    m.unk0.unk30.y = p.y;
}

// 0x801624C4
// Puts a tray on the spindle: it's placed on the point, higher for each tray already on it
void Struct_801623B0::fn_801624C4(Struct_80161FC4* tray) {
    // NON-MATCHING: first draft
    if (tray != 0) {
        Struct_80021F3C* o = fn_getObject(tray->unk14);
        if (o != 0) {
            int n = unkC.unk4;
            if (n >= unk8) {
                o->fn_80023934(false);
            } else {
                Struct_80104D88_Matrix m(1.0f);
                if (unk0 != 0) {
                    m = fn_gameMatrix(unk0->unk10);
                }
                Struct_80007C74 pos = fn_posOf(m);
                fn_setXY(m, Struct_80007C74(pos.x, pos.y + (float)n * unk4, pos.z));
                RwFrameTransform(o->unk6C, &m.unk0, 0);
            }
        }
        unkC.fn_80009A94(tray);
    }
}

// 0x801626C4
// Takes the top tray off the spindle (0 if it's empty)
Struct_80161FC4* Struct_801623B0::fn_801626C4() {
    Struct_80161FC4* tray = 0;
    int n = unkC.unk4;
    if (n > 0) {
        n--;
        tray = unkC.unk0[n];
        unkC.unk4 = n;
        if (tray != 0) {
            Struct_80021F3C* o = fn_getObject(tray->unk14);
            if (o != 0) {
                o->fn_80023934(true);
            }
        }
    }
    return tray;
}

// 0x8016275C
Struct_8016275C::~Struct_8016275C() {
}

// 0x80162800
// Makes the food manager's part for o from data: three places (with the names of the points they're
// at and of the food that goes on their tray), the spindle and the numbers it keeps
Struct_8016275C* fn_80162800(Struct_80021F3C* o, Struct_8016275C_Data* data) {
    Struct_8016275C* p = (Struct_8016275C*)fn_800959F4(sizeof(Struct_8016275C), 0);
    new (p) Struct_8016275C;
    p->fn_vt10(o);
    p->unk70->unk0 = new Struct_8015CDE4_Point(data->unk64);
    p->unk70->unk4 = data->unk68;
    p->unk70->unk8 = data->unk6C;
    for (int i = 0; i < 3; i++) {
        p->unk28[i]->unk8 = new Struct_8015CDE4_Point(data->unk70[i]);
        p->unk4C[i] = data->unk8C[i];
    }
    p->unk74[0] = data->unk7C;
    p->unk74[1] = data->unk80;
    p->unk74[2] = data->unk84;
    p->unk80 = data->unk88;
    p->unk34 = data->unk98;
    p->unk38 = data->unk9C;
    p->unk3C = 0.017453292f * data->unkA0;
    p->unk64 = data->unkA4;
    p->unk68 = data->unkA8;
    p->unk6C = data->unkAC;
    fn_80165D14(lbl_804E6770);
    return p;
}

// 0x80162ACC
// Releases it: the spindle, the three places and the list of orders
void Struct_8016275C::fn_vt0C() {
    if (unk70 != 0) {
        unk70->fn_801623B0();
        delete unk70;
    }
    for (int i = 0; i < 3; i++) {
        if (unk28[i] != 0) {
            if (unk28[i]->unk0 != 0) {
                unk28[i]->unk0->fn_8016203C();
            }
            delete unk28[i]->unk0;
            unk28[i]->unk0 = 0;
            delete unk28[i]->unk8;
            delete unk28[i]->unk10;
            unk28[i]->unk10 = 0;
            delete unk28[i];
            unk28[i] = 0;
        }
    }
    while (unk40.fn_count() != 0) {
        delete unk40.unk0->unk0;
        unk40.fn_removeFirst();
    }
    this->~Struct_8016275C();
    fn_80095A24(this);
}

// 0x80162DC4
// Switches it on: finds where its points are, and numbers the places
bool Struct_8016275C::fn_vt14() {
    // NON-MATCHING: first draft
    Struct_8015CDE4_Point* spindle = unk70->unk0;
    Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(spindle->unk0);
    if (o != 0) {
        Struct_80007BC8 m;
        fn_copyMatrix(&m, RwFrameGetLTM(o->unk6C));
        spindle->unk10 = *reinterpret_cast<RwMatrix*>(&m);
    }
    for (int i = 0; i < 3; i++) {
        Struct_8015CDE4_Point* pt = unk28[i]->unk8;
        o = lbl_804E67C8->fn_8005E4E0(pt->unk0);
        if (o != 0) {
            Struct_80007BC8 m;
            fn_copyMatrix(&m, RwFrameGetLTM(o->unk6C));
            pt->unk10 = *reinterpret_cast<RwMatrix*>(&m);
        }
        unk28[i]->unk14 = i;
    }
    unk48 = true;
    return true;
}

// 0x80163068
void Struct_8016275C::fn_vt18() {
}

// 0x8016306C
// Does nothing
void Struct_8016275C::fn_vt2C(float dt) {
}

// 0x80163070
// Takes the kitchen hand with the handle (if it is one)
void Struct_8016275C::fn_80163070(const Struct_80026CAC* h) {
    Struct_80021F3C* o = fn_getObject(*h);
    if (o != 0 && o->fn_vt44() == 0x46u) {
        unk58[0] = *h;
    }
}

// 0x80163100
// Takes the waiter with the handle (if it is one)
void Struct_8016275C::fn_80163100(const Struct_80026CAC* h) {
    Struct_80021F3C* o = fn_getObject(*h);
    if (o != 0 && o->fn_vt44() == 0x4Cu) {
        unk58[1] = *h;
    }
}

// 0x80163190
// The name of the kitchen hand's object (empty if it hasn't got one)
Struct_8009A2A8 Struct_8016275C::fn_80163190() {
    Struct_80021F3C* o = fn_getObject(unk58[0]);
    if (o != 0) {
        return o->unk48;
    }
    return Struct_8009A2A8("");
}

// 0x80163200
// The name of the waiter's object (empty if it hasn't got one)
Struct_8009A2A8 Struct_8016275C::fn_80163200() {
    Struct_80021F3C* o = fn_getObject(unk58[1]);
    if (o != 0) {
        return o->unk48;
    }
    return Struct_8009A2A8("");
}

// 0x80163270
// Whether tray is the order it's waiting for: if it is the score goes up, the tray goes on the
// spindle and the order's done; if not the tray is thrown away (and the script told)
bool Struct_8016275C::fn_80163270(Struct_80161FC4* tray) {
    if (tray != 0 && fn_getObject(tray->unk14) != 0) {
        if (tray->fn_80161FC4(unk40.unk0->unk0) == 0) {
            fn_8016570C(unk68);
            unk70->fn_801624C4(tray);
            Struct_80021F3C* o = Struct_80023F8C::unk4;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 && gmCallScript::BeginObject("OnAddTrayToStack", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                Struct_80021F3C* t = fn_getObject(tray->unk14);
                if (t != 0) {
                    gmCallScript::AddParamString(t->unk48.unk0);
                } else {
                    gmCallScript::AddParamString("");
                }
                gmCallScript::End();
            }
            fn_80163668();
            return true;
        }
        fn_80164B0C(tray);
    }
    return false;
}

// 0x80163668
// Takes the first order off the list; if there's another it's shown to the script, if not the script
// is told the spindle is empty
void Struct_8016275C::fn_80163668() {
    if (unk40.fn_count() != 0) {
        delete unk40.unk0->unk0;
        unk40.fn_removeFirst();
    }
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0) {
        if (unk40.fn_count() != 0) {
            Struct_80165060_Order* order = unk40.unk0->unk0;
            if (gmCallScript::BeginObject("OnDisplayNewOrder", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(order->unkC);
                gmCallScript::AddParamInt(order->unk0[0]);
                gmCallScript::AddParamInt(order->unk0[1]);
                gmCallScript::AddParamInt(order->unk0[2]);
                gmCallScript::End();
            }
        } else {
            if (gmCallScript::BeginObject("OnSpindleEmpty", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::End();
            }
        }
    }
}

// 0x80163C08
// Whether there's an order waiting
bool Struct_8016275C::fn_80163C08() {
    return unk40.fn_count() != 0;
}

// 0x80163C34
// Whether place i is waiting for a tray, and the tray (0 for none) is the one it was given
bool Struct_8016275C::fn_80163C34(int i, Struct_80161FC4* tray) {
    if (i < 0 || i >= 3) {
        return false;
    }
    if (unk28[i]->unkC == 2 && unk28[i]->unk0 == 0) {
        if (tray == 0) {
            if (!unk28[i]->unk19) {
                return true;
            }
        } else {
            if (tray->fn_80161FC4(fn_80165060(i, false)) == 0) {
                return true;
            }
            Struct_80021F3C* o = fn_getObject(unk28[i]->unk4);
            if (o != 0 && o->unk34 != 0) {
                static_cast<Struct_80172180*>(o->unk34)->fn_801749B4();
            }
        }
    }
    return false;
}

// 0x80163D98
// Which place has the number (0 if none)
int Struct_8016275C::fn_80163D98(int n) {
    for (int i = 0; i < 3; i++) {
        if (unk28[i]->unk14 == n) {
            return i;
        }
    }
    return 0;
}

// 0x80163DE8
// A place that's waiting for a tray, picked at random (-1 if none is)
int Struct_8016275C::fn_80163DE8() {
    int start = (int)fn_randRange(0.0f, 3.0f);
    for (int k = 0; k < 3; k++) {
        int i = (start + k) % 3;
        if (unk28[i]->unkC == 2 && !unk28[i]->unk19) {
            return i;
        }
    }
    return -1;
}

// 0x80163F18
// Makes a new tray for the first order: its object is made from the food the place it's for has
// (0 if there's no order)
Struct_80161FC4* Struct_8016275C::fn_80163F18() {
    if (fn_80163C08()) {
        Struct_80165060_Order* order = unk40.unk0->unk0;
        if (order != 0) {
            int colour = order->unkC;
            Struct_80021F3C* o = lbl_804E67C8->fn_vt48(unk4C[colour], 0,
                                                       Struct_80023F8C::unk4->unk60[0]->unk2C->unk8, true);
            if (o != 0) {
                Struct_80161FC4* tray = new Struct_80161FC4;
                tray->unk14 = o->unk58;
                tray->unkC = colour;
                tray->unk10 = order->unk10;
                return tray;
            }
        }
    }
    return 0;
}

// 0x80164054
// Takes the last tray off the spindle, and tells the script
Struct_80161FC4* Struct_8016275C::fn_80164054() {
    Struct_80161FC4* tray = unk70->fn_801626C4();
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0 && gmCallScript::BeginObject("OnRemoveTrayFromStack", &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)o;
        Struct_80021F3C* t = fn_getObject(tray->unk14);
        if (t != 0) {
            gmCallScript::AddParamString(t->unk48.unk0);
        } else {
            gmCallScript::AddParamString("");
        }
        unsigned int n = unk70->unkC.unk4;
        if (n != 0) {
            n--;
            Struct_80021F3C* next = fn_getObject(unk70->unkC.unk0[n]->unk14);
            if (next != 0) {
                gmCallScript::AddParamString(next->unk48.unk0);
            } else {
                gmCallScript::AddParamNull();
            }
        } else {
            gmCallScript::AddParamNull();
        }
        gmCallScript::End();
    }
    return tray;
}

// 0x801644F4
// Takes place i's tray away (0 if it has none)
Struct_80161FC4* Struct_8016275C::fn_801644F4(int i) {
    Struct_80161FC4* tray = 0;
    if (i >= 0 && i < 3) {
        if (unk28[i]->unk0 != 0) {
            tray = unk28[i]->unk0;
            unk28[i]->unk0 = 0;
        }
    }
    return tray;
}

// 0x80164534
// Puts tray in place i, at the point of the place, and gives it to the customer there (if there's
// a tray there already it's thrown away)
void Struct_8016275C::fn_80164534(Struct_80161FC4* tray, int i) {
    // NON-MATCHING: first draft
    switch (i) {
    case 0:
    case 1:
    case 2:
        break;
    default:
        return;
    }
    if (tray == 0) {
        return;
    }
    Struct_80021F3C* o = fn_getObject(tray->unk14);
    if (o == 0) {
        return;
    }
    if (unk28[i]->unk0 != 0) {
        tray->fn_8016203C();
        delete tray;
        return;
    }
    fn_8016570C(unk6C);
    Struct_80021F3C* place = fn_getObject(unk28[i]->unk4);
    if (place != 0 && place->unk34 != 0) {
        static_cast<Struct_80172180*>(place->unk34)->fn_80174450(tray);
    }
    unk28[i]->unk0 = tray;
    RwMatrix* m = &unk28[i]->unk8->unk10;
    m->unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// 0x801646E0
// A place that's empty, picked at random: it takes its turn (-1 if none is empty)
int Struct_8016275C::fn_801646E0() {
    int start = (int)fn_randRange(0.0f, 3.0f);
    for (int k = 0; k < 3; k++) {
        int i = (start + k) % 3;
        if (unk28[i]->unkC == 0 && unk28[i]->unk0 == 0) {
            unk28[i]->unkC = 1;
            return i;
        }
    }
    return -1;
}

// 0x80164840
// Seats customer h at seat i, and makes up its order
void Struct_8016275C::fn_80164840(int i, const Struct_80026CAC* h) {
    unk28[i]->unkC = 2;
    unk28[i]->unk4 = *h;
    unk28[i]->unk10 = new Struct_80165060_Order;
    unk28[i]->unk10->unkC = unk28[i]->unk14;
    unk28[i]->unk10->unk10 = *h;
    fn_801655BC(unk28[i]->unk10);
}

// 0x80164914
// Empties place i: it forgets its order, and what's on the tray it holds is taken off (the tray
// too, if destroy is set)
void Struct_8016275C::fn_80164914(int i, bool destroy) {
    // NON-MATCHING: first draft
    unk28[i]->unkC = 0;
    unk28[i]->unk4 = 0;
    delete unk28[i]->unk10;
    unk28[i]->unk10 = 0;
    unk28[i]->unk18 = false;
    unk28[i]->unk19 = false;
    Struct_80161FC4* tray = unk28[i]->unk0;
    if (tray != 0) {
        tray->unk0[0] = 0;
        tray->unk0[1] = 0;
        tray->unk0[2] = 0;
        int count = tray->unk18.unk4;
        for (int k = 0; k < count; k++) {
            Struct_80161FC4_Item item = tray->unk18.unk0[k];
            Struct_80021F3C* food = fn_getObject(item.unk0);
            if (food != 0) {
                food->unk3C->fn_8002D3D4();
                food->fn_vt20();
            }
        }
        tray->unk18.fn_clear();
    }
    if (destroy) {
        unk28[i]->unk0->fn_8016203C();
        delete unk28[i]->unk0;
        unk28[i]->unk0 = 0;
    }
}

// 0x80164B0C
// A wrong tray: the tray is put on the spindle's point, the script is told and it's thrown away
void Struct_8016275C::fn_80164B0C(Struct_80161FC4* tray) {
    // NON-MATCHING: first draft
    if (tray != 0) {
        Struct_80021F3C* o = fn_getObject(tray->unk14);
        if (o != 0) {
            Struct_80104D88_Matrix m;
            Struct_801623B0* spindle = unk70;
            int n = spindle->unkC.unk4;
            if (spindle->unk0 != 0) {
                m = fn_gameMatrix(spindle->unk0->unk10);
            }
            Struct_80007C74 pos = fn_posOf(m);
            fn_setXY(m, Struct_80007C74(pos.x, pos.y + (float)n * spindle->unk4, pos.z));
            RwFrameTransform(o->unk6C, &m.unk0, 0);
        }
        Struct_80021F3C* self = Struct_80023F8C::unk4;
        Struct_8004729C* script = static_cast<Struct_8004729C*>(self->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnDropTray", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)self;
            if (o != 0) {
                gmCallScript::AddParamString(o->unk48.unk0);
            } else {
                gmCallScript::AddParamString("");
            }
            gmCallScript::AddParamInt(tray->unkC);
            gmCallScript::AddParamInt(tray->unk0[0]);
            gmCallScript::AddParamInt(tray->unk0[1]);
            gmCallScript::AddParamInt(tray->unk0[2]);
            gmCallScript::End();
        }
        tray->unk18.fn_clear();
        delete tray;
    }
}

// 0x80165060
// The order place i has (and marks it seen if take is set); 0 if i isn't a place
Struct_80165060_Order* Struct_8016275C::fn_80165060(int i, bool take) {
    if (i < 0 || i >= 3) {
        return 0;
    }
    if (take) {
        unk28[i]->unk18 = true;
        Struct_80021F3C* o = fn_getObject(unk28[i]->unk4);
        if (o != 0 && o->unk34 != 0) {
            static_cast<Struct_80172180*>(o->unk34)->fn_8017474C();
        }
    }
    return unk28[i]->unk10;
}

// 0x80165120
// The order of a place is done: the place says so, the score goes up, and the order goes on the list
// (the script is told if it's the only one)
void Struct_8016275C::fn_80165120(Struct_80165060_Order* order) {
    if (order != 0) {
        int i = fn_80163D98(order->unkC);
        unk28[i]->unk19 = true;
        fn_8016570C(unk64);
        unk40.fn_add(order);
        if (unk40.fn_count() == 1) {
            Struct_80021F3C* o = Struct_80023F8C::unk4;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0 &&
                gmCallScript::BeginObject("OnDisplayNewOrder", &script->unk18, script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmCallScript::AddParamInt(order->unkC);
                gmCallScript::AddParamInt(order->unk0[0]);
                gmCallScript::AddParamInt(order->unk0[1]);
                gmCallScript::AddParamInt(order->unk0[2]);
                gmCallScript::End();
            }
        }
    }
}

// 0x80165520
// A copy of the first order (0 if there's none)
Struct_80165060_Order* Struct_8016275C::fn_80165520() {
    if (!fn_80163C08()) {
        return 0;
    }
    return new Struct_80165060_Order(*unk40.unk0->unk0);
}

// 0x801655BC
// Makes up what's in the order: for each of the three foods it adds one for every one the manager
// allows, with a half chance, while the order holds less than its limit (and at least one thing)
void Struct_8016275C::fn_801655BC(Struct_80165060_Order* order) {
    order->unk0[0] = 0;
    order->unk0[1] = 0;
    order->unk0[2] = 0;
    for (int k = 0; k < 3; k++) {
        for (int j = 0; j < unk74[k]; j++) {
            if (order->unk0[0] + order->unk0[1] + order->unk0[2] >= unk80) {
                break;
            }
            if (fn_randRange(0.0f, 1.0f) < 0.5f) {
                order->unk0[k]++;
            }
        }
    }
    if (order->unk0[0] + order->unk0[1] + order->unk0[2] == 0) {
        order->unk0[0]++;
    }
}

// 0x8016570C
// Changes the score by n (it can't go below zero) and tells the script
void Struct_8016275C::fn_8016570C(int n) {
    if (n != 0) {
        unk60 += n;
        if (unk60 < 0) {
            unk60 = 0;
        }
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
        if (script != 0 && gmCallScript::BeginObject("OnScoreUpdate", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(unk60);
            gmCallScript::End();
        }
    }
}

// The fast food manager of the object a script's function was called on (0 if it isn't one)
static inline Struct_8016275C* fn_manager(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if ((unsigned int)o->fn_vt44() != 0x4D) {
        return 0;
    }
    return static_cast<Struct_8016275C*>(o->unk34);
}

// 0x8016598C
// Gets the score
int fn_8016598C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8016275C* mgr = fn_manager(a_thread);
    if (mgr == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(mgr->unk60);
    return GM_OK;
}

// 0x80165A6C
// Gets an array of the two players' names
int fn_80165A6C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_8016275C* mgr = fn_manager(a_thread);
    if (mgr == 0) {
        return GM_EXCEPTION;
    }
    gmUserArray* names = gmUserArray_Create(a_thread->GetMachine(), 2);
    a_thread->PushNewUser(names, GM_ARRAY);
    {
        const Struct_8009A2A8& name = mgr->fn_80163190();
        gmVariable v;
        v.SetString(a_thread->GetMachine()->AllocStringObject(name.unk0));
        names->SetAt(0, v);
    }
    {
        const Struct_8009A2A8& name = mgr->fn_80163200();
        gmVariable v;
        v.SetString(a_thread->GetMachine()->AllocStringObject(name.unk0));
        names->SetAt(1, v);
    }
    return GM_OK;
}

// 0x80165C04
// Sets how many of an item (0 to 3) the manager keeps
int fn_80165C04(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_8016275C* mgr = fn_manager(a_thread);
    if (mgr == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(item, 0);
    GM_CHECK_INT_PARAM(count, 1);
    if (item >= 0 && item < 4 && count >= 0) {
        mgr->unk74[item] = count;
    }
    return GM_OK;
}

gmFunctionEntry lbl_8039CF08[] = {
    {"FF_GetScore", fn_8016598C},
    {"FF_GetPlayerNames", fn_80165A6C},
    {"FF_SetItemMaximum", fn_80165C04},
};

// 0x80165D14
// Registers the scripts' functions for the fast food manager (on the game objects' type)
void fn_80165D14(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039CF08, 3);
}
