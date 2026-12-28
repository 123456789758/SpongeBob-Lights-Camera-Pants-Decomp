// The file name is made up (the original's isn't known).
// PlayerObject: health, power and an inventory, the script's OnDeath and OnRespawn, and the
// script functions for them.
// The script functions' and events' names are real (the gmf prefix is made up); the other names
// are made up.
#include "game/players/PlayerObject.h"
#include "game/system/Inventory.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include <new>

// Limits of health and power
#pragma explicit_zero_data on
float g_minPlayerHealth = 0.0f;
float g_maxPlayerHealth = 1.0f;
float g_minPlayerPower = 0.0f;
float g_maxPlayerPower = 1.0f;
#pragma explicit_zero_data off

// 0x800B608C
PlayerObject::PlayerObject(const GameObjectHandle& a_handle, int a_type)
    : ScriptedObject(a_handle, a_type | TYPE_FLAG_PLAYER_OBJECT) {
    m_inventory = 0;
    m_health = 1.0f;
    m_power = 1.0f;
    m_isInvulnerable = false;
}

// 0x800B60EC
PlayerObject::~PlayerObject() {
    if (m_inventory != 0) {
        delete m_inventory;
        m_inventory = 0;
    }
}

// 0x800B6184
// Starts with full health and power
bool PlayerObject::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_health = 1.0f;
    m_power = 1.0f;
    m_isInvulnerable = false;
    return true;
}

// 0x800B61C8
// Without a script the object is just destroyed
void PlayerObject::Die() {
    IScript* script = m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject("OnDeath", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)this;
            gmCallScript::End();
        }
    } else {
        World* world = m_world;
        GameObjectHandle handle(this);
        if (world->m_destroyQueue.Find(handle) == -1) {
            world->m_destroyQueue.Add(handle);
        }
    }
}

// 0x800B6494
void PlayerObject::Respawn() {
    IScript* script = m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject("OnRespawn", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)this;
            gmCallScript::End();
        }
    }
}

// 0x800B66C0
// It dies when health reaches 0 and respawns when raised from 0; damage does nothing while it's
// invulnerable
bool PlayerObject::AddHealth(float a_amount) {
    if (a_amount < 0.0f && m_isInvulnerable) {
        return true;
    }
    if (m_health == 0.0f && a_amount > 0.0f) {
        Respawn();
    }
    m_health += a_amount;
    m_health = Clamp(m_health, g_minPlayerHealth, g_maxPlayerHealth);
    if (m_health == 0.0f && a_amount < 0.0f) {
        Die();
        return false;
    }
    return true;
}

// 0x800B67B8
bool PlayerObject::AddPower(float a_amount) {
    m_power += a_amount;
    m_power = Clamp(m_power, g_minPlayerPower, g_maxPlayerPower);
    return !(m_power == 0.0f);
}

// Makes the inventory on first use
static inline bool AddInventoryItem(PlayerObject* a_player, const String& a_name) {
    Inventory* inventory;
    if (a_player->m_inventory != 0) {
        inventory = a_player->m_inventory;
    } else {
        inventory = a_player->m_inventory = new Inventory;
    }
    return inventory->InventoryAdd(a_name);
}

// 0x800B6810
// HasInventory(): 1 if the object is a player
int gmfPlayerHasInventory(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800B6874
// InventoryAdd(name)
int gmfPlayerInventoryAdd(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        PlayerObject* player = static_cast<PlayerObject*>(object);
        if (AddInventoryItem(player, name)) {
            a_thread->PushInt(1);
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800B69A0
// InventoryRemove(name)
int gmfPlayerInventoryRemove(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        PlayerObject* player = static_cast<PlayerObject*>(object);
        if (player->m_inventory != 0) {
            player->m_inventory->InventoryRemove(name);
            a_thread->PushInt(1);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6A7C
// InventoryRemoveAll()
int gmfPlayerInventoryRemoveAll(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        PlayerObject* player = static_cast<PlayerObject*>(object);
        if (player->m_inventory != 0) {
            player->m_inventory->InventoryRemoveAll();
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6AE4
// InventoryCount(name): -1 if it has none
int gmfPlayerInventoryCount(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        PlayerObject* player = static_cast<PlayerObject*>(object);
        if (player->m_inventory != 0) {
            InventoryItem* item = player->m_inventory->InventoryFind(name);
            a_thread->PushInt(item != 0 ? item->m_count : -1);
            return GM_OK;
        }
        a_thread->PushInt(-1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6C0C
// InventoryEnable(name, enable = 1)
int gmfPlayerInventoryEnable(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_INT_PARAM(enable, 1, 1);
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        PlayerObject* player = static_cast<PlayerObject*>(object);
        if (player->m_inventory != 0) {
            InventoryItem* item = player->m_inventory->InventoryFind(name);
            if (item != 0) {
                item->m_isDisabled = enable == 0;
                a_thread->PushInt(1);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6D2C
// InventoryIsEnabled(name)
int gmfPlayerInventoryIsEnabled(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        PlayerObject* player = static_cast<PlayerObject*>(object);
        if (player->m_inventory != 0) {
            InventoryItem* item = player->m_inventory->InventoryFind(name);
            if (item != 0 && !item->m_isDisabled) {
                a_thread->PushInt(1);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6E1C
// InventoryBeenUsed(name)
int gmfPlayerInventoryBeenUsed(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        PlayerObject* player = static_cast<PlayerObject*>(object);
        if (player->m_inventory != 0) {
            InventoryItem* item = player->m_inventory->InventoryFind(name);
            if (item != 0 && item->m_isUsed) {
                a_thread->PushInt(1);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6F0C
// AddHealth(amount)
int gmfPlayerAddHealth(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(amount, 0);
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        static_cast<PlayerObject*>(object)->AddHealth(amount);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B6FE0
// AddPower(amount)
int gmfPlayerAddPower(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(amount, 0);
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        static_cast<PlayerObject*>(object)->AddPower(amount);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B70B4
// GetHealth()
int gmfPlayerGetHealth(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        a_thread->PushFloat(static_cast<PlayerObject*>(object)->m_health);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800B7124
// GetPower()
int gmfPlayerGetPower(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && (object->m_typeFlags & TYPE_FLAG_PLAYER_OBJECT)) {
        a_thread->PushFloat(static_cast<PlayerObject*>(object)->m_power);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_playerObjectLib[] = {
    {"HasInventory", gmfPlayerHasInventory},
    {"InventoryAdd", gmfPlayerInventoryAdd},
    {"InventoryRemove", gmfPlayerInventoryRemove},
    {"InventoryRemoveAll", gmfPlayerInventoryRemoveAll},
    {"InventoryCount", gmfPlayerInventoryCount},
    {"InventoryEnable", gmfPlayerInventoryEnable},
    {"InventoryIsEnabled", gmfPlayerInventoryIsEnabled},
    {"InventoryBeenUsed", gmfPlayerInventoryBeenUsed},
    {"AddHealth", gmfPlayerAddHealth},
    {"AddPower", gmfPlayerAddPower},
    {"GetHealth", gmfPlayerGetHealth},
    {"GetPower", gmfPlayerGetPower},
};

// 0x800B7194
void BindPlayerObjectLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_playerObjectLib, ARRAY_SIZE(s_playerObjectLib));
}
