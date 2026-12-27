// The file name is made up (the original's isn't known).
// The base of the objects' parts that are updated while in a room (on one of the world's lists),
// and the scripts' "IThinkMessage" that hands a name and a value to the object's camera mode. The
// names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "gmThread.h"
#include "gmMachine.h"

// 0x8004CD88
Struct_8002CE84::Struct_8002CE84(Struct_80021F3C* o, unsigned int rooms, int x) : Struct_80023F8C(o) {
    Struct_80008A8C::unk4 = 0;
    Struct_80008A8C::unk0 = 0;
    unk20 = x;
    unk24 = rooms;
    Struct_8002CE84_Base::unk4 = 0;
    Struct_8002CE84_Base::unk0 = 0;
    unk1C = 0;
}

// 0x8004CDDC
// Takes it off the world's list it's on
Struct_8002CE84::~Struct_8002CE84() {
    if (Struct_80008A8C::unk0 != 0) {
        Struct_80008A8C::unk0->unk4 = Struct_80008A8C::unk4;
        Struct_80008A8C::unk4->unk0 = Struct_80008A8C::unk0;
    }
}

// 0x8004CE64
// Hands a name and a value to the object's camera mode
int fn_8004CE64(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8002CE84* mode = o->unk34;
        if (mode != 0) {
            GM_CHECK_STRING_PARAM(name, 0);
            GM_CHECK_STRING_PARAM(value, 1);
            int ok = mode->fn_vt38(name, value);
            if (ok) {
                a_thread->PushInt(ok);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_804E5550[] = {
    {"IThinkMessage", fn_8004CE64},
};

// 0x8004CF50
void fn_8004CF50(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_804E5550, 1);
}
