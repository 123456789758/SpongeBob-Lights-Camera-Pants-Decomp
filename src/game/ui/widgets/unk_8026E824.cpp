// The file name is made up (the original's isn't known).
// Stopping one of the widgets' effects. The names are made up.
#include "game/ui/widgets/unk_8026E824.h"

// 0x8026E824
// Takes an effect off its widget's list and deletes it
extern "C" void fn_8026E824(Struct_801EB0E0* effect)
{
    if (effect->unk0 != 0) {
        effect->unk0->unk4 = effect->unk4;
        effect->unk4->unk0 = effect->unk0;
    }
    delete effect;
}
