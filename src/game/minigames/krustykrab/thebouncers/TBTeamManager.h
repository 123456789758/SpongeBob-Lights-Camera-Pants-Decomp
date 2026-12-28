#ifndef GAME_TBTEAMMANAGER_H
#define GAME_TBTEAMMANAGER_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

class IThink_TB_TeamManager;

// The Bouncers: A team manager's object (type 0x68): one per team, with the team's object manager
// and squares. TBTeamManager.cpp; its think part is in IThink_TB_TeamManager.
// The names are made up.

class TBTeamManager : public ScriptedObject {
public:
    TBTeamManager(const GameObjectHandle& a_handle);
    virtual ~TBTeamManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x801DFF04
    virtual unsigned int GetType() { return GOT_TB_TEAM_MANAGER; }

    /* 0x70 */ String m_objectManagerName;
    /* 0x74 */ String m_squareGroupName;
    /* 0x78 */ bool m_sortBackwards;  // the squares are counted from the highest x
};

struct TBTeamManagerData : public ScriptedObjectData {
    /* 0x78 */ const char* m_objectManagerName;
    /* 0x7C */ const char* m_squareGroupName;
    /* 0x80 */ int m_sortBackwards;
};

#endif
