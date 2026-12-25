// The file name is made up (the original's isn't known).
// The player object: the one with health and power between 0 and 1 and an inventory, which calls its
// script's OnDeath and OnRespawn, and the scripts' functions for it. The names are made up.
#include "game/players/unk_800B608C.h"
#include "game/system/unk_800CACC4.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "gmCallScript.h"
#include <new>

// The player object's health and power are kept between these limits
#pragma explicit_zero_data on
float lbl_804E56F0 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E56F4 = 1.0f;
float lbl_804E56F8 = 0.0f;
float lbl_804E56FC = 1.0f;

// 0x800B608C
// The player object: made as an object of type 2 with the player's flag, it starts with all its
// health and power, and nothing it can't be hurt by
Struct_800B608C::Struct_800B608C(const Struct_80026CAC& h, int type) : Struct_80027A14(h, type | 0x1000) {
    unk7C = 0;
    unk74 = 1.0f;
    unk78 = 1.0f;
    unk70 = false;
}

// 0x800B60EC
// Lets go of its inventory
Struct_800B608C::~Struct_800B608C() {
    if (unk7C != 0) {
        delete unk7C;
        unk7C = 0;
    }
}

// 0x800B6184
// Sets it up from its data, then fills its health and power
bool Struct_800B608C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk74 = 1.0f;
    unk78 = 1.0f;
    unk70 = false;
    return true;
}

// 0x800B61C8
// It's died: its script's OnDeath is called, or if it has no script it's put on the list of objects
// to free
void Struct_800B608C::fn_vt4C() {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject("OnDeath", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)this;
            gmCallScript::End();
        }
    } else {
        Struct_8005DF84* world = unk50;
        Struct_80026CAC h(this);
        if (world->unk100.fn_find(h) == -1) {
            world->unk100.fn_80009A94(h);
        }
    }
}

// 0x800B6494
// It's come back to life: its script's OnRespawn is called
void Struct_800B608C::fn_vt50() {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject("OnRespawn", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)this;
            gmCallScript::End();
        }
    }
}

// 0x800B66C0
// Adds d to its health (kept between 0 and 1): it dies when it reaches 0 and comes back when it's
// raised from 0. Nothing hurts it while unk70 is set. False when it's died.
bool Struct_800B608C::fn_vt54(float d) {
    if (d < 0.0f && unk70) {
        return true;
    }
    if (unk74 == 0.0f && d > 0.0f) {
        fn_vt50();
    }
    unk74 += d;
    unk74 = fn_clamp(unk74, lbl_804E56F0, lbl_804E56F4);
    if (unk74 == 0.0f && d < 0.0f) {
        fn_vt4C();
        return false;
    }
    return true;
}

// 0x800B67B8
// Adds d to its power (kept between 0 and 1): false when it's none
bool Struct_800B608C::fn_vt58(float d) {
    unk78 += d;
    unk78 = fn_clamp(unk78, lbl_804E56F8, lbl_804E56FC);
    return !(unk78 == 0.0f);
}

// Puts an item in the player's inventory (making it if it has none)
static inline bool fn_addItem(Struct_800B608C* player, const Struct_8009A2A8& name) {
    Struct_800CACC4* inventory;
    if (player->unk7C != 0) {
        inventory = player->unk7C;
    } else {
        inventory = player->unk7C = new Struct_800CACC4;
    }
    return inventory->fn_800CADB0(name);
}

// 0x800B6810
// HasInventory(): true if the object is a player
int fn_800B6810(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 0x1000)) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800B6874
// InventoryAdd(name): puts an item in the inventory (making it if the player has none)
int fn_800B6874(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (o != 0 && (o->unk54 & 0x1000)) {
        Struct_800B608C* player = static_cast<Struct_800B608C*>(o);
        if (fn_addItem(player, name)) {
            a_thread->PushInt(1);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800B69A0
// InventoryRemove(name): takes an item out
int fn_800B69A0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (o != 0 && (o->unk54 & 0x1000)) {
        Struct_800B608C* player = static_cast<Struct_800B608C*>(o);
        if (player->unk7C != 0) {
            player->unk7C->fn_800CAE7C(name);
            a_thread->PushInt(1);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6A7C
// InventoryRemoveAll(): empties the inventory
int fn_800B6A7C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 0x1000)) {
        Struct_800B608C* player = static_cast<Struct_800B608C*>(o);
        if (player->unk7C != 0) {
            player->unk7C->fn_800CAD74();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6AE4
// InventoryCount(name): how many of an item (-1 if none)
int fn_800B6AE4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (o != 0 && (o->unk54 & 0x1000)) {
        Struct_800B608C* player = static_cast<Struct_800B608C*>(o);
        if (player->unk7C != 0) {
            Struct_800CACC4_Value* item = player->unk7C->fn_800CAEDC(name);
            a_thread->PushInt(item != 0 ? item->unk4 : -1);
            return GM_OK;
        }
        a_thread->PushInt(-1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6C0C
// InventoryEnable(name, enable = 1): enables or disables an item
int fn_800B6C0C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_INT_PARAM(enable, 1, 1);
    if (o != 0 && (o->unk54 & 0x1000)) {
        Struct_800B608C* player = static_cast<Struct_800B608C*>(o);
        if (player->unk7C != 0) {
            Struct_800CACC4_Value* item = player->unk7C->fn_800CAEDC(name);
            if (item != 0) {
                item->unk9 = enable == 0;
                a_thread->PushInt(1);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6D2C
// InventoryIsEnabled(name): whether an item is enabled
int fn_800B6D2C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (o != 0 && (o->unk54 & 0x1000)) {
        Struct_800B608C* player = static_cast<Struct_800B608C*>(o);
        if (player->unk7C != 0) {
            Struct_800CACC4_Value* item = player->unk7C->fn_800CAEDC(name);
            if (item != 0 && !item->unk9) {
                a_thread->PushInt(1);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6E1C
// InventoryBeenUsed(name): whether an item has been used
int fn_800B6E1C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (o != 0 && (o->unk54 & 0x1000)) {
        Struct_800B608C* player = static_cast<Struct_800B608C*>(o);
        if (player->unk7C != 0) {
            Struct_800CACC4_Value* item = player->unk7C->fn_800CAEDC(name);
            if (item != 0 && item->unk8) {
                a_thread->PushInt(1);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6F0C
// AddHealth(amount)
int fn_800B6F0C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(amount, 0);
    if (o != 0 && (o->unk54 & 0x1000)) {
        static_cast<Struct_800B608C*>(o)->fn_vt54(amount);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6FE0
// AddPower(amount)
int fn_800B6FE0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(amount, 0);
    if (o != 0 && (o->unk54 & 0x1000)) {
        static_cast<Struct_800B608C*>(o)->fn_vt58(amount);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B70B4
// GetHealth(): its health
int fn_800B70B4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 0x1000)) {
        a_thread->PushFloat(static_cast<Struct_800B608C*>(o)->unk74);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B7124
// GetPower(): its power
int fn_800B7124(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && (o->unk54 & 0x1000)) {
        a_thread->PushFloat(static_cast<Struct_800B608C*>(o)->unk78);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// The player's script functions
gmFunctionEntry lbl_80396E20[] = {
    {"HasInventory", fn_800B6810},
    {"InventoryAdd", fn_800B6874},
    {"InventoryRemove", fn_800B69A0},
    {"InventoryRemoveAll", fn_800B6A7C},
    {"InventoryCount", fn_800B6AE4},
    {"InventoryEnable", fn_800B6C0C},
    {"InventoryIsEnabled", fn_800B6D2C},
    {"InventoryBeenUsed", fn_800B6E1C},
    {"AddHealth", fn_800B6F0C},
    {"AddPower", fn_800B6FE0},
    {"GetHealth", fn_800B70B4},
    {"GetPower", fn_800B7124},
};

// 0x800B7194
// Registers the functions for objects
void fn_800B7194(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_80396E20, sizeof(lbl_80396E20) / sizeof(lbl_80396E20[0]));
}
