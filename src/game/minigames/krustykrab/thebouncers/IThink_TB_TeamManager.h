#ifndef GAME_ITHINK_TB_TEAMMANAGER_H
#define GAME_ITHINK_TB_TEAMMANAGER_H

// The Bouncers: A team manager's think part: it has its team's two players, object manager and row
// of squares, and runs them. Also the team managers' script functions. IThink_TB_TeamManager.cpp.
// The script parts of the gmf names are real; the other names are made up.

#include "engine/objects/GameObject.h"
#include "engine/util/ObjectArray.h"

class gmThread;
class IThink_TB_TeamManager;
class IThink_TB_ObjectManager;
class IThink_TB_Player;

IThink_TB_TeamManager* CreateIThink_TB_TeamManager(GameObject* a_object, ObjectData* a_data);

class IThink_TB_TeamManager : public IThink {
public:
    IThink_TB_TeamManager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_isSwapped = false;
        m_gameSpeedMultiplier = 1.0f;
        m_objectManager.m_value = 0;
        // (the first one twice; a handle starts out empty anyway)
        m_firstPlayer.m_value = 0;
        m_firstPlayer.m_value = 0;
    }
    virtual ~IThink_TB_TeamManager();
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_dt);

    // Calls the team manager's script, with up to two objects
    void CallScript(const String& a_name, GameObject* a_first, GameObject* a_second);
    GameObject* GetObjectManagerObject() const;
    IThink_TB_ObjectManager* GetObjectManager() const;
    // The first (0) or second player
    GameObject* GetPlayerObject(int a_index) const;
    IThink_TB_Player* GetPlayer(int a_index) const;
    void AddPlayer(GameObject* a_player);
    Vector3 GetSquarePos(int a_square);
    int GetSquareCount() const { return m_squares.m_size; }
    // Which player is on a square (-1 if neither)
    int FindPlayerOnSquare(int a_square) const;
    // Team 'a' rather than 'b'
    bool IsTeamA() const;
    // Takes the squares from their group, in order of x
    void FindSquares();

    /* 0x28 */ GameObjectHandle m_objectManager;
    /* 0x2C */ GameObjectHandle m_firstPlayer;
    /* 0x30 */ GameObjectHandle m_secondPlayer;
    /* 0x34 */ bool m_isSwapped;  // never read
    /* 0x38 */ float m_gameSpeedMultiplier;  // scales the packages' flight times
    /* 0x3C */ ObjectArray<GameObjectHandle> m_squares;
};

// qsort comparer of the squares by x, the other way round if g_tbSortBackwards is set
int CompareSquares(const void* a_left, const void* a_right);
extern bool g_tbSortBackwards;

// Named after their script functions (real); the gmf prefix is made up
int gmfTB_TeamManager_SetGameSpeedMultiplier(gmThread* a_thread);
void BindTBTeamManagerLib(gmMachine* a_machine);

#endif
