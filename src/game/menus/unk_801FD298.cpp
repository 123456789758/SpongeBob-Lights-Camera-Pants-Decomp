// The file name is made up (the original's isn't known).
// The pause menu: its items, the prompt confirming them, its input and what each item does (and
// the helper that makes a text's name from its id). The names are made up.

#include "game/menus/unk_801FD298.h"
#include "game/system/unk_800FD4DC.h"
#include "game/system/unk_800DAB78.h"
#include "game/ui/unk_80260A60.h"
#include "game/unk_ids.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/memory/unk_8009597C.h"
#include <stdio.h>

#pragma explicit_zero_data on

extern int lbl_804E69B8;  // unk_800D5EF0.cpp

int lbl_804E5E60 = 0;
int lbl_804E5E64 = 10;
const char* lbl_804E5E68 = "tex_fe_blacksolid";
float lbl_804E5E6C = 0.01f;
float lbl_804E5E70 = 1.0f;
float lbl_804E5E74 = 0.01f;
float lbl_804E5E78 = 1.0f;

static const float lbl_8038D208[4] = {0.0f, 0.0f, 1.0f, 1.0f};
static const float lbl_8038D218[4] = {0.0f, 0.0f, 1.0f, 1.0f};
static const int lbl_8038D228[3] = {255, 255, 255};
static const int lbl_8038D234[3] = {255, 242, 0};

// Gives a widget one of the menu's colours
// NON-MATCHING: first draft
static inline void fn_setColor(Struct_801E8300* w, const int* rgb) {
    Struct_801F_Color color;
    color.unk0 = rgb[0];
    color.unk1 = rgb[1];
    color.unk2 = rgb[2];
    color.unk3 = 0;
    w->fn_801E8E20(&color, 0.0f);
}

// A number kept between the two limits
inline int fn_clampState(int x, const int& lo, const int& hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// 0x801FD298
Struct_8009A2A8 fn_801FD298(unsigned int id) {
    Struct_8009A2A8 name;
    name.fn_8009B4D8("%d-%d", id >> 16, id & 0xFFFF);
    return name;
}

// 0x801FD310
// Fills in the items for a kind of pause menu
void Struct_801FD934::fn_801FD310(int type) {
    switch (type) {
    case 0:
        fn_addItem(0x3E70133, fn_801FF570);
        fn_addItem(0x3E7012D, 0x3E70136, fn_801FF1E4, fn_801FF340);
        fn_addItem(0x3E70134, 0x3E70135, fn_801FF1E4, fn_801FF5A0);
        break;
    case 1:
    case 2:
        fn_addItem(0x3E70133, fn_801FF570);
        fn_addItem(0x3E7012D, 0x3E70136, fn_801FF1E4, fn_801FF340);
        if (type == 1) {
            fn_addItem(0x3E7015E, 0x3E70160, fn_801FF1E4, fn_801FF364);
        }
        fn_addItem(0x3E70130, 0x3E70139, fn_801FF1E4, fn_801FF5A0);
        break;
    case 3:
        fn_addItem(0x3E70132, fn_801FF628);
        break;
    }
}

// 0x801FD934
Struct_801FD934::Struct_801FD934() {
    unk18.unk0 = 0;
    unk18.unk8 = 0;
    unk18.unkC = 0;
    unk18.unk14.fn_resize(0);
    unk3C.unk0 = 0;
    unk3C.unk8 = 0;
    unk3C.unkC = 0;
    unk3C.unk10 = 0;
    unk3C.unk14 = 0;
    unk5C.fn_clear();
    unk7C = 4;
    unk68 = 0;
    unk70 = -1;
    unk74 = -1;
}

// 0x801FDA2C
Struct_801FD934::~Struct_801FD934() {
}

// 0x801FDAC4
// Makes the menu
bool Struct_801FD934::fn_vt0C() {
    unk80 = false;
    unk81 = false;
    unk82 = false;
    unk83 = false;
    unk18.unk0 = new Struct_801E1A2C("PauseMenu");
    if (unk18.unk0 == 0) {
        return false;
    }
    unk18.unk0->unk1C = unk6C;
    unk18.unk0->unk5C = 1;
    unk18.unk0->unk60 = 2;
    unk18.unk0->unk48 = 4;

    unk18.unk4 = unk18.unk0->fn_801E155C("FullBackground", 1, -1);
    if (unk18.unk4 == 0) {
        return false;
    }
    static_cast<Struct_801F4F98*>(unk18.unk4)->fn_801F5CB0(lbl_804E5E68);
    static_cast<Struct_801F4F98*>(unk18.unk4)->fn_801F5DC8(0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 3);
    unk18.unk4->unk68 = 4;
    unk18.unk4->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
    Struct_801F_Size bgSize;
    bgSize.unk0 = 1.4f;
    bgSize.unk4 = 1.4f;
    unk18.unk4->fn_vt24(&bgSize);
    unk18.unk4->fn_801E8CDC(0.0f, 0.0f);
    unk18.unk4->unk6E = false;
    unk18.unk4->fn_vt10();
    unk18.unk4->fn_vt14(0.0f);

    unk18.unk8 = unk18.unk0->fn_801E155C("Background", 1, -1);
    if (unk18.unk8 == 0) {
        return false;
    }
    static_cast<Struct_801F4F98*>(unk18.unk8)->fn_801F5CB0("tx8_fe_character_square");
    static_cast<Struct_801F4F98*>(unk18.unk8)->fn_801F5DC8(
        lbl_8038D208[0], lbl_8038D208[1], lbl_8038D208[2], lbl_8038D208[3], 0.0f, 3);
    unk18.unk8->unk68 = 4;
    unk18.unk8->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
    unk18.unk8->unk6E = false;
    Struct_801F_Size panelSize;
    panelSize.unk0 = 0.75f;
    panelSize.unk4 = 0.75f;
    unk18.unk8->fn_vt24(&panelSize);

    unk18.unk10 = unk18.unk0->fn_801E155C("pauseMenuHeadingText", 0, -1);
    unk18.unk10->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
    static_cast<Struct_801F377C*>(unk18.unk10)->fn_801F4774("sbtallytitle.fon");
    static_cast<Struct_801F377C*>(unk18.unk10)->fn_vt54("999-354");
    unk18.unk10->unk68 = 5;
    unk18.unk10->unk6E = false;
    fn_setColor(unk18.unk10, lbl_8038D234);

    unk18.unkC = static_cast<Struct_80262F40*>(unk18.unk0->fn_801E155C("Menu", 7, -1));
    int screen = fn_800DAB78();
    if (screen == fn_800C5BF0("mg_1004") || screen == fn_800C5BF0("mg_1005") ||
        screen == fn_800C5BF0("mg_1007")) {
        unk68 = 3;
    } else {
        switch (lbl_804E69C0->unkB10) {
        case 0:
            unk68 = 0;
            break;
        case 1:
            unk68 = 2;
            break;
        case 2:
            unk68 = 1;
            break;
        }
    }
    fn_801FD310(unk68);

    int count = unk18.unk14.unk4;
    for (int i = 0; i < count; i++) {
        Struct_8009A2A8 num;
        num.fn_8009B4D8("%d", i);
        Struct_801F377C* item = static_cast<Struct_801F377C*>(
            unk18.unk0->fn_801E155C(Struct_8009A2A8("item_") + num, 0, -1));
        item->fn_801F4774("sbpausemenu.fon");
        item->fn_vt54(fn_801FD298(unk18.fn_item(i).unk0));
        item->unk68 = 4;
        unk18.unkC->fn_8026309C(item);
        unk18.unkC->fn_802634E8(item, Struct_8026350C(fn_8026377C__15Struct_801E8300Fv, item));
        unk18.unkC->fn_80263550(item, Struct_8026350C(fn_80263808__15Struct_801E8300Fv, item));
        if (i > 0) {
            Struct_801E8300* prev = unk18.fn_item(i - 1).unk10;
            unk18.unkC->fn_80263134(prev, 3, item);
            unk18.unkC->fn_80263134(item, 2, prev);
        }
        unk18.fn_item(i).unk10 = item;
        if (unk18.fn_item(i).unkC == 0) {
            unk18.unkC->fn_802635B8(unk18.fn_item(i).unk10, Struct_8026350C(unk18.fn_item(i).unk8, fn_owner()));
        } else {
            unk18.fn_item(i).unk14.unk0 = this;
            unk18.fn_item(i).unk14.unk4 = i;
            unk18.unkC->fn_802635B8(unk18.fn_item(i).unk10,
                               Struct_8026350C(unk18.fn_item(i).unk8, &unk18.fn_item(i).unk14));
        }
    }
    unk18.unkC->fn_80263134(unk18.fn_item(0).unk10, 2, unk18.fn_item(count - 1).unk10);
    unk18.unkC->fn_80263134(unk18.fn_item(count - 1).unk10, 3, unk18.fn_item(0).unk10);
    unk18.unk0->fn_vt18();
    unk18.unkC->fn_802632EC();
    unk18.unkC->fn_8026320C(unk18.fn_item(0).unk10);
    fn_801FE220();
    return true;
}

// 0x801FE220
// Makes the confirm prompt
bool Struct_801FD934::fn_801FE220() {
    unk3C.unk0 = new Struct_801E1A2C("PausePrompt");
    if (unk3C.unk0 == 0) {
        return false;
    }
    unk3C.unk0->unk1C = unk6C;
    unk3C.unk0->unk5C = 1;
    unk3C.unk0->unk60 = 2;
    unk3C.unk0->unk48 = 4;

    unk3C.unk4 = unk3C.unk0->fn_801E155C("FullBackground", 1, -1);
    if (unk3C.unk4 == 0) {
        return false;
    }
    static_cast<Struct_801F4F98*>(unk3C.unk4)->fn_801F5CB0(lbl_804E5E68);
    static_cast<Struct_801F4F98*>(unk3C.unk4)->fn_801F5DC8(0.0f, 0.0f, 2.0f, 2.0f, 0.0f, 3);
    unk3C.unk4->unk68 = 4;
    unk3C.unk4->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
    Struct_801F_Size bgSize;
    bgSize.unk0 = 1.4f;
    bgSize.unk4 = 1.4f;
    unk3C.unk4->fn_vt24(&bgSize);
    unk3C.unk4->fn_801E8CDC(0.0f, 0.0f);
    unk3C.unk4->unk6E = false;
    unk3C.unk4->fn_vt10();
    unk3C.unk4->fn_vt14(0.0f);

    unk3C.unk8 = unk3C.unk0->fn_801E155C("Background", 1, -1);
    if (unk3C.unk8 == 0) {
        return false;
    }
    static_cast<Struct_801F4F98*>(unk3C.unk8)->fn_801F5CB0("tx8_fe_character_square");
    static_cast<Struct_801F4F98*>(unk3C.unk8)->fn_801F5DC8(
        lbl_8038D218[0], lbl_8038D218[1], lbl_8038D218[2], lbl_8038D218[3], 0.0f, 3);
    unk3C.unk8->unk68 = 4;
    unk3C.unk8->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
    unk3C.unk8->unk6E = false;
    Struct_801F_Size panelSize;
    panelSize.unk0 = 0.75f;
    panelSize.unk4 = 0.75f;
    unk3C.unk8->fn_vt24(&panelSize);

    unk3C.unk18 = unk3C.unk0->fn_801E155C("pauseMenuHeadingText", 0, -1);
    unk3C.unk18->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
    static_cast<Struct_801F377C*>(unk3C.unk18)->fn_801F4774("sbtallytitle.fon");
    static_cast<Struct_801F377C*>(unk3C.unk18)->fn_vt54("999-354");
    unk3C.unk18->unk68 = 5;
    unk3C.unk18->unk6E = false;
    fn_setColor(unk3C.unk18, lbl_8038D234);

    unk3C.unkC = unk3C.unk0->fn_801E155C("Text", 0, -1);
    if (unk3C.unkC == 0) {
        return false;
    }
    fn_setColor(unk3C.unkC, lbl_8038D228);
    static_cast<Struct_801F377C*>(unk3C.unkC)->fn_801F4774("sbpausemenu.fon");
    static_cast<Struct_801F377C*>(unk3C.unkC)->fn_vt54(fn_801FD298(unk18.fn_item(0).unk4));

    unk3C.unk10 = unk3C.unk0->fn_801E155C("Yes", 0, -1);
    static_cast<Struct_801F377C*>(unk3C.unk10)->fn_801F4774("sbpausemenu.fon");
    unk3C.unk14 = unk3C.unk0->fn_801E155C("No", 0, -1);
    static_cast<Struct_801F377C*>(unk3C.unk14)->fn_801F4774("sbpausemenu.fon");
    static_cast<Struct_801F377C*>(unk3C.unk10)->fn_vt54("999-202");
    static_cast<Struct_801F377C*>(unk3C.unk14)->fn_vt54("999-206");

    unk3C.unk1C = static_cast<Struct_80262F40*>(unk3C.unk0->fn_801E155C("Menu", 7, -1));
    unk3C.unk1C->fn_8026309C(unk3C.unk10);
    unk3C.unk1C->fn_8026309C(unk3C.unk14);
    unk3C.unk1C->fn_80263134(unk3C.unk10, 2, unk3C.unk14);
    unk3C.unk1C->fn_80263134(unk3C.unk10, 3, unk3C.unk14);
    unk3C.unk1C->fn_80263134(unk3C.unk14, 2, unk3C.unk10);
    unk3C.unk1C->fn_80263134(unk3C.unk14, 3, unk3C.unk10);
    unk3C.unk1C->fn_802634E8(unk3C.unk10, Struct_8026350C(fn_8026377C__15Struct_801E8300Fv, unk3C.unk10));
    unk3C.unk1C->fn_802634E8(unk3C.unk14, Struct_8026350C(fn_8026377C__15Struct_801E8300Fv, unk3C.unk14));
    unk3C.unk1C->fn_80263550(unk3C.unk10, Struct_8026350C(fn_80263808__15Struct_801E8300Fv, unk3C.unk10));
    unk3C.unk1C->fn_80263550(unk3C.unk14, Struct_8026350C(fn_80263808__15Struct_801E8300Fv, unk3C.unk14));
    unk3C.unk1C->fn_802635B8(unk3C.unk14, Struct_8026350C(fn_801FF674, this));
    unk3C.unk1C->fn_802632EC();
    unk3C.unk1C->fn_8026320C(unk3C.unk14);
    return true;
}

// 0x801FE974
// Takes the input
bool Struct_801FD934::fn_vt10(float dt) {
    fn_801FEC14();
    unk5C.fn_801FED00(dt, unk74, unk7C);
    if (unk70 == -1) {
        if (unk5C.fn_isDown(2)) {
            unk18.unkC->fn_80263414(3);
        } else if (unk5C.fn_isDown(1)) {
            unk18.unkC->fn_80263414(2);
        } else if (unk5C.fn_isDown(0x2000)) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk74, unk7C);
            if (pad != 0) {
                pad->fn_80029FB4(0xD, true);
            }
            unk18.unkC->fn_802634A8();
        } else if (unk5C.fn_isDown(0x10000)) {
            Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk74, unk7C);
            if (pad != 0) {
                pad->fn_80029FB4(0x10, true);
            }
            fn_owner()->fn_vt2C(3);
        }
        if (!unk78 && unk5C.fn_isDown(0x8000)) {
            fn_owner()->fn_vt2C(3);
        }
        unk78 = false;
    } else {
        if (unk5C.fn_isDown(2)) {
            unk3C.unk1C->fn_80263414(3);
        } else if (unk5C.fn_isDown(1)) {
            unk3C.unk1C->fn_80263414(2);
        } else if (unk5C.fn_isDown(0x2000)) {
            unk3C.unk1C->fn_802634A8();
        } else if (unk5C.fn_isDown(0x10000)) {
            fn_801FF2F4();
        }
    }
    return true;
}

// 0x801FEB2C
bool Struct_801FD934::fn_vt14(float dt) {
    return true;
}

// 0x801FEB34
// Deletes the menu
bool Struct_801FD934::fn_vt18() {
    if (unk18.unk0 != 0) {
        unk18.unk0->fn_vt24();
        if (unk18.unk0 != 0) {
            delete unk18.unk0;
            unk18.unk0 = 0;
        }
    }
    if (unk3C.unk0 != 0) {
        unk3C.unk0->fn_vt24();
        if (unk3C.unk0 != 0) {
            delete unk3C.unk0;
            unk3C.unk0 = 0;
        }
    }
    unk18.unk14.fn_clear();
    return true;
}

// 0x801FEC14
void Struct_801FD934::fn_801FEC14() {
}

// 0x801FEC18
// Opens it
void Struct_801FD934::fn_801FEC18() {
    if (unk18.unk0 != 0) {
        fn_801FF8A4(unk18.unk0);
    }
    unk78 = true;
    unk18.unkC->fn_802632EC();
    unk18.unkC->fn_8026320C(unk18.fn_item(0).unk10);
    unk18.unk4->fn_801E8CDC(0.0f, 0.0f);
    unk18.unk4->fn_801E8CDC(0.7f, 0.5f);
    unk3C.unk4->fn_801E8CDC(0.7f, 0.0f);
    fn_801FF6C0(-1);
    fn_801F66E8()->unkE0->fn_80261D30(0xB);
}

// 0x801FECBC
// Closes it
void Struct_801FD934::fn_801FECBC() {
    unk6C->unkEC = 0;
    fn_801F66E8()->unkE0->fn_80261D30(0);
}

// 0x801FECF4
void Struct_801FD934::fn_801FECF4() {
    unk7C = 4;
}

// Whether a button (through the pad's button map) went down this frame
inline bool fn_newlyPressed(Struct_80029550* pad, int button) {
    unsigned char mapped = pad->unkC != 0 ? pad->unkC[button] : button;
    int bit = 1 << mapped;
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

// The same for a button of the pad itself
inline bool fn_rawPressed(Struct_80029550* pad, int bit) {
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

// 0x801FED00
// Reads the controller's menu buttons
bool Struct_801FED00::fn_801FED00(float dt, int port, int mask) {
    unk0 = 0;
    float x = 0.0f;
    float y = 0.0f;
    bool confirm = false;
    bool back = false;
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(port, mask);
    if (pad != 0) {
        float stickX = pad->fn_80029FFC(0) / 127.0f;
        float stickY = pad->fn_80029FFC(1) / 127.0f;
        if (stickY >= 0.0) {
            if (stickY > 0.0f) {
                y = stickY;
            }
        } else if (stickY < 0.0 && stickY < 0.0f) {
            y = stickY;
        }
        if (stickX >= 0.0) {
            if (stickX > 0.0f) {
                x = stickX;
            }
        } else if (stickX < 0.0 && stickX < 0.0f) {
            x = stickX;
        }
        if (fn_newlyPressed(pad, 13)) {
            confirm = true;
        }
        if (fn_newlyPressed(pad, 16)) {
            back = true;
        }
        if (fn_rawPressed(pad, 0x40)) {
            unk0 |= 0x8000;
        }
    }
    if (!unk4[0] && !unk4[1] && !unk4[2] && !unk4[3]) {
        if (y <= -0.2f) {
            unk0 |= 1;
            unk4[0] = true;
            unk8 = 0.0f;
        } else if (y >= 0.2f) {
            unk0 |= 2;
            unk4[1] = true;
            unk8 = 0.0f;
        }
        if (x <= -0.2f) {
            unk0 |= 4;
            unk4[2] = true;
            unk8 = 0.0f;
        } else if (x >= 0.2f) {
            unk0 |= 8;
            unk4[3] = true;
            unk8 = 0.0f;
        } else {
            if (confirm) {
                unk0 |= 0x2000;
            } else if (back) {
                unk0 |= 0x10000;
            }
        }
    } else if (unk4[0]) {
        if (y <= -0.2f) {
            if ((unk8 += dt) >= 0.4f) {
                unk0 |= 1;
                unk8 = 0.0f;
            }
        } else {
            unk4[0] = false;
        }
    } else if (unk4[1]) {
        if (y >= 0.2f) {
            if ((unk8 += dt) >= 0.4f) {
                unk0 |= 2;
                unk8 = 0.0f;
            }
        } else {
            unk4[1] = false;
        }
    } else if (unk4[2]) {
        if (x <= -0.2f) {
            if ((unk8 += dt) >= 0.4f) {
                unk0 |= 4;
                unk8 = 0.0f;
            }
        } else {
            unk4[2] = false;
        }
    } else if (unk4[3]) {
        if (x >= 0.2f) {
            if ((unk8 += dt) >= 0.4f) {
                unk0 |= 8;
                unk8 = 0.0f;
            }
        } else {
            unk4[3] = false;
        }
    }
    return true;
}

// 0x801FF1E4
// Item callback: asks to confirm it
void fn_801FF1E4(void* data) {
    Struct_801FD310_Data* d = (Struct_801FD310_Data*)data;
    d->unk0->fn_801FF210(d->unk4);
}

// 0x801FF210
// Asks to confirm item i
void Struct_801FD934::fn_801FF210(int i) {
    fn_801F66E8()->unkE0->fn_80261D30(0xB);
    fn_801FF8A4(unk3C.unk0);
    static_cast<Struct_801F377C*>(unk3C.unkC)->fn_vt54(fn_801FD298(unk18.fn_item(i).unk4));
    unk3C.unk1C->fn_802635B8(unk3C.unk10, Struct_8026350C(unk18.fn_item(i).unkC, fn_owner()));
    unk3C.unk1C->fn_802632EC();
    unk3C.unk1C->fn_8026320C(unk3C.unk14);
    fn_801FF6C0(i);
    fn_801FF6E4();
}

// 0x801FF2F4
// Closes the confirm prompt
void Struct_801FD934::fn_801FF2F4() {
    fn_801FF8A4(unk18.unk0);
    fn_801FF6C0(-1);
    fn_801F66E8()->unkE0->fn_80261D30(0xB);
}

// 0x801FF340
// Item callback
void fn_801FF340(void* screen) {
    fn_800DAB80(((Struct_8017990C*)screen)->unk24);
}

// The profile in use
static inline Struct_800FFF6C* fn_profile() {
    return &lbl_804E69C0->unk38[lbl_804E69C0->unkB10];
}

// Clears a player's score in each game
static inline void fn_clearScores(Struct_800FF250* player) {
    for (int i = 0; i < 32; i++) {
        player->unk20[i] = 0.0f;
    }
}

// 0x801FF364
// Item callback: resets the profile's records and restarts
void fn_801FF364(void* screen) {
    for (int i = 0; i < 4; i++) {
        fn_clearScores(fn_profile()->fn_player(i));
    }
    fn_profile()->fn_8010057C();
    lbl_804E69B8 = fn_clampState(1, lbl_804E5E60, lbl_804E5E64);
    fn_800DAB80(0);
    fn_800C8668();
}

// 0x801FF570
// Item callback: resumes the game
void fn_801FF570(void* screen) {
    ((Struct_8017990C*)screen)->fn_vt2C(3);
}

// 0x801FF5A0
// Item callback: quits to the front end
void fn_801FF5A0(void* screen) {
    if (lbl_804E69C0->unkB10 == 0) {
        lbl_804E69B8 = fn_clampState(0, lbl_804E5E60, lbl_804E5E64);
    } else {
        lbl_804E69B8 = fn_clampState(7, lbl_804E5E60, lbl_804E5E64);
    }
    fn_800DAB80(0);
}

// 0x801FF628
// Item callback: quits the minigame
void fn_801FF628(void* screen) {
    lbl_804E69B8 = fn_clampState(3, lbl_804E5E60, lbl_804E5E64);
    fn_800DAB80(0);
}

// 0x801FF674
// The confirm prompt's "no"
void fn_801FF674(void* menu) {
    Struct_801FD934* m = (Struct_801FD934*)menu;
    m->fn_801FF8A4(m->unk18.unk0);
    m->fn_801FF6C0(-1);
    fn_801F66E8()->unkE0->fn_80261D30(0xB);
}

// 0x801FF6C0
void Struct_801FD934::fn_801FF6C0(int i) {
    unk70 = i;
    fn_801FF6E4();
}

// 0x801FF6E4
// Sizes the panel to what's shown
void Struct_801FD934::fn_801FF6E4() {
    if (unk70 == -1) {
        float w = 0.0f;
        float h = 0.1f;
        for (unsigned int i = 0; i < unk18.unk14.unk4; i++) {
            Struct_801E8300* item = unk18.fn_item(i).unk10;
            if (item != 0) {
                if (w < item->unk40.unk0) {
                    w = item->unk40.unk0;
                }
                h += item->unk40.unk4 + unk18.unk0->unk4C;
            }
        }
        Struct_801E8300* heading = unk18.unk10;
        heading->fn_801E8F3C(heading->unk24, 0.5f - fn_clamp(h, lbl_804E5E6C, lbl_804E5E70) / 2.0f, 0.0f, 3);
        Struct_801F_Size size;
        size.unk0 = 0.1f + w;
        size.unk4 = h;
        unk18.unk8->fn_vt24(&size);
    } else {
        float h = 0.1f;
        h += unk3C.unkC->unk40.unk4 + unk3C.unk0->unk4C;
        h += unk3C.unk14->unk40.unk4 + unk3C.unk0->unk4C;
        h += unk3C.unk10->unk40.unk4;
        float w = unk3C.unkC->unk40.unk0;
        Struct_801E8300* heading = unk3C.unk18;
        heading->fn_801E8F3C(heading->unk24, 0.5f - fn_clamp(h, lbl_804E5E74, lbl_804E5E78) / 2.0f, 0.0f, 3);
        Struct_801F_Size size;
        size.unk0 = 0.1f + w;
        size.unk4 = h;
        unk3C.unk8->fn_vt24(&size);
    }
}

// 0x801FF8A4
// Gives a screen the input
void Struct_801FD934::fn_801FF8A4(Struct_801E1A2C* screen) {
    unk6C->unkEC = screen;
}
