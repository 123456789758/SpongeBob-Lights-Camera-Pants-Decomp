// The file name is made up (the original's isn't known).
// The option widget: a list of other widgets' names of which one is shown at a time, with an arrow
// on each side of it (a menu's left and right choice). The names are made up.

#include "game/ui/widgets/unk_80262414.h"
#include "game/ui/unk_801E1008.h"
#include "game/ui/widgets/unk_801F4F98.h"
#pragma explicit_zero_data on
int lbl_804E6030 = 0;
#pragma explicit_zero_data off

// The arrows' place in their texture (u0, v0, u1, v1)
static const float lbl_8038F4B8[4] = {0.0f, 0.0f, 1.0f, 1.0f};

// 0x80262414
Struct_80262414::Struct_80262414(const Struct_8009A2A8& name) : Struct_801E8300(name)
{
    unk8C = 0;
    unk84 = 0;
    unk88 = 0;
    unk70 = false;
    unk90 = 0.0f;
}

// 0x8026247C
Struct_80262414::~Struct_80262414()
{
}

// 0x802624F0
// Makes the two arrows
bool Struct_80262414::fn_vt10()
{
    unk84 = (Struct_801F4F98*)unk4->fn_801E155C(unk20 + Struct_8009A2A8("_leftArrow"), 1, -1);
    unk84->unkA0 = 2;
    unk84->fn_801F5CB0("tx8_hud_arrow");
    unk84->fn_801F5DC8(lbl_8038F4B8[0], lbl_8038F4B8[1], lbl_8038F4B8[2], lbl_8038F4B8[3], 0.0f, 3);
    unk84->fn_801F61FC(32.0f, 32.0f);
    unk84->unk9C = 2;
    unk84->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk84->unk6E = false;
    unk84->fn_801EAACC(true, true);
    unk84->fn_setOffset(0.0f, 0.5f);
    unk84->unk68 = 1;

    unk88 = (Struct_801F4F98*)unk4->fn_801E155C(unk20 + Struct_8009A2A8("_rightArrow"), 1, -1);
    unk88->fn_801F5CB0("tx8_hud_arrow");
    unk88->fn_801F5DC8(lbl_8038F4B8[0], lbl_8038F4B8[1], lbl_8038F4B8[2], lbl_8038F4B8[3], 0.0f, 3);
    unk88->fn_801F61FC(32.0f, 32.0f);
    unk88->unk9C = 2;
    unk88->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk88->unk6E = false;
    unk88->fn_801EAACC(true, true);
    unk88->fn_setOffset(1.0f, 0.5f);
    unk88->unk68 = 7;

    fn_vt38(unk84);
    fn_vt38(unk88);
    return Struct_801E8300::fn_vt10();
}

// 0x8026278C
// Sizes itself round the chosen entry and its arrows
bool Struct_80262414::fn_vt14(float dt)
{
    if (!unk70) {
        fn_vt10();
    }
    if (unk74.unk4 != 0) {
        unk84->fn_801F61FC(32.0f, 32.0f);
        unk88->fn_801F61FC(32.0f, 32.0f);
        Struct_801E8300* w = unk4->fn_801E1E7C(unk74.unk0[unk8C]);
        if (w != 0) {
            float height = w->unk40.unk4;
            float width = w->unk40.unk0;
            if (unk84 != 0) {
                width = 2.0f * (unk90 + unk84->unk40.unk0) + width;
                if (unk84->unk40.unk4 > height) {
                    height = unk84->unk40.unk4;
                }
            }
            Struct_801F_Size size;
            size.unk0 = width;
            size.unk4 = height;
            fn_vt24(&size);
        }
    } else {
        float width = 0.0f;
        float height = 0.0f;
        if (unk84 != 0) {
            width = 2.1f * unk84->unk40.unk0;
            height = unk84->unk40.unk4;
        }
        Struct_801F_Size size;
        size.unk0 = width;
        size.unk4 = height;
        fn_vt24(&size);
    }
    return Struct_801E8300::fn_vt14(dt);
}

// 0x802628DC
bool Struct_80262414::fn_vt20(Struct_801E8300* dst)
{
    return true;
}

// 0x802628E4
// Chooses an entry, showing it if asked
void Struct_80262414::fn_802628E4(int index, bool show)
{
    fn_select(index, show);
}

// 0x80262988
int Struct_80262414::fn_80262988(Struct_801E8300* w)
{
    if (w != 0) {
        return fn_802629BC(w->unk20);
    }
    return -1;
}

// 0x802629BC
// Adds a name to the list
int Struct_80262414::fn_802629BC(const Struct_8009A2A8& name)
{
    unk74.fn_add(name);
    fn_80262E38();
    return unk74.unk4 - 1;
}

// Takes the i'th name off a list, keeping the rest in order (if there is one)
static inline void fn_removeName(Struct_8004C728& a, unsigned int i)
{
    if (i < a.unk4) {
        for (unsigned int j = i + 1; j < a.unk4; j++) {
            a.unk0[j - 1] = a.unk0[j];
        }
        a.unk4--;
        a.unk0[a.unk4].~Struct_8009A2A8();
    }
}

// 0x80262A48
// Takes a name off the list, keeping the choice where it was
void Struct_80262414::fn_80262A48(const Struct_8009A2A8& name)
{
    int i = fn_80262B0C(name);
    if (i == unk8C) {
        unk8C = 0;
    } else if (i < unk8C) {
        unk8C--;
    }
    fn_removeName(unk74, i);
}

// The last entry with a name (only inlined in the caller)
static inline unsigned int fn_findName(const Struct_8004C728& a, const Struct_8009A2A8& name)
{
    if (a.unk4 == 0) {
        return -1;
    }
    unsigned int i = a.unk4 - 1;
    do {
        if (strcmp(a.unk0[i].unk0, name.unk0) == 0) {
            return i;
        }
    } while (i-- != 0);
    return -1;
}

// 0x80262B0C
int Struct_80262414::fn_80262B0C(const Struct_8009A2A8& name)
{
    int i = fn_findName(unk74, name);
    if (i != -1) {
        return i;
    }
    return -1;
}

// 0x80262BAC
Struct_8009A2A8 Struct_80262414::fn_80262BAC(int index)
{
    if (index < 0 || index > (int)unk74.unk4) {
        return "";
    }
    return unk74.unk0[index];
}

// 0x80262C00
// The chosen entry's name
Struct_8009A2A8 Struct_80262414::fn_80262C00()
{
    return fn_80262BAC(unk8C);
}

// 0x80262C30
// Chooses the next entry, going back to the first after the last
void Struct_80262414::fn_80262C30()
{
    int i = unk8C + 1;
    if (i == unk74.unk4) {
        i = 0;
    }
    fn_select(i, true);
}

// 0x80262CD0
// Chooses the previous entry
void Struct_80262414::fn_80262CD0()
{
    int i = unk8C - 1;
    if (i < 0) {
        i = unk74.unk4 - 1;
    }
    fn_select(i, true);
}

// 0x80262D70
// Shows or hides the arrows and the chosen entry
void Struct_80262414::fn_vt28(bool visible)
{
    for (int i = 0; i < (int)unk74.unk4; i++) {
        fn_80262EEC(i);
    }
    if (unk84 != 0 && unk88 != 0) {
        unk84->fn_vt28(visible);
        unk88->fn_vt28(visible);
    }
    if (visible && unk74.unk4 != 0) {
        fn_80262EA0(unk8C);
    }
    unk6D = visible;
}

// 0x80262E38
// Shows the chosen entry only
void Struct_80262414::fn_80262E38()
{
    for (int i = 0; i < (int)unk74.unk4; i++) {
        fn_80262EEC(i);
    }
    if (unk74.unk4 != 0) {
        fn_80262EA0(unk8C);
    }
}

// 0x80262EA0
void Struct_80262414::fn_80262EA0(int index)
{
    Struct_801E8300* w = unk4->fn_801E1E7C(unk74.unk0[index]);
    if (w != 0) {
        w->fn_vt28(true);
    }
}

// 0x80262EEC
void Struct_80262414::fn_80262EEC(int index)
{
    Struct_801E8300* w = unk4->fn_801E1E7C(unk74.unk0[index]);
    if (w != 0) {
        w->fn_vt28(false);
    }
}

// 0x80262F38
int Struct_80262414::fn_vt2C()
{
    return 6;
}
