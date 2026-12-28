#ifndef GAME_PLAYEROBJECT_H
#define GAME_PLAYEROBJECT_H

// The file name is made up (the original's isn't known).
// The player object types. The names are made up; unknown things keep their address names.

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

class Inventory;

// The base of the players' objects: health and power from 0 to 1, and an inventory
class PlayerObject : public ScriptedObject {
public:
    PlayerObject(const GameObjectHandle& a_handle, int a_type);
    virtual ~PlayerObject();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x800B71C4
    virtual unsigned int GetType() { return GOT_PLAYER_OBJECT; }
    // Call the script's OnDeath and OnRespawn
    virtual void Die();
    virtual void Respawn();
    // False once it dies, or once the power is gone
    virtual bool AddHealth(float a_amount);
    virtual bool AddPower(float a_amount);

    /* 0x70 */ bool m_isInvulnerable;
    /* 0x74 */ float m_health;  // 0 when dead
    /* 0x78 */ float m_power;
    /* 0x7C */ Inventory* m_inventory;
};

// The player object type the minigames' players derive from (type 0x22)
class GenericPlayer : public PlayerObject {
public:
    GenericPlayer(const GameObjectHandle& a_handle, int a_type);
    virtual ~GenericPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x800B7684
    virtual unsigned int GetType() {
        return GOT_GENERIC_PLAYER;
    }
    virtual void Die();
    virtual void Respawn();
    virtual bool AddHealth(float a_amount);
    virtual bool AddPower(float a_amount);
    // Makes its think part if the data is of its type
    virtual void CreateThink(ObjectData* a_data);
    // Gives the blender the think part's animation set
    void LoadAnimationSet();
};

void BindPlayerObjectLib(gmMachine* a_machine);

#endif
