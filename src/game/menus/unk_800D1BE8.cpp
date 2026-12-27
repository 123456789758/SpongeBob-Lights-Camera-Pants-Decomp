// The file name is made up (the original's isn't known).
// The pages of the flash menus: a page of a flash movie, with the names of its texts and the ids of
// its messages. The names are made up.
#include "game/system/unk_800D1A88.h"
#include "game/system/unk_800CACC4.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/input/unk_80029550.h"
#include "engine/util/unk_8009C08C.h"
#include "engine/files/unk_8009EB0C.h"
#include "engine/memory/unk_8009597C.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "gmUserObject.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/system/unk_800D5EF0.h"

// 0x800D1BE8
Struct_800D1BE8::Struct_800D1BE8() {
    unk8 = 0;
    unkC[0] = '\0';
    unk1C = 0;
    unk20 = 0;
    unk24 = 0;
    unk2C = 0;
}

// 0x800D1C44
Struct_800D1BE8::~Struct_800D1BE8() {
}

// 0x800D1CB4
int Struct_800D1BE8::fn_vt10(Struct_8009F0C0** e) {
    unk1C = *e;
    unk20 = unk1C->fn_8009F040("Output");
    if (unk20 == 0) {
        unk20 = unk1C->fn_8009F144();
        unk20->fn_8009EFA8("Output");
    }
    unk24 = unk1C->fn_8009F040("Input");
    if (unk24 == 0) {
        unk24 = unk1C->fn_8009F144();
        unk24->fn_8009EFA8("Input");
    }
    Struct_8009F0C0* widget = unk24->fn_8009F040("Widget");
    if (widget != 0) {
        unk28 = widget->unk8.fn_8009EB0C("Name");
    } else {
        unk28.fn_8009A2FC();
    }
    Struct_8009F0C0* command = unk24->fn_8009F040("Command");
    unk2C = 0;
    if (command != 0) {
        const char* type = command->unk8.fn_8009EB0C("Type");
        if (stricmp(type, "Activate") == 0) {
            unk2C = 1;
        } else if (stricmp(type, "Cancel") == 0) {
            unk2C = 2;
        }
    }
    unk20->fn_8009ECC4();
    unk20 = unk1C->fn_8009F144();
    unk20->fn_8009EFA8("Output");
    return 2;
}

// 0x800D1E60
void Struct_800D1BE8::fn_800D1E60(const unsigned int* ids) {
    unk8 = ids;
}

// Not in the game (the linker stripped it): its strings come before fn_800D1E68's "%d-%d" in the pool.
// What it did is a guess: adds a page's text to the output.
void fn_writeText(Struct_8009F0C0* output, int page, int id, const char* widget) {
    char number[16];
    sprintf(number, "%d", page);
    output->unk8.fn_8009EB7C("Page", number);
    output->unk8.fn_8009EB7C("InteractType", "Text");
    Struct_8009F0C0* string = output->fn_8009F144();
    string->fn_8009EFA8("String");
    if (id >= 0) {
        string->unk8.fn_8009EB7C("StringType", "id");
        string->unk8.fn_8009EB7C("IsInteractable", number);
    } else {
        string->unk8.fn_8009EB7C("StringType", "raw");
    }
    output->unk8.fn_8009EB7C("ActiveWidget", widget);
}

// 0x800D1E68
const char* Struct_800D1BE8::fn_800D1E68(int i) {
    unsigned int id = unk8[i];
    sprintf(unkC, "%d-%d", id >> 16, id & 0xFFFF);
    return unkC;
}

// 0x800D1EC0
bool Struct_800D1BE8::fn_vt24() {
    return true;
}

// 0x800D1EC8
bool Struct_800D1BE8::fn_vt28() {
    return false;
}

// 0x800D1ED0
bool Struct_800D1BE8::fn_vt2C() {
    return true;
}
