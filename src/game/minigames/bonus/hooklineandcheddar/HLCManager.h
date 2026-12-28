#ifndef GAME_HLCMANAGER_H
#define GAME_HLCMANAGER_H

#include "engine/objects/ScriptedObject.h"
#include "engine/sound/SoundManager.h"
#include "engine/util/SharedString.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCLine.h"
#include "game/system/GameObjectType.h"

// Hook, Line & Cheddar: The line manager object (type 0x85, HLCManager.cpp) and its settings. Its
// think part is IThink_HLC_Manager.
// The file name is made up (the original's isn't known). The names are made up.

// What the line manager object is made from
struct HLCManagerData : public ScriptedObjectData {
    /* 0x78 */ const char* m_cameraName;
    /* 0x7C */ const char* m_cheeseLineNames;  // lists of object names, with commas
    /* 0x80 */ const char* m_safetyLineNames;
    /* 0x84 */ const char* m_goldLineNames;
    /* 0x88 */ float m_playAreaLeft;
    /* 0x8C */ float m_playAreaRight;
    /* 0x90 */ float m_playAreaTop;
    /* 0x94 */ float m_playAreaBottom;
    /* 0x98 */ float m_minDepth;
    /* 0x9C */ float m_maxDepth;
    /* 0xA0 */ Vector3 m_playerSize;
    /* 0xAC */ HLCLineRange m_safetyPauseTime;
    /* 0xB4 */ HLCLineRange m_safetyStartY;
    /* 0xBC */ float m_mineSinkSpeed;
    /* 0xC0 */ float m_mineStartHeight;
    /* 0xC4 */ float m_mineLeaveDepth;
    /* 0xC8 */ float m_mineHitRadius;
    /* 0xCC */ float m_mineBlastRadius;
};

// The line manager (type 0x85)
class HLCManager : public ScriptedObject {
public:
    HLCManager(const GameObjectHandle& a_handle);
    virtual ~HLCManager();
    virtual bool Init(World* world, ObjectData* data);
    virtual void OnLoaded();
    // 0x80276CDC
    virtual unsigned int GetType() {
        return GOT_HLC_MANAGER;
    }

    String GetRandomSafetyLineName();

    /* 0x70 */ String m_cameraName;
    // The objects to make lines from
    /* 0x74 */ StringArray m_cheeseLineNames;
    /* 0x84 */ StringArray m_safetyLineNames;
    /* 0x94 */ StringArray m_goldLineNames;
    // The play area's edges on the screen (0 to 1, from the top left)
    /* 0xA4 */ float m_playAreaLeft;
    /* 0xA8 */ float m_playAreaRight;
    /* 0xAC */ float m_playAreaTop;
    /* 0xB0 */ float m_playAreaBottom;
    // How far from the camera the lines are
    /* 0xB4 */ float m_minDepth;
    /* 0xB8 */ float m_maxDepth;
    /* 0xBC */ Vector3 m_playerSize;
    /* 0xC8 */ HLCLineRange m_safetyPauseTime;  // how long a safety line waits
    /* 0xD0 */ HLCLineRange m_safetyStartY;     // the screen height it comes from
    /* 0xD8 */ float m_mineSinkSpeed;
    /* 0xDC */ float m_mineStartHeight;  // above the play area
    /* 0xE0 */ float m_mineLeaveDepth;   // below the play area
    /* 0xE4 */ float m_mineHitRadius;    // a mine this near a player explodes
    /* 0xE8 */ float m_mineBlastRadius;  // and blows away the players this near
};

#endif
