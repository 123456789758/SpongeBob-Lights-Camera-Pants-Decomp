#ifndef GAME_RPSPLAYER_H
#define GAME_RPSPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/players/IThinkPlayer.h"
#include "engine/util/SharedString.h"
#include "game/system/GameObjectType.h"

// Rock, Paper, Scissors: The player object (RPSPlayer.cpp).
// The file name is made up (the original's isn't known), and so are the names.

// What a player object is made from
struct RPSPlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;  // the name of the manager object
    /* 0xC8 */ float m_botStrikeBeat;      // the beat a computer player strikes at
};

// A player object of the game, type GOT_RPS_PLAYER
class RPSPlayer : public GenericPlayer {
public:
    RPSPlayer(const GameObjectHandle& a_handle);
    virtual ~RPSPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x8021AF3C
    virtual unsigned int GetType() { return GOT_RPS_PLAYER; }

    /* 0x80 */ String m_managerName;
    /* 0x84 */ float m_botStrikeBeat;
};

#endif
