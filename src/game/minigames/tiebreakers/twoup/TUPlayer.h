#ifndef GAME_TUPLAYER_H
#define GAME_TUPLAYER_H

#include "engine/objects/GameObject.h"
#include "game/players/PlayerObject.h"
#include "game/players/IThinkPlayer.h"

// Two Up: The player object (TUPlayer.cpp).
// The file name is made up (the original's isn't known), and so are the names.

// What a player object is made from
struct TUPlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;  // the name of the manager object
};

// A player object of the game, type GOT_TU_PLAYER; its think part is IThinkTUPlayer
class TUPlayer : public GenericPlayer {
public:
    TUPlayer(const GameObjectHandle& a_handle);
    virtual ~TUPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    virtual unsigned int GetType();

    /* 0x80 */ String m_managerName;
};

#endif
