// The file name is made up (the original's isn't known).
// The memory card menu: each frame it asks the memory card manager for its message (an XML document),
// sends back the player's button presses, and builds the message's text widgets and answers on a
// screen of the HUD. The names are made up.
// NON-MATCHING: 2 functions

#include "game/menus/unk_802991A4.h"
#include "game/system/unk_800C5BDC.h"
#include "game/ui/unk_80260A60.h"
#include "game/ui/widgets/unk_80262F40.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/system/unk_800D1A88.h"
#include "game/unk_ids.h"
#include "engine/input/unk_8006FB30.h"
#include <stdlib.h>
#include <string.h>

extern Struct_800D1BE8* lbl_804E69A0;
// unk_80020014.cpp
extern Struct_8006FB30* lbl_804E675C;

static const char* lbl_804E6278 = "sbParagraph.fon";
static const char* lbl_804E627C = "sbHeadings.fon";
static const char* lbl_804E6280 = "FSM";  // (not used)
static const char* lbl_804E6284 = "InteractableItems";

#pragma push
#pragma explicit_zero_data on
// The name of the HUD's screen the menu is on
char lbl_803A1870[0x100] = {0};
#pragma pop

// The HUD the menu is on (0 for the game's)
Struct_801E47AC* lbl_804E6AA0;

// The HUD the menu is on
static inline Struct_801E47AC* fn_gui()
{
    // NON-MATCHING: first draft
    if (lbl_804E6AA0 != 0) {
        return lbl_804E6AA0;
    }
    return fn_801F66E8();
}

static Struct_801E1A2C* fn_802997E8();
static void fn_8029A0F4();

// 0x802991A4
Struct_802991A4::Struct_802991A4()
{
    unkBA = false;
    unkB4 = "";
    unkC0 = 0;
    unk38 = 0;
    unkBB = 0;
    unkBC = 0.0f;
    unkB9 = false;
    unkC1 = 0;
    unkB8 = false;
}

// 0x802992CC
Struct_802991A4::~Struct_802991A4()
{
}

// 0x80299388
// Starts the menu
bool Struct_802991A4::fn_vt0C()
{
    unk3C.unk0->fn_8009EFA8("MenuMemCard");
    unk28.fn_clear();
    unkC0 = 1;
    return true;
}

// 0x802993F4
// Gets the memory card's message and answers it with the buttons pressed
bool Struct_802991A4::fn_vt10(float dt)
{
    int mask = lbl_804C30D8.unkC;
    lbl_804C30D8.unkC = 0x20000;
    if (fn_802997E8() != 0 && lbl_804E69A0 != 0) {
        unkC1 = lbl_804E69A0->fn_vt10(&unk3C.unk0);
        switch (unkC1) {
        case 0:
            if (!unkB8) {
                unkC0 = 3;
                Struct_8009A2A8 command;
                Struct_8009F0C0* input = 0;
                if (unk3C.unk0 != 0) {
                    input = unk3C.unk0->fn_8009F040("Input");
                }
                if (lbl_804C30D8.fn_down(1)) {
                    unk38->fn_80263414(3);
                } else if (lbl_804C30D8.fn_down(0)) {
                    unk38->fn_80263414(2);
                } else if (lbl_804C30D8.fn_down(13)) {
                    if (input != 0) {
                        command = "Activate";
                    }
                } else if (lbl_804C30D8.fn_down(16)) {
                    if (input != 0) {
                        command = "Cancel";
                    }
                }
                if (input != 0 && command.fn_size() != 0) {
                    Struct_8009F0C0* e = input->fn_8009F144();
                    if (e != 0) {
                        e->fn_8009EFA8("Command");
                        e->unk8.fn_8009EB7C("Type", command.fn_80069074());
                    }
                }
                if (unk38 != 0) {
                    Struct_8009A2A8 widget = unk38->fn_802632B0();
                    if (widget.fn_size() != 0) {
                        Struct_8009F0C0* e = input->fn_8009F144();
                        if (e != 0) {
                            e->fn_8009EFA8("Widget");
                            e->unk8.fn_8009EB7C("Name", widget.fn_80069074());
                            e->unk8.fn_8009EB7C("IsInteractable", "1");
                            e->unk8.fn_8009EB7C("IsPseudoActive", "0");
                        }
                    }
                }
            }
            break;
        case 1:
            unkC0 = 2;
            fn_802998EC(&unk3C);
            break;
        case 2:
        case 3:
            unkC0 = 4;
            break;
        }
    }
    lbl_804C30D8.unkC = mask;
    return true;
}

// 0x80299700
bool Struct_802991A4::fn_vt14(float dt)
{
    return true;
}

// 0x80299708
// Takes the message off the screen
bool Struct_802991A4::fn_vt18()
{
    Struct_801E1A2C* screen = fn_802997E8();
    if (screen != 0) {
        screen->fn_801E1DAC();
    }
    unk28.fn_clear();
    unk3C.fn_8009F258();
    return true;
}

// 0x80299770
// Keeps the HUD, forgetting it when it's destroyed
void fn_80299770(Struct_801E47AC* gui)
{
    lbl_804E6AA0 = gui;
    if (gui != 0) {
        gui->unk40.fn_80009A94(fn_8029A0F4);
    }
}

// 0x802997E8
// The screen the menu is on
static Struct_801E1A2C* fn_802997E8()
{
    Struct_801E47AC* gui = fn_gui();
    return gui != 0 ? gui->fn_vt6C(lbl_803A1870) : 0;
}

// 0x80299888
// Keeps the name of the screen
void fn_80299888(Struct_801E1A2C* screen)
{
    if (screen == 0) {
        strcpy(lbl_803A1870, "");
    } else {
        strncpy(lbl_803A1870, screen->unk18.fn_80069074(), 0xFF);
        lbl_803A1870[0xFF] = 0;
    }
}

// 0x802998EC
// Builds the message the document holds
void Struct_802991A4::fn_802998EC(Struct_8009F1C0* doc)
{
    Struct_801E1A2C* screen = fn_802997E8();
    if (screen != 0) {
        screen->fn_801E1DAC();
        screen->unk48 = 4;
    }
    unk28.fn_clear();
    unk38 = 0;
    unk38 = static_cast<Struct_80262F40*>(screen->fn_801E155C(lbl_804E6284, 7, -1));
    if (unk38 != 0) {
        unk28.fn_clear();
        Struct_8009F0C0* root = doc->unk0;
        if (root != 0) {
            unk3C = *root->unk28;
            Struct_8009F0C0* output = root->fn_8009F040("Output");
            if (output != 0) {
                fn_80299AA4(output);
            }
        }
    }
}

// The i'th of a list of widgets
static inline Struct_801E8300* fn_at(const Struct_80009A94<Struct_801E8300*>& list, unsigned int i)
{
    return list.unk0[i];
}

// 0x80299AA4
// Makes a text widget for every Widget element (the interactable ones joined up as the answers) and
// sets the heading's style from the Page element
bool Struct_802991A4::fn_80299AA4(Struct_8009F0C0* output)
{
    // NON-MATCHING: first draft
    static const unsigned char white[3] = {0xFF, 0xFF, 0xFF};
    Struct_801E1A2C* screen = fn_802997E8();
    int count = 0;
    Struct_8009A2A8 active;
    for (Struct_8009F0C0* e = output->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
        if (strcmp(e->unk14.unk0, "Widget") == 0) {
            Struct_8009A2A8 name(e->unk8.fn_8009EB0C("Name"));
            Struct_8009A2A8 type(e->unk8.fn_8009EB0C("Type"));
            if (type.fn_size() == 0 || name.fn_size() == 0) {
                return false;
            }
            if (strcmp(type.fn_80069074(), "Text") == 0) {
                Struct_8009A2A8 text;
                Struct_8009A2A8 stringType(e->unk8.fn_8009EB0C("StringType"));
                text = e->unk8.fn_8009EB0C("String");
                if (text.fn_size() != 0 && screen != 0) {
                    Struct_801F377C* w = static_cast<Struct_801F377C*>(screen->fn_801E155C(name, 0, -1));
                    if (w == 0) {
                        return false;
                    }
                    w->fn_801F4774(lbl_804E6278);
                    Struct_801F_Color color;
                    color.unk0 = white[0];
                    color.unk1 = white[1];
                    color.unk2 = white[2];
                    color.unk3 = 0;
                    w->fn_801E8E20(&color, 0.0f);
                    w->unk94 = 4;
                    w->unk68 = 4;
                    if (strcmp(stringType.fn_80069074(), "raw") == 0) {
                        w->fn_vt5C(text);
                    } else {
                        w->fn_vt54(text);
                    }
                    Struct_8009A2A8 interactable(e->unk8.fn_8009EB0C("IsInteractable"));
                    if (strcmp(interactable.fn_80069074(), "0") != 0) {
                        w->fn_801F4774(lbl_804E627C);
                        w->fn_801F4E00(1);
                        unk38->fn_8026309C(w);
                        unk38->fn_802634E8(w, Struct_8026350C(fn_8026377C__15Struct_801E8300Fv, w));
                        unk38->fn_80263550(w, Struct_8026350C(fn_80263808__15Struct_801E8300Fv, w));
                        if (count > 0) {
                            Struct_801E8300* prev = fn_at(unk28, count - 1);
                            unk38->fn_80263134(prev, 3, w);
                            unk38->fn_80263134(w, 2, prev);
                        }
                        unk28.fn_80009A94(w);
                        count++;
                    }
                }
            }
        } else if (strcmp(e->unk14.unk0, "Page") == 0) {
            active = e->unk8.fn_8009EB0C("ActiveWidget");
            Struct_8009A2A8 interactType(e->unk8.fn_8009EB0C("InteractType"));
            if (interactType.fn_size() != 0) {
                int style = atoi(interactType.fn_80069074());
                Struct_801F65A4* hud = fn_801F66E8();
                if (hud != 0) {
                    switch (style) {
                    case 0:
                    default:
                        hud->unkE0->fn_80261D30(0);
                        break;
                    case 1:
                        hud->unkE0->fn_80261D30(3);
                        break;
                    case 2:
                        hud->unkE0->fn_80261D30(6);
                        break;
                    case 3:
                        hud->unkE0->fn_80261D30(2);
                        break;
                    case 4:
                        hud->unkE0->fn_80261D30(5);
                        break;
                    case 5:
                        hud->unkE0->fn_80261D30(8);
                        break;
                    case 6:
                        hud->unkE0->fn_80261D30(9);
                        break;
                    }
                }
            }
        }
    }
    if (screen != 0) {
        screen->fn_vt18();
    }
    if (unk28.unk4 != 0) {
        unk38->fn_80263134(fn_at(unk28, 0), 2, fn_at(unk28, unk28.unk4 - 1));
        unk38->fn_80263134(fn_at(unk28, unk28.unk4 - 1), 3, fn_at(unk28, 0));
        unk38->fn_802632EC();
        if (active.fn_size() != 0) {
            unk38->fn_80263230(active);
        }
    }
    return true;
}

// 0x8029A0F4
// Called when the HUD is destroyed
static void fn_8029A0F4()
{
    lbl_804E6AA0 = 0;
    strcpy(lbl_803A1870, "");
}

// 0x8029A130
// Shows the menu over the screen, or takes it away
void Struct_802991A4::fn_vt1C(bool show)
{
    // NON-MATCHING: first draft
    if (show) {
        Struct_801E47AC* gui = fn_gui();
        Struct_801E1A2C* screen = fn_802997E8();
        if (screen != 0) {
            screen->unk5C = 1;
            screen->unk60 = 2;
            screen->unk48 = 4;
            if (gui != 0) {
                Struct_801F65A4* hud = fn_801F66E8();
                unkBB = hud->unkE0->unkA4;
                unkBC = screen->unk4C;
                screen->unk4C = 0.05f;
                if (unkBA) {
                    unkB4 = hud->unkEC != 0 ? hud->unkEC->unk18 : Struct_8009A2A8::fn_empty();
                    hud->unkEC = screen;
                } else {
                    unkB4 = gui->unk54->unk18;
                    gui->fn_vt70(screen->unk18);
                }
            }
            lbl_804E675C->fn_80041FE8(0x20000);
            unkB9 = true;
        }
    } else if (unkB9) {
        Struct_801E47AC* gui = fn_gui();
        Struct_801E1A2C* screen = fn_802997E8();
        if (gui != 0) {
            Struct_801F65A4* hud = fn_801F66E8();
            hud->unkE0->fn_80261D30(unkBB);
            if (screen != 0) {
                screen->fn_801E1DAC();
                screen->unk4C = unkBC;
            }
            unk28.fn_clear();
            unk38 = 0;
            if (unkBA) {
                if (unkB4.fn_size() != 0) {
                    hud->unkEC = gui->fn_vt6C(unkB4);
                } else {
                    hud->unkEC = 0;
                }
            }
        }
        lbl_804E675C->fn_80042004(0x20000);
        unkB9 = false;
        if (unkC0 == 4 && unkC1 == 3) {
            fn_8006CA64("success");
        } else {
            fn_8006CA64("fail");
        }
        unkC0 = 1;
    }
}
