// The file name is made up (the original's isn't known).
// The menu tree widget, which keeps the states of a set of menus with the functions to call as the
// player moves between them, and two widget colour flashes. The names are made up.
// NON-MATCHING: 2 functions

#include "game/ui/widgets/unk_80262F40.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/ui/unk_801E1008.h"
#include <string.h>
#include <new>

// The flashes' colours (red, green, blue)
static const int lbl_8038F4F0[3] = {255, 255, 255};
static const int lbl_8038F4FC[3] = {255, 119, 10};

// 0x80262F40
Struct_80262F40::Struct_80262F40(const Struct_8009A2A8& name) : Struct_801E8300(name)
{
    unk74 = 0;
    unk78 = 0;
    fn_vt28(false);
}

// 0x80262FB0
Struct_80262F40::~Struct_80262F40()
{
    fn_vt1C();
}

// 0x8026303C
bool Struct_80262F40::fn_vt10()
{
    if (!unk70) {
        return Struct_801E8300::fn_vt10();
    }
    return true;
}

// 0x80263070
bool Struct_80262F40::fn_vt1C()
{
    fn_8026336C();
    return true;
}

// 0x80263094
bool Struct_80262F40::fn_vt14(float dt)
{
    return true;
}

// 0x8026309C
Struct_80263620* Struct_80262F40::fn_8026309C(Struct_801E8300* w)
{
    return fn_802630C0(w->unk20);
}

// 0x802630C0
// The state with that name, made if there's none (the first made is the root)
Struct_80263620* Struct_80262F40::fn_802630C0(const Struct_8009A2A8& name)
{
    if (unk74 == 0) {
        unk74 = fn_80263620(name);
        unk78 = unk74;
        return unk74;
    }
    Struct_80263620* s = fn_80263700(name);
    if (s != 0) {
        return s;
    }
    return fn_80263620(name);
}

// 0x80263134
void Struct_80262F40::fn_80263134(Struct_801E8300* w, int branch, Struct_801E8300* child)
{
    fn_8026315C(w->unk20, branch, child->unk20);
}

// 0x8026315C
void Struct_80262F40::fn_8026315C(const Struct_8009A2A8& name, int branch, const Struct_8009A2A8& child)
{
    Struct_80263620* s = fn_80263700(name);
    if (s != 0) {
        s->unk20[branch] = fn_802630C0(child);
    }
}

// 0x8026320C
void Struct_80262F40::fn_8026320C(Struct_801E8300* w)
{
    fn_80263230(w->unk20);
}

// 0x80263230
// Leaves the current state and enters the one with that name
void Struct_80262F40::fn_80263230(const Struct_8009A2A8& name)
{
    Struct_80263620* s = fn_80263700(name);
    if (s != 0) {
        if (unk78 != 0) {
            unk78->unkC.fn_call();
        }
        unk78 = s;
        unk78->unk4.fn_call();
    }
}

// 0x802632B0
Struct_8009A2A8 Struct_80262F40::fn_802632B0()
{
    if (unk78 != 0) {
        return unk78->unk0;
    }
    return "";
}

// 0x802632EC
void Struct_80262F40::fn_802632EC()
{
    for (int i = 0; i < (int)unk7C.unk4; i++) {
        Struct_80263620* s = unk7C[i];
        if (s != 0) {
            s->unkC.fn_call();
        }
    }
}

// 0x8026336C
// Deletes the states
void Struct_80262F40::fn_8026336C()
{
    for (int i = 0; i < (int)unk7C.unk4; i++) {
        if (unk7C[i] != 0) {
            delete unk7C[i];
            unk7C[i] = 0;
        }
    }
    unk7C.fn_clear();
    unk74 = 0;
    unk78 = 0;
}

// 0x80263414
void Struct_80262F40::fn_80263414(int branch)
{
    if (unk78 != 0 && unk78->unk20[branch] != 0) {
        unk78->unkC.fn_call();
        unk78 = unk78->unk20[branch];
        unk78->unk4.fn_call();
    }
}

// 0x802634A8
void Struct_80262F40::fn_802634A8()
{
    if (unk78 != 0) {
        unk78->unk14.fn_call();
    }
}

// 0x802634E8
void Struct_80262F40::fn_802634E8(Struct_801E8300* w, const Struct_8026350C& f)
{
    fn_8026350C(w->unk20, f);
}

// 0x8026350C
void Struct_80262F40::fn_8026350C(const Struct_8009A2A8& name, const Struct_8026350C& f)
{
    Struct_80263620* s = fn_80263700(name);
    if (s != 0) {
        s->unk4 = f;
    }
}

// 0x80263550
void Struct_80262F40::fn_80263550(Struct_801E8300* w, const Struct_8026350C& f)
{
    fn_80263574(w->unk20, f);
}

// 0x80263574
void Struct_80262F40::fn_80263574(const Struct_8009A2A8& name, const Struct_8026350C& f)
{
    Struct_80263620* s = fn_80263700(name);
    if (s != 0) {
        s->unkC = f;
    }
}

// 0x802635B8
void Struct_80262F40::fn_802635B8(Struct_801E8300* w, const Struct_8026350C& f)
{
    fn_802635DC(w->unk20, f);
}

// 0x802635DC
void Struct_80262F40::fn_802635DC(const Struct_8009A2A8& name, const Struct_8026350C& f)
{
    Struct_80263620* s = fn_80263700(name);
    if (s != 0) {
        s->unk14 = f;
    }
}

// 0x80263620
Struct_80263620* Struct_80262F40::fn_80263620(const Struct_8009A2A8& name)
{
    Struct_80263620* s = new Struct_80263620(unk7C.unk4);
    s->unk0 = name;
    unk7C.fn_80009A94(s);
    return s;
}

// 0x80263700
Struct_80263620* Struct_80262F40::fn_80263700(const Struct_8009A2A8& name)
{
    for (int i = 0; i < (int)unk7C.unk4; i++) {
        Struct_80263620* s = unk7C[i];
        if (s != 0 && strcmp(s->unk0.unk0, name.unk0) == 0) {
            return s;
        }
    }
    return 0;
}

// 0x8026377C
// Flashes the widget white, growing and throbbing
void Struct_801E8300::fn_8026377C()
{
    // NON-MATCHING: first draft
    Struct_801F_Color color;
    color.unk0 = lbl_8038F4F0[0];
    color.unk1 = lbl_8038F4F0[1];
    color.unk2 = lbl_8038F4F0[2];
    color.unk3 = 0;
    fn_801E8E20(&color, 0.0f);
    fn_801E96B8(1.0f, 1.0f, 0.125f, 3);
    fn_801E9B18(1.0f, 1.2f, 0.3f, 0.125f);
}

// 0x80263808
// Turns it orange and stops it throbbing
void Struct_801E8300::fn_80263808()
{
    // NON-MATCHING: first draft
    Struct_801F_Color color;
    color.unk0 = lbl_8038F4FC[0];
    color.unk1 = lbl_8038F4FC[1];
    color.unk2 = lbl_8038F4FC[2];
    color.unk3 = 0;
    fn_801E8E20(&color, 0.0f);
    fn_801E9C80(0.0f);
}

// The menu tree widget's kind
// 0x80263948
int Struct_80262F40::fn_vt2C() {
    return 7;
}
