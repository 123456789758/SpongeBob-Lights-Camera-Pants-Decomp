#ifndef GAME_TBPLAYER_H
#define GAME_TBPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/players/IThinkPlayer.h"
#include "engine/util/SharedString.h"

// The Bouncers: A player's object (type 103), a character carrying a tray. TBPlayer.cpp; its
// think part is in IThink_TB_Player.
// The names are made up.

// After the data every minigame player has
struct TBPlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_teamManagerName;
    /* 0xC8 */ int m_color;              // never used after being copied
    /* 0xCC */ const char* m_trayName;
    /* 0xD0 */ const char* m_trayBone;   // the bone that holds the tray
    /* 0xD4 */ float m_catchHeight;      // of the tray, above the player
    /* 0xD8 */ float unkD8;              // only copied to unk94
    /* 0xDC */ float m_moveTime;         // a hop to another square
    /* 0xE0 */ float m_moveStretch;
    /* 0xE4 */ float unkE4;              // only copied to unkA0
};

class TBPlayer : public GenericPlayer {
public:
    TBPlayer(const GameObjectHandle& a_handle);
    virtual ~TBPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    virtual unsigned int GetType();

    /* 0x80 */ String m_teamManagerName;
    /* 0x84 */ int m_color;
    /* 0x88 */ String m_trayName;
    /* 0x8C */ String m_trayBone;
    /* 0x90 */ float m_catchHeight;
    /* 0x94 */ float unk94;  // loaded from the level, never read
    /* 0x98 */ float m_moveTime;
    /* 0x9C */ float m_moveStretch;
    /* 0xA0 */ float unkA0;  // loaded from the level, never read
};

#endif
