#ifndef GAME_FSPLAYER_H
#define GAME_FSPLAYER_H

#include "engine/util/SharedString.h"
#include "game/players/IThinkPlayer.h"
#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Flingin' & Swingin': The player object (type 0x44) and its data.
// The file name is made up (the original's isn't known). The names are made up.

struct FSPlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;  // the hold manager
    /* 0xC8 */ const char* m_connectionName;
    /* 0xCC */ int m_connectionIndex;  // which end of the connection, 0 or 1
    /* 0xD0 */ const char* m_swooshName;
    // The colour of the swoosh and the swish
    /* 0xD4 */ float m_trailRed;
    /* 0xD8 */ float m_trailGreen;
    /* 0xDC */ float m_trailBlue;
    /* 0xE0 */ const char* m_brakeEffectName;
    // New holds in a row before a computer player stops to think (by difficulty), and for how long
    /* 0xE4 */ int m_minHoldsToContemplate;
    /* 0xE8 */ int m_maxHoldsToContemplate;
    /* 0xEC */ float m_minContemplateTime;
    /* 0xF0 */ float m_maxContemplateTime;
    /* 0xF4 */ const char* m_cursorName;  // marks the hold a computer partner is sent to
    /* 0xF8 */ const char* m_shadowName;
    /* 0xFC */ const char* m_swishName;  // the trail in the air
};

class FSPlayer : public GenericPlayer {
public:
    FSPlayer(const GameObjectHandle& a_handle);
    virtual ~FSPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x8013A2C8
    virtual unsigned int GetType() { return GOT_FS_PLAYER; }

    // See FSPlayerData
    /* 0x80 */ String m_managerName;
    /* 0x84 */ String m_connectionName;
    /* 0x88 */ int m_connectionIndex;
    /* 0x8C */ const char* m_swooshName;
    /* 0x90 */ float m_trailRed;
    /* 0x94 */ float m_trailGreen;
    /* 0x98 */ float m_trailBlue;
    /* 0x9C */ const char* m_brakeEffectName;
    /* 0xA0 */ int m_minHoldsToContemplate;
    /* 0xA4 */ int m_maxHoldsToContemplate;
    /* 0xA8 */ float m_minContemplateTime;
    /* 0xAC */ float m_maxContemplateTime;
    /* 0xB0 */ String m_cursorName;
    /* 0xB4 */ String m_shadowName;
    /* 0xB8 */ String m_swishName;
};

#endif
