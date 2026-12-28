#ifndef GAME_ITHINK_HLC_MANAGER_H
#define GAME_ITHINK_HLC_MANAGER_H

#include "game/minigames/bonus/hooklineandcheddar/HLCLine.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCManager.h"
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCLine.h"
#include "engine/physics/Transform.h"
#include "engine/math/Origin.h"

// Hook, Line & Cheddar: The manager's think part (IThink_HLC_Manager.cpp): it keeps the players,
// the lines and the sea mines (inner tubes on screen), and works out who meets what.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up.

class gmMachine;
class gmThread;

class IThink_HLC_Manager : public IThink {
public:
    IThink_HLC_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_topLeft = g_origin;
        m_bottomRight = g_origin;
        m_lastSafetyX = 0.0f;
        m_lastMineLane = -1;
        m_camera.m_value = 0;
    }
    virtual ~IThink_HLC_Manager();
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float dt);

    HLCManager* GetManagerObject() { return static_cast<HLCManager*>(IComponent::m_owner); }

    // Calls a script function with up to two objects
    void CallScript(IScript* a_script, const String& a_name, GameObject* a_first,
                    GameObject* a_second);
    IThinkHLCPlayer* GetPlayer(int a_index);
    IThinkHLCLine* GetLine(int a_index);
    void AddPlayer(GameObject* a_player);
    int GetPlayerCount();
    void AddLine(GameObject* a_line);
    void RemoveLine(GameObject* a_line);
    // Between points on the screen ((0, 0) its top left, (1, 1) its bottom right) and in the world
    Vector3 ScreenToWorld(float a_depth, const Vector3& a_point);
    Vector3 WorldToScreen(const Vector3& a_point);
    // The point swayed at a time
    Vector3 AddSway(float a_time, const Vector3& a_point, const HLCLineWobble* a_wobble);
    // Keeps a mover's position inside the play area (stopping it where it hits)
    Vector3 KeepInPlayArea(const Vector3& a_position, const Vector3& a_offset, bool a_useSize,
                           Vector3* a_velocity, bool a_noBottom, bool a_noTop);
    // Whether something of this width and height at the point sticks out of the play area
    bool IsOutsidePlayArea(const Vector3& a_point, const Vector2f& a_size);
    void UpdatePlayArea();
    Vector3 GetTopLeft();
    Vector3 GetBottomRight();
    // A sea mine explodes
    void SeaMineExplosion(GameObject* a_mine);
    int GetMineCount();
    Vector3 GetMinePosition(int a_index);
    // The lanes the mines come down
    int GetLaneCount();
    float GetLaneX(int a_lane);
    // Drops a sea mine into a_lane (if a_mode is 1), else into a random one
    inline void AddMine(GameObject* a_mine, int a_mode, int a_lane);
    // Each step's work
    void UpdatePlayersAndLines();
    void RespawnFallenPlayers();  // the ones that fell off the screen
    void KeepSafetyLines();       // keeps two coming
    void UpdateMines(float dt);
    void UpdateAI();
    // Random targets for a computer player
    GameObjectHandle PickTargetPlayer(IThinkHLCPlayer* a_player);
    GameObjectHandle PickSwimTarget(IThinkHLCPlayer* a_player);
    // Makes a safety line, giving its object and part (either pointer may be NULL)
    bool CreateSafetyLine(GameObject** a_object, IThinkHLCLine** a_part);
    // A line whose cheese is within a_radius of the point (NULL if none)
    IThinkHLCLine* FindCheeseLine(float a_radius, const Vector3& a_point);

    /* 0x28 */ Array<GameObjectHandle> m_players;
    /* 0x38 */ Array<GameObjectHandle> m_lines;
    /* 0x48 */ Array<GameObjectHandle> m_mines;
    /* 0x58 */ GameObjectHandle m_camera;
    // The play area's corners in the world
    /* 0x5C */ Vector3 m_topLeft;
    /* 0x68 */ Vector3 m_bottomRight;
    /* 0x74 */ float m_lastSafetyX;  // on the screen: where the last safety line was sent
    /* 0x78 */ int m_lastMineLane;
};

// Makes the manager's think part
IThink* CreateIThink_HLC_Manager(GameObject* a_object, ObjectData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfHLC_Manager_AttachPlayerToLine(gmThread* a_thread);
int gmfHLC_Manager_RegisterSeaMine(gmThread* a_thread);
void BindHLCManagerLib(gmMachine* a_machine);

#endif
