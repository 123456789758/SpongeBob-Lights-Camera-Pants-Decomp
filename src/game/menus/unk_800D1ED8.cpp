// The file name is made up (the original's isn't known).
// The memory card's menu (new game, save game, load game and the boot scan): each a state of a page
// of a flash movie, with the save file read and written through the card, and the messages and
// widgets the menu puts on the page. The names are made up.
#include "game/menus/unk_800D1ED8.h"
#include "game/system/unk_800D4714.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/util/unk_8009C08C.h"
#include "engine/files/unk_8009EB0C.h"
#include "engine/memory/unk_8009597C.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// What the card's last operation gave
static inline int fn_result(const Struct_8006FC10_Info* info) {
    return info->unk4;
}
// The memory card (defined elsewhere)
extern Struct_800706E0* lbl_804E6768;

// The messages, by their place in the table of ids
enum Struct_800D35A0_Message {
    Message_00, Message_01, Message_02, Message_03, Message_04, Message_05, Message_06,
    Message_07, Message_08, Message_09, Message_0A, Message_0B, Message_0C, Message_0D,
    Message_0E, Message_0F, Message_10, Message_11, Message_12, Message_13, Message_14,
    Message_15, Message_16, Message_17, Message_18, Message_19, Message_1A, Message_1B,
    Message_1C, Message_1D, Message_1E, Message_1F, Message_20, Message_21, Message_22,
    Message_23, Message_24, Message_25, Message_26, Message_27, Message_28, Message_29,
    Message_2A, Message_2B, Message_2C, Message_2D, Message_2E, Message_2F, Message_30,
    Message_31, Message_32, Message_33,
};
// The messages of the errors (states -1 to -7), by card slot
static const int lbl_80386890[7 * 2] = {
    0x04, 0x06, 0x18, 0x19, 0x1A, 0x1B, 0x28, 0x29, 0x24, 0x25, 0x1C, 0x1D, 0x2D, 0x2D,
};

// The messages' ids: the 3E6 group
static const unsigned int lbl_803868C8[0x34] = {
    0x03E60000, 0x03E60001, 0x03E60002, 0x03E60003, 0x03E60004, 0x03E60005, 0x03E60006, 0x03E60007,
    0x03E60008, 0x03E60009, 0x03E6000A, 0x03E6000B, 0x03E6000C, 0x03E6000D, 0x03E6000E, 0x03E6000F,
    0x03E60010, 0x03E60011, 0x03E60012, 0x03E60013, 0x03E60014, 0x03E60015, 0x03E60016, 0x03E60017,
    0x03E60018, 0x03E60019, 0x03E6001A, 0x03E6001B, 0x03E6001C, 0x03E6001D, 0x03E6001E, 0x03E6001F,
    0x03E60020, 0x03E60021, 0x03E60022, 0x03E60023, 0x03E60024, 0x03E60025, 0x03E60026, 0x03E60027,
    0x03E60028, 0x03E60029, 0x03E6002A, 0x03E6002B, 0x03E6002C, 0x03E6002D, 0x03E6002E, 0x03E6002F,
    0x03E60030, 0x03E60031, 0x03E60032, 0x03E60033,
};

// The names the menus' XML is read and written with (kept as pointers)
const char* lbl_804E5780 = "SPONGE_BOB_2005.DAT";
const char* lbl_804E5784 = "Page";
const char* lbl_804E5788 = "Widget";
const char* lbl_804E578C = "Command";
const char* lbl_804E5790 = "Input";
const char* lbl_804E5794 = "Output";
const char* lbl_804E5798 = "Activate";
const char* lbl_804E579C = "Cancel";
const char* lbl_804E57A0 = "ActiveWidget";
const char* lbl_804E57A4 = "InteractType";
const char* lbl_804E57A8 = "0";
const char* lbl_804E57AC = "1";

// Dummy, not in the game: the linker stripped whatever used this string. What it did is unknown.
static const char* dummy() {
    return "3";
}

const char* lbl_804E57B0 = "5";

// The names the numbered widgets of a page have
static const char* lbl_8039AB50[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"};
const char* lbl_804E57B4 = "Name";
const char* lbl_804E57B8 = "Type";
const char* lbl_804E57BC = "IsInteractable";
const char* lbl_804E57C0 = "IsPseudoActive";
const char* lbl_804E57C4 = "String";
const char* lbl_804E57C8 = "Dialogue";
const char* lbl_804E57CC = "Text";
const char* lbl_804E57D0 = "0";
const char* lbl_804E57D4 = "1";

Struct_800D35A0::Struct_800D35A0() {
    unk3C = 0;
    unk40 = 0;
    unk44 = 0;
    unk48 = 0;
    unk4C = 0;
    unk50 = 0;
    unk54 = 0;
    unk58 = 0;
    unk30 = 0;
    unk34 = 0;
    unk38 = 0;
    fn_800D1E60(lbl_803868C8);
}

// 0x800D1ED8
Struct_800D35A0::~Struct_800D35A0() {
    if (unk30 != 0) {
        fn_80095A24(unk30);
    }
}

// 0x800D1F4C
void Struct_800D35A0::fn_vt0C() {
    delete this;
}

// 0x800D1F84
// Handles a command to the menu by name (from the flash movie): starts a mode, or leaves
int Struct_800D35A0::fn_vt14(const char* command) {
    if (command == 0 || (unk3C != 0 && stricmp(command, "S_CLOSE") != 0)) {
        return 0;
    }
    unk40 = 0;
    unk4C = 0;
    unk44 = 0;
    unk48 = 0;
    if (stricmp(command, "S_NEWGAME") == 0) {
        unk3C = 2;
        unk40 = 2;
        fn_800D47F0()->fn_800D48AC(true);
        return 1;
    }
    if (stricmp(command, "S_SAVEGAME") == 0) {
        unk3C = 4;
        unk40 = 2;
        return 1;
    }
    if (stricmp(command, "S_LOADGAME") == 0) {
        unk3C = 3;
        unk40 = 2;
        fn_800D47F0()->fn_800D48AC(true);
        return 1;
    }
    if (stricmp(command, "S_BOOTSCAN") == 0) {
        unk3C = 1;
        unk40 = 1;
        return 1;
    }
    if (stricmp(command, "S_CLOSE") == 0) {
        fn_800D3240();
        return 1;
    }
    return 0;
}

// 0x800D2110
// Steps the menu on from the page's events (the widget and command chosen on it), and sets the
// next page up: the state it's in says which page it shows (1 the boot scan, 2 the first page of
// new, save or load game, 3 asks again, 4 reads the file, 5 which save slot, 6 done, 7 asks about
// writing over a save, 8 asks about making a new one, 9 saves, 10 loads, 0xB and 0xC and 0xD the
// card's format, 0xE no file, and -1 to -7 an error). Gives back 1 when a new page was made, 2
// when it can't have its memory and 3 when it's left.
int Struct_800D35A0::fn_vt10(Struct_8009F0C0** e) {
    if (unk3C == 0) {
        return 0;
    }
    Struct_8009F0C0* root = *e;
    int result = 0;
    unk38 = root->fn_8009F040(lbl_804E5794);
    const char* data;
    int size;
    Struct_8009F0C0* input = root->fn_8009F040(lbl_804E5790);
    Struct_8006FC10* card = static_cast<Struct_8006FC10*>(lbl_804E6768);
    Struct_8006FC10_Info* info = 0;
    bool activate = false;
    Struct_80098CF0* stream;
    bool back = false;
    if (unk30 == 0) {
        unk30 = static_cast<char*>(fn_800959F4(0x28000, 0));
        if (unk30 == 0) {
            unk3C = 0;
            return 2;
        }
        unk34 = reinterpret_cast<Struct_800D35A0_Slot*>(unk30 + 0x844);
    }

    // A new state makes a new page; else see what was chosen on this one
    if (unk40 != unk44) {
        unk48 = unk44;
        result = 1;
        unk44 = unk40;
        unk4C = 1;
        unk50 = 0;
    } else if (input != 0) {
        Struct_8009F0C0* command = input->fn_8009F040(lbl_804E578C);
        if (command != 0) {
            Struct_8009A2A8 type(command->unk8.fn_8009EB0C(lbl_804E57B8));
            if (strcmp(type.unk0, lbl_804E5798) == 0) {
                activate = true;
            } else if (strcmp(type.unk0, lbl_804E579C) == 0) {
                back = true;
            }
        }
        Struct_8009F0C0* widget = input->fn_8009F040(lbl_804E5788);
        if (widget != 0) {
            Struct_8009A2A8 name(widget->unk8.fn_8009EB0C(lbl_804E57B4));
            unk50 = atoi(name.unk0);
        }
        input->fn_8009ECC4();
    }
    root->fn_8009F144()->fn_8009EFA8(lbl_804E5790);
    if (unk38 != 0) {
        unk38->fn_8009ECC4();
    }
    unk38 = root->fn_8009F144();
    unk38->fn_8009EFA8(lbl_804E5794);

    // Start again if the card being used was taken out or put in
    if (unk3C != 1 && unk40 != 6) {
        unk5E[0] = unk5C[0];
        unk5E[1] = unk5C[1];
        int status = card->fn_vt10(0);
        unk5C[0] = status == 0 || status == 2;
        status = card->fn_vt10(1);
        unk5C[1] = status == 0 || status == 2;
        if (unk54 < 2 && unk5E[unk54] != unk5C[unk54]) {
            fn_800D3264();
        }
    }

    switch (unk40) {
    case 1:
        // The boot scan: looks for the file on each card (1 starts it, 2 waits for it, 3 waits for
        // the free space if there's no file, 4 goes on to the next card)
        if (result == 1) {
            fn_800D3288(lbl_804E57A8, -1);
            fn_800D3310(Message_2B);
            unk54 = 0;
        }
        switch (unk4C) {
        case 1:
            if (card->fn_vt14(unk54) == 0 && card->fn_8006FEC0(lbl_804E5780) == 0) {
                unk5C[unk54] = false;
                unk4C = 2;
            }
            break;
        case 2:
            if (card->fn_vt30(reinterpret_cast<int*>(&info)) == 1) {
                if (info->unk4 == 0) {
                    unk5C[unk54] = true;
                } else if (info->unk4 == 8) {
                    if (card->fn_8006FE8C() == 0) {
                        unk4C = 3;
                    }
                    break;
                } else if (info->unk4 != 4) {
                    fn_800D34BC(fn_result(info));
                }
                unk4C = 4;
            }
            break;
        case 3:
            if (card->fn_vt30(reinterpret_cast<int*>(&info)) == 1) {
                if (info->unk4 == 0) {
                    if (atoi(info->unk8.unk0) >= 0x28000) {
                        unk5C[unk54] = true;
                    } else {
                        unk40 = -4;
                    }
                } else {
                    fn_800D34BC(fn_result(info));
                }
                unk4C = 4;
            }
            break;
        case 4:
            if (unk54 + 1 < 2) {
                unk54++;
                unk4C = 1;
            } else if (unk5C[0] || unk5C[1]) {
                result = fn_800D3240();
            } else {
                unk40 = -7;
            }
            break;
        }
        break;
    case 2:
        // Which card to use (or to go on without one)
        if (result == 1) {
            unk50 = unk54;
        } else if (unk5E[0] != unk5C[0] || unk5E[1] != unk5C[1]) {
            result = 1;
        }
        if (result == 1) {
            fn_800D3288(unk3C == 4 ? lbl_804E57AC : lbl_804E57B0, unk50);
            fn_800D3310(unk3C == 3 ? Message_11 : Message_02);
            fn_800D33E0(0, unk5C[0] ? Message_03 : Message_04);
            fn_800D33E0(1, unk5C[1] ? Message_05 : Message_06);
            if (unk3C != 3) {
                fn_800D33E0(2, Message_07);
            }
        }
        if (back && unk3C != 4) {
            fn_800D47F0()->fn_800D48AC(false);
            result = 2;
            unk3C = 0;
        } else if (activate) {
            unk54 = unk50;
            if (unk50 > 1) {
                unk40 = 3;
            } else {
                int status = card->fn_vt10(unk50);
                if (status == 0) {
                    if (card->fn_vt14(unk50) == 0) {
                        unk40 = 4;
                    }
                } else {
                    fn_800D34BC(status);
                }
            }
        }
        break;
    case 3:
        // Whether to go on without saving
        if (result == 1) {
            unk50 = 1;
            fn_800D3288(lbl_804E57B0, unk50);
            fn_800D3310(Message_08);
            fn_800D33E0(0, Message_00);
            fn_800D33E0(1, Message_01);
        }
        if (back) {
            unk40 = unk48;
        } else if (activate) {
            if (unk50 == 1) {
                unk40 = unk48;
            } else {
                result = fn_800D3240();
            }
        }
        break;
    case 4:
        // Reads the file (and starts an empty one to save if there's none)
        if (result == 1) {
            fn_800D3288(lbl_804E57A8, -1);
        }
        switch (unk4C) {
        case 1:
            if (card->fn_8006FD80(lbl_804E5780, unk30, 0x28000) == 0) {
                unk4C = 2;
            }
            break;
        case 2:
            if (card->fn_vt30(reinterpret_cast<int*>(&info)) == 1) {
                if (info->unk4 == 0) {
                    if (unk34[0].unk0 == 1) {
                        unk40 = 5;
                    } else {
                        unk40 = 0xE;
                    }
                } else if (info->unk4 == 8) {
                    if (unk3C == 3) {
                        unk40 = -2;
                    } else {
                        unk34[0].unk0 = 1;
                        unk34[1].unk0 = 0;
                        unk34[0].unk4[0] = '\0';
                        unk34[2].unk0 = 0;
                        unk34[1].unk4[0] = '\0';
                        unk34[3].unk0 = 0;
                        unk34[2].unk4[0] = '\0';
                        unk40 = 5;
                    }
                } else {
                    fn_800D34BC(fn_result(info));
                }
            }
            break;
        }
        break;
    case 5:
        // Which save slot
        if (result == 1) {
            fn_800D3288(lbl_804E57B0, unk58);
            fn_800D3310(unk3C == 3 ? Message_12 : Message_0F);
            for (int i = 0; i < 3; i++) {
                if (unk34[i + 1].unk0 > 0) {
                    fn_800D342C(i, unk34[i].unk4);
                } else {
                    fn_800D33E0(i, Message_2A);
                }
            }
        }
        if (back) {
            fn_800D3264();
        } else if (activate) {
            if (unk3C == 3) {
                if (unk34[unk50 + 1].unk0 > 0) {
                    unk58 = unk50;
                    unk40 = 10;
                }
            } else {
                unk58 = unk50;
                if (unk34[unk50 + 1].unk0 > 0) {
                    unk40 = 7;
                } else {
                    unk40 = 8;
                }
            }
        }
        break;
    case 7:
        // Whether to write over the save
        if (result == 1) {
            unk50 = 1;
            fn_800D3288(lbl_804E57B0, unk50);
            Struct_8009A2A8 text;
            text.fn_8009B4D8("\"%s\"?", unk34[unk58].unk4);
            fn_800D3310(Message_16);
            fn_800D3348(text.unk0);
            fn_800D33E0(0, Message_00);
            fn_800D33E0(1, Message_01);
        }
        if (back) {
            unk40 = 4;
        } else if (activate) {
            if (unk50 == 1) {
                unk40 = 4;
            } else {
                unk40 = 8;
            }
        }
        break;
    case 8:
        // Tells that it's about to save
        if (result == 1) {
            fn_800D3288(lbl_804E57B0, -1);
            fn_800D3310(unk54 == 0 ? Message_0B : Message_0C);
        }
        if (back) {
            unk40 = 4;
        } else if (activate) {
            unk40 = 9;
        }
        break;
    case 9:
        // Saves (1 puts the save in the file and starts writing it, 5 waits for it)
        if (result == 1) {
            fn_800D3288(lbl_804E57A8, -1);
            fn_800D3310(unk54 == 0 ? Message_0D : Message_0E);
        }
        switch (unk4C) {
        case 1: {
            stream = &fn_800D47F0()->unk8;
            fn_800D47F0();
            // The slot's name: what was given, and when it was saved
            unk34[unk58].unk4[0] = '\0';
            if (unk4.fn_length() > 0) {
                strncpy(unk34[unk58].unk4, unk4.unk0, 0x7E);
                strcat(unk34[unk58].unk4, "\n");
            }
            Struct_8009C120 date;
            char text[0x80];
            fn_8009C120(&date);
            fn_8009C188(&date, lbl_804E57D8, text);
            strncat(unk34[unk58].unk4, text, 0x7F - strlen(unk34[unk58].unk4));
            unk34[unk58 + 1].unk0 = stream->fn_vt14();
            data = stream->unk1C;
            size = fn_800D47F0()->unk0;
            memcpy(unk30 + unk58 * size + 0x2000, data, stream->fn_vt14());
            if (card->fn_8006FD04(lbl_804E5780, unk30, 0x28000) == 0) {
                unk4C = 5;
            }
            break;
        }
        case 5:
            if (card->fn_vt30(reinterpret_cast<int*>(&info)) == 1) {
                if (info->unk4 == 0) {
                    unk40 = 6;
                } else {
                    fn_800D34BC(fn_result(info));
                }
            }
            break;
        }
        break;
    case 10: {
        // Loads the slot's save from the file
        stream = &fn_800D47F0()->unk8;
        stream->unk10 = 0;
        stream->unk14 = 0;
        Struct_800D49D8* save = fn_800D47F0();
        stream->fn_vt1C(unk30 + unk58 * save->unk0 + 0x2000, unk34[unk58 + 1].unk0);
        unk40 = 6;
        break;
    }
    case 6:
        // Done
        if (result == 1) {
            fn_800D3288(lbl_804E57AC, -1);
            fn_800D3310(unk3C == 3 ? Message_15 : Message_10);
        }
        if (activate) {
            fn_800D47F0()->fn_800D48AC(true);
            result = fn_800D3240();
        }
        break;
    case 0xB:
        // The card isn't formatted: try again, format it or go on without it
        if (result == 1) {
            fn_800D3288(lbl_804E57AC, unk50);
            fn_800D3310(unk54 == 0 ? Message_1E : Message_1F);
            fn_800D33E0(0, Message_2E);
            fn_800D33E0(1, Message_30);
            if (unk3C != 3) {
                fn_800D33E0(2, Message_07);
            }
        }
        if (activate) {
            if (unk50 == 0) {
                fn_800D3264();
            } else if (unk50 == 1) {
                unk40 = 0xC;
            } else {
                unk40 = 3;
            }
        }
        break;
    case 0xC:
        // Whether to format it
        if (result == 1) {
            unk50 = 1;
            fn_800D3288(lbl_804E57AC, unk50);
            fn_800D3310(unk54 == 0 ? Message_22 : Message_23);
            fn_800D33E0(0, Message_00);
            fn_800D33E0(1, Message_01);
        }
        if (activate) {
            if (unk50 == 1) {
                unk40 = 0xB;
            } else {
                unk40 = 0xD;
            }
        }
        break;
    case 0xD:
        // Formats it
        if (result == 1) {
            fn_800D3288(lbl_804E57A8, -1);
            fn_800D3310(unk54 == 0 ? Message_20 : Message_21);
        }
        switch (unk4C) {
        case 1:
            if (card->fn_vt18() == 0) {
                unk4C = 5;
            }
            break;
        case 5:
            if (card->fn_vt30(reinterpret_cast<int*>(&info)) == 1) {
                if (info->unk4 == 0) {
                    fn_800D3264();
                } else {
                    fn_800D34BC(fn_result(info));
                }
            }
            break;
        }
        break;
    case 0xE:
        // The file is broken: try again, delete it or go on without it
        if (result == 1) {
            fn_800D3288(lbl_804E57AC, unk50);
            fn_800D3310(unk54 == 0 ? Message_26 : Message_27);
            fn_800D33E0(0, Message_2E);
            fn_800D33E0(1, Message_31);
            if (unk3C != 3) {
                fn_800D33E0(2, Message_07);
            }
        }
        switch (unk4C) {
        case 1:
            if (activate) {
                if (unk50 == 0) {
                    fn_800D3264();
                } else if (unk50 == 1) {
                    result = 1;
                    fn_800D3288(lbl_804E57A8, -1);
                    fn_800D3310(unk54 == 0 ? Message_32 : Message_33);
                    card->fn_8006FDFC(lbl_804E5780);
                    unk4C = 5;
                } else {
                    unk40 = 3;
                }
            }
            break;
        case 5:
            if (card->fn_vt30(reinterpret_cast<int*>(&info)) == 1) {
                if (info->unk4 == 0 || info->unk4 == 8) {
                    fn_800D3264();
                } else {
                    fn_800D34BC(fn_result(info));
                }
            }
            break;
        }
        break;
    case -7:
    case -6:
    case -5:
    case -4:
    case -3:
    case -2:
    case -1:
        // An error: try again or go on without the card
        if (result == 1) {
            fn_800D3288(lbl_804E57AC, unk50);
            fn_800D3310(lbl_80386890[(-1 - unk40) * 2 + unk54]);
            fn_800D33E0(0, Message_2E);
            if (unk3C != 3) {
                fn_800D33E0(1, Message_07);
            }
        }
        if (activate) {
            if (unk50 == 0) {
                fn_800D3264();
            } else {
                unk40 = 3;
            }
        }
        break;
    }

    // The menu was left
    if (unk3C == 0 && unk30 != 0) {
        fn_80095A24(unk30);
        unk30 = 0;
    }
    return result;
}

// 0x800D3240
// Leaves the menu (the boot scan starts again from the first card slot next time)
int Struct_800D35A0::fn_800D3240() {
    if (unk3C == 1) {
        unk54 = 0;
    }
    unk3C = 0;
    return 3;
}

// 0x800D3264
// Goes to the state the page of the mode starts in
void Struct_800D35A0::fn_800D3264() {
    if (unk3C == 1) {
        unk40 = 1;
        return;
    }
    unk40 = 2;
}

// 0x800D3288
// Sets how the page can be used (and which widget is active, if there's one)
void Struct_800D35A0::fn_800D3288(const char* interactType, int active) {
    Struct_8009F0C0* page = unk38->fn_8009F144();
    if (page != 0) {
        page->fn_8009EFA8(lbl_804E5784);
        page->unk8.fn_8009EB7C(lbl_804E57A4, interactType);
        if (active >= 0) {
            page->unk8.fn_8009EB7C(lbl_804E57A0, lbl_8039AB50[active]);
        }
    }
}

// 0x800D3310
// Puts the message with the given number on the page
void Struct_800D35A0::fn_800D3310(int message) {
    fn_800D3348(fn_800D1E68(message));
}

// 0x800D3348
// Puts the message with the given id on the page (as the dialogue)
void Struct_800D35A0::fn_800D3348(const char* id) {
    Struct_8009F0C0* widget = unk38->fn_8009F144();
    if (widget != 0) {
        widget->fn_8009EFA8(lbl_804E5788);
        widget->unk8.fn_8009EB7C(lbl_804E57B4, lbl_804E57C8);
        widget->unk8.fn_8009EB7C(lbl_804E57B8, lbl_804E57CC);
        widget->unk8.fn_8009EB7C(lbl_804E57C4, id);
        widget->unk8.fn_8009EB7C(lbl_804E57BC, lbl_804E57D0);
        widget->unk8.fn_8009EB7C(lbl_804E57C0, lbl_804E57D4);
    }
}

// 0x800D33E0
// Puts the message with the given number in a numbered widget
void Struct_800D35A0::fn_800D33E0(int widget, int message) {
    fn_800D342C(widget, fn_800D1E68(message));
}

// 0x800D342C
// Puts text in a numbered widget
void Struct_800D35A0::fn_800D342C(int widget, const char* text) {
    Struct_8009F0C0* w = unk38->fn_8009F144();
    if (w != 0) {
        w->fn_8009EFA8(lbl_804E5788);
        w->unk8.fn_8009EB7C(lbl_804E57B4, lbl_8039AB50[widget]);
        w->unk8.fn_8009EB7C(lbl_804E57B8, lbl_804E57CC);
        w->unk8.fn_8009EB7C(lbl_804E57C4, text);
    }
}

// 0x800D34BC
// What the code of a result of the card says to do: go to another state
void Struct_800D35A0::fn_800D34BC(int code) {
    switch (code) {
    case 4:
        unk40 = -1;
        break;
    case 5:
        unk40 = 0xB;
        break;
    case 6:
        unk40 = -4;
        break;
    case 7:
        unk40 = -5;
        break;
    case 9:
        unk40 = 0xE;
        break;
    case 10:
        unk40 = -3;
        break;
    case 0xB:
        unk40 = -6;
        break;
    }
}

// 0x800D3534
bool Struct_800D35A0::fn_vt18() {
    return unk40 == 6;
}

// 0x800D3548
bool Struct_800D35A0::fn_vt1C() {
    switch (unk40) {
    case 1:
    case 4:
    case 0xD:
        return true;
    default:
        return false;
    }
}

// 0x800D3580
bool Struct_800D35A0::fn_vt20() {
    switch (unk40) {
    case 9:
        return true;
    default:
        return false;
    }
}

// 0x800D35A0
// Makes the memory card's menu
Struct_800D35A0* fn_800D35A0() {
    return new Struct_800D35A0;
}

// 0x800D3628
bool Struct_800D35A0::fn_vt24() {
    return true;
}
