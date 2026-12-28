#ifndef GAME_ITHINK_SEAHORSESTAMPEDE_BALL_H
#define GAME_ITHINK_SEAHORSESTAMPEDE_BALL_H

#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IMove.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/ScriptedObject.h"
#include "gmThread.h"
#include "engine/scripts/ScriptThis.h"

// Seahorse Stampede: The ball (IThink_SeaHorseStampede_Ball.cpp), the think part of the ball's
// object, and what it keeps.
// The file name is made up (the original's isn't known). The script functions' names are real; the
// other names are made up; unknown things keep their address names.

class gmMachine;
class IMoveBiPed;

// A goal or goal trigger's matrix. That it's a class of its own is a guess from where its
// constructor is, after the last function of IThink_SeaHorseStampede_Ball.cpp
struct SeaHorseStampedeMatrix : public ClearedMatrix {
    SeaHorseStampedeMatrix();
    using ClearedMatrix::operator=;
};

// The data the ball's object is made from (only what's read)
struct IThink_SeaHorseStampede_BallData : public ScriptedObjectData {
    /* 0x78 */ float m_maxZ;       // the playing area's sides, for computer players
    /* 0x7C */ float m_minZ;
    /* 0x80 */ float m_radius;
    /* 0x84 */ float m_gravity;
    /* 0x88 */ float m_bounce;
    /* 0x8C */ float m_bounceLoss;
    /* 0x90 */ float m_friction;   // on the ground
    // Speeds (and upward speeds): knocked away by a bump, passed, a failed pass, shot
    /* 0x94 */ float m_kickSpeed;
    /* 0x98 */ float m_kickUpSpeed;
    /* 0x9C */ float m_passSpeed;
    /* 0xA0 */ float m_passUpSpeed;
    /* 0xA4 */ float m_looseSpeed;
    /* 0xA8 */ float m_looseUpSpeed;
    /* 0xAC */ float m_shotSpeed;
    /* 0xB0 */ float m_shotUpSpeed;
    /* 0xB4 */ const char* m_team0PostName0;
    /* 0xB8 */ const char* m_team0PostName1;
    /* 0xBC */ const char* m_team1PostName0;
    /* 0xC0 */ const char* m_team1PostName1;
    /* 0xC4 */ float unkC4;  // only copied to unk1D4
    /* 0xC8 */ const char* m_goalieName0;
    /* 0xCC */ const char* m_goalieName1;
    /* 0xD0 */ float m_goalieWaitTime;  // after going for the ball
    /* 0xD4 */ const char* m_goalTriggerName0;
    /* 0xD8 */ const char* m_goalTriggerName1;
};

// The players, the goals and the goalies
struct IThink_SeaHorseStampede_BallTeams {
    IThink_SeaHorseStampede_BallTeams() {
        m_playerCount = 0;
        m_isGoalScored = false;
        m_goalieTimer = 0.0f;
        m_noTouchTimes[0] = m_noTouchTimes[1] = m_noTouchTimes[2] = m_noTouchTimes[3] = -1.0f;
        m_isGoalieActive[0] = m_isGoalieActive[1] = true;
        m_isResettingPlayers = false;
        m_lastPlayer = 0;
    }

    /* 0x00 */ int m_playerCount;
    /* 0x04 */ GameObjectHandle m_players[4];
    /* 0x14 */ int m_playerTeams[4];
    /* 0x30 */ SeaHorseStampedeMatrix m_goals[2];      // goal k is the one team k scores into
    /* 0xB0 */ SeaHorseStampedeMatrix m_goalAreas[2];  // world to goal trigger space
    /* 0x130 */ Vector3 m_startPosition;              // where the ball started
    /* 0x13C */ GameObjectHandle m_goalies[2];
    /* 0x144 */ float m_goalieSpeeds[2];
    /* 0x14C */ float m_goalieTimer;                  // since a goalie last went for the ball
    /* 0x150 */ float m_noTouchTimes[4];              // while above 0 the player can't touch the ball
    /* 0x160 */ bool m_hasBall[4];
    /* 0x164 */ bool m_isGoalieActive[2];             // false once it has cleared the ball
    /* 0x166 */ bool m_isGoalScored;
    /* 0x167 */ bool m_isResettingPlayers;
    /* 0x168 */ GameObjectHandle m_lastPlayer;        // the last to hold, pass or shoot it
    /* 0x16C */ float m_kickSpeed;                    // of a bump
};

// How the ball is moving
struct IThink_SeaHorseStampede_BallMotion {
    IThink_SeaHorseStampede_BallMotion() {
        m_velocity = Vector3(0.0f, 0.0f, 0.0f);
        m_newVelocity = Vector3(0.0f, 0.0f, 0.0f);
        m_pushSum = Vector3(0.0f, 0.0f, 0.0f);
        m_pushCount = 0.0f;
        m_passTarget = 0;
        m_lastTeam = 0;
        m_isJustKicked = false;
        m_isSimulated = true;
        m_isShot = false;
        m_willBeScored = false;
    }

    /* 0x00 */ Vector3 m_velocity;
    /* 0x0C */ Vector3 m_newVelocity;          // replaces the velocity after this frame's move
    /* 0x18 */ Vector3 m_pushSum;              // this frame's pushes (and their count)
    /* 0x24 */ float m_pushCount;
    /* 0x28 */ GameObjectHandle m_passTarget;  // the player a pass is going to
    /* 0x2C */ int m_lastTeam;
    /* 0x30 */ bool m_isJustKicked;            // no pushes this frame
    /* 0x31 */ bool m_isSimulated;
    /* 0x32 */ bool m_isShot;
    /* 0x33 */ bool m_willBeScored;            // never set true
};

// The ball's think part: the ball, the goals, the goalies and who has the ball
class IThink_SeaHorseStampede_Ball : public IThink {
public:
    IThink_SeaHorseStampede_Ball() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {}
    virtual ~IThink_SeaHorseStampede_Ball();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    void RegisterWithBall(GameObject* a_player, int a_team);
    GameObject* GetTeamMate(GameObject* a_player, int a_team);
    void MoveBall(float a_dt);
    void CheckGoals(float a_dt);
    void UpdateGoalies(float a_dt);
    void KickAway(Vector3* a_from, float a_speed);
    void Push(Vector3* a_push);
    bool IsWithinReach(Vector3* a_position, float a_radius);
    void Pass(GameObject* a_player, int a_team, float a_minCos, float);
    void Shoot(float a_side, GameObject* a_player, int a_team);
    void SetHasBall(GameObject* a_player, bool a_hasBall);
    bool HasBall(GameObject* a_player);
    bool CanTouchBall(GameObject* a_player);
    int CountHolders();
    bool IsHeld();
    void SetTeam(GameObject* a_player, int a_team);
    int GetTeam(GameObject* a_player);
    bool IsPassTarget(GameObject* a_player);
    void GetGoalPosition(int a_goal, RwV3d* a_position);
    bool IsOpponentInWay(float a_width, int a_team, const Vector3* a_from, const Vector3* a_to, float* a_sideSum);
    void CallScriptInt(const char* a_name, int a_value);
    void CallScriptFloat(const char* a_name, float a_value);
    void CallScriptObject(const char* a_name, GameObject* a_other);
    void CallScriptObjectInt(const char* a_name, GameObject* a_other, int a_value);
    void CallScriptObjects(const char* a_name, GameObject* a_first, GameObject* a_second);

    // NULL if it's gone
    GameObject* GetGoalie(int a_team) const {
        GameObjectHandle handle = m_teams.m_goalies[a_team];
        return GetObject(handle);
    }

    // Also drops any pass, shot and pushes
    void StopBall() {
        m_motion.m_velocity = Vector3(0.0f, 0.0f, 0.0f);
        m_motion.m_passTarget = 0;
        m_motion.m_isShot = false;
        m_motion.m_willBeScored = false;
        m_motion.m_pushSum = Vector3(0.0f, 0.0f, 0.0f);
        m_motion.m_newVelocity = Vector3(0.0f, 0.0f, 0.0f);
    }

    /* 0x30 */ IThink_SeaHorseStampede_BallTeams m_teams;
    /* 0x1A0 */ float m_kickUpSpeed;
    /* 0x1A4 */ float m_passSpeed;
    /* 0x1A8 */ float m_passUpSpeed;
    /* 0x1AC */ float m_looseSpeed;
    /* 0x1B0 */ float m_looseUpSpeed;
    /* 0x1B4 */ float m_shotSpeed;
    /* 0x1B8 */ float m_shotUpSpeed;
    /* 0x1BC */ float m_maxZ;
    /* 0x1C0 */ float m_minZ;
    /* 0x1C4 */ const char* m_team0PostName0;
    /* 0x1C8 */ const char* m_team0PostName1;
    /* 0x1CC */ const char* m_team1PostName0;
    /* 0x1D0 */ const char* m_team1PostName1;
    /* 0x1D4 */ float unk1D4;  // only read by unused code
    /* 0x1D8 */ const char* m_goalieName0;
    /* 0x1DC */ const char* m_goalieName1;
    /* 0x1E0 */ float m_goalieWaitTime;
    /* 0x1E4 */ const char* m_goalTriggerName0;
    /* 0x1E8 */ const char* m_goalTriggerName1;
    /* 0x1EC */ int unk1EC;  // never used
    /* 0x1F0 */ float m_radius;
    /* 0x1F4 */ float m_gravity;
    /* 0x1F8 */ float m_bounce;
    /* 0x1FC */ float m_bounceLoss;
    /* 0x200 */ float m_friction;
    /* 0x204 */ IThink_SeaHorseStampede_BallMotion m_motion;
};

IThink* CreateIThink_SeaHorseStampede_Ball(GameObject* a_object, IThink_SeaHorseStampede_BallData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfSeaHorseStampede_ResetBall(gmThread* a_thread);
int gmfSeaHorseStampede_StartPlayerReset(gmThread* a_thread);
int gmfSeaHorseStampede_EndPlayerReset(gmThread* a_thread);
int gmfSeaHorseStampede_TipBall(gmThread* a_thread);
int gmfSeaHorseStampede_SuspendPhysics(gmThread* a_thread);
void BindSeaHorseStampedeLib(gmMachine* a_machine);

#endif
