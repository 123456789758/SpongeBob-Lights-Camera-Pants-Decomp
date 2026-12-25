// The file name is made up (the original's isn't known).
// The handles objects are looked up by: each object gets a slot, and a handle is the slot plus the
// slot's generation, which goes up when the object is freed so old handles find nothing. Freed
// slots are kept on a list to be used again. Also what makes the objects of each type. The names
// are made up.
// NON-MATCHING: 1 of 12 functions still differs (it has a note).
#include "engine/objects/unk_80021BB0.h"
#include "engine/util/unk_8001FEB4.h"

// An object (used by unk_80054EDC.cpp and the world)
Struct_80021F3C* lbl_804E6798;
// Never used
int lbl_804E679C;
// How many objects have handles
static int lbl_804E67A0;
// The first free slot (0 for none: slot 0 is never handed out)
static unsigned int lbl_804E67A4;

Struct_80009A94<Struct_80026ADC> lbl_803ABC94;
// What makes the objects of each type
static Struct_8001FEB4<Struct_80021628*> lbl_803ABCB0;

void fn_80026ADC() {
    lbl_803ABC94.fn_resize(1);
    lbl_803ABC94.unk0[0].unk0 = 0;
    lbl_803ABC94.unk0[0].unk4 = 0;
    lbl_803ABC94.unk0[0].unk6 = 0;
    lbl_804E67A4 = 0;
    lbl_803ABCB0.fn_800218DC(0);
    lbl_803ABCB0.unkC = 0x40;
}

void fn_80026B68() {
    for (unsigned int i = 0; i < lbl_803ABCB0.unk4; i++) {
        if (lbl_803ABCB0.unk0[i] != 0) {
            delete lbl_803ABCB0.unk0[i];
            lbl_803ABCB0.unk0[i] = 0;
        }
    }
    lbl_803ABC94.fn_clear();
    lbl_803ABCB0.fn_8001FE08();
}

bool fn_80026C30(int type, Struct_80021628* maker) {
    if (type >= lbl_803ABCB0.unk4) {
        lbl_803ABCB0.fn_800218DC(type + 1);
    }
    if (lbl_803ABCB0.unk0[type] != 0) {
        return false;
    }
    lbl_803ABCB0.unk0[type] = maker;
    return true;
}

Struct_80021F3C* fn_80026CAC(unsigned int type) {
    if (type >= lbl_803ABCB0.unk4 || lbl_803ABCB0.unk0[type] == 0) {
        return 0;
    }
    // A free slot (a new one if none are)
    Struct_80026CAC h;
    unsigned int index;
    Struct_80026ADC* slot;
    if (lbl_804E67A4 == 0) {
        index = lbl_803ABC94.unk4;
        slot = &lbl_803ABC94.fn_add();
        slot->unk4 = 0;
        slot->unk6 = 0;
    } else {
        index = lbl_804E67A4;
        Struct_80026ADC& freed = lbl_803ABC94.unk0[index];
        lbl_804E67A4 = freed.unk6;
        freed.unk6 = 0;
        slot = &freed;
    }
    unsigned short generation = slot->unk4;
    h.unk0s.unk2 = index;
    h.unk0s.unk0 = generation;
    Struct_80021F3C* o = lbl_803ABCB0.unk0[type]->fn_vt08(h);
    if (o == 0) {
        // The slot goes back on the free list
        slot->unk6 = lbl_804E67A4;
        lbl_804E67A4 = index;
    } else {
        slot->unk0 = o;
        lbl_804E67A0++;
    }
    return o;
}

void fn_80026E04(Struct_80021F3C* o) {
    // NON-MATCHING: the original works the slot out again after the lookup instead of reusing it.
    if (fn_getObject(o->unk58) == 0) {
        return;
    }
    Struct_80026ADC& slot = lbl_803ABC94.unk0[o->unk58.unk0s.unk2];
    slot.unk4++;
    slot.unk6 = lbl_804E67A4;
    lbl_804E67A4 = o->unk58.unk0s.unk2;
    lbl_804E67A0--;
}
