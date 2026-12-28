#ifndef GAME_ITHINK_SEAHORSESTAMPEDE_PLAYER_H
#define GAME_ITHINK_SEAHORSESTAMPEDE_PLAYER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "game/players/IThinkPlayer.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/jail/seahorsestampede/IThink_SeaHorseStampede_Ball.h"
#include "game/system/GameObjectType.h"

// Seahorse Stampede: A player's think part (IThink_SeaHorseStampede_Player.cpp): what it's made
// from, what it keeps and the think part itself.
// The file name is made up (the original's isn't known), and so are the names in it; unknown things
// keep their address names.

class gmMachine;
class IMoveBiPed;

// The data a player's think part is made from (only what's read)
struct IThink_SeaHorseStampede_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_ballName;
    /* 0xC8 */ int m_team;
    /* 0xCC */ float m_radius;
    /* 0xD0 */ float m_reach;
    /* 0xD4 */ float m_catchAngle;  // the angles are in degrees
    /* 0xD8 */ float m_carrySpeedFactor;
    /* 0xDC */ float m_catchDelay;
    /* 0xE0 */ float m_passAngle;
    /* 0xE4 */ float m_tackleRange;
    /* 0xE8 */ float m_tackleAngle;
    /* 0xEC */ float m_shootAngle;
    /* 0xF0 */ float m_laneWidth;
    /* 0xF4 */ float m_minPassDistance;
    /* 0xF8 */ float m_shootDistance;
};

static inline void SetZero(Vector3* a_vector) {
    a_vector->x = 0.0f;
    a_vector->y = 0.0f;
    a_vector->z = 0.0f;
}
static inline void CopyVector(Vector3* a_out, const RwV3d& a_vector) {
    a_out->x = a_vector.x;
    a_out->y = a_vector.y;
    a_out->z = a_vector.z;
}

// The player's settings (from its data) and its start position
struct IThink_SeaHorseStampede_PlayerSettings {
    IThink_SeaHorseStampede_PlayerSettings() {
        m_ballName = 0;
        m_ball = 0;
        m_catchTimer = -1.0f;
        m_shotWindUpTime = 0.5f;
        m_liftGravity = -22.0f;
        m_startMatrix.SetIdentity();
    }

    void StartCatchDelay() { m_catchTimer = m_catchDelay; }

    /* 0x00 */ const char* m_ballName;
    /* 0x04 */ GameObjectHandle m_ball;
    /* 0x08 */ int m_team;                  // the goal it shoots at
    /* 0x0C */ float m_radius;
    /* 0x10 */ float m_reach;               // where it carries the ball
    /* 0x14 */ float m_catchCos;            // cosine of the angle it takes the ball within
    /* 0x18 */ float m_carrySpeedFactor;    // its speed with the ball
    /* 0x1C */ float m_catchDelay;
    /* 0x20 */ float m_catchTimer;          // while above 0 it can't take the ball
    /* 0x24 */ float m_passCos;
    /* 0x28 */ float m_tackleRange;
    /* 0x2C */ float m_tackleCos;
    /* 0x30 */ float m_shootCos;            // facing the goal this well, it shoots at once
    /* 0x34 */ float m_shotWindUpTime;
    /* 0x38 */ float m_liftGravity;         // of the ball while it's flicked up
    /* 0x40 */ RenderMatrix m_startMatrix;  // where it goes back to after a goal
};

// Winding up a shot: the ball is flicked up in front of the player as they turn to the goal
struct IThink_SeaHorseStampede_PlayerShot {
    IThink_SeaHorseStampede_PlayerShot() {
        m_step = 0;
        m_from.x = 0.0f;
        m_from.y = 0.0f;
        m_from.z = 0.0f;
        m_to.x = 0.0f;
        m_to.y = 0.0f;
        m_to.z = 0.0f;
        m_height = 0.0f;
        m_verticalSpeed = 0.0f;
        m_time = 0.0f;
    }

    /* 0x00 */ int m_step;
    /* 0x04 */ Vector3 m_from;              // the ball's arc
    /* 0x10 */ Vector3 m_to;
    /* 0x1C */ float m_height;
    /* 0x20 */ float m_verticalSpeed;
    /* 0x24 */ float m_time;
};

// A player's think part
class IThink_SeaHorseStampede_Player : public IThinkPlayer {
public:
    enum State { STATE_NORMAL, STATE_SCRIPTED, STATE_SHOOT };
    enum Anim {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,
        ANIM_TURN,
        ANIM_BUMP,
        ANIM_SCORE_GOAL_0,
        ANIM_SCORE_GOAL_1,
        ANIM_WIN,
        ANIM_DISSAPOINTED,  // the game's spelling
        ANIM_COUNT
    };
    // The data's curves, in its order (named after their files, crv_0045_*.crv)
    enum Curve { CURVE_PASS_SKILL, CURVE_RIDE_SKILL };

    IThink_SeaHorseStampede_Player();
    virtual ~IThink_SeaHorseStampede_Player();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x802A6B40
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    // NULL if it's gone
    GameObject* GetBall() const { return LookUpHandle(m_settings.m_ball); }

    void StartCatchDelay() { m_settings.StartCatchDelay(); }

    // Heads for the ball if nobody holds it
    bool GoForLooseBall() {
        GameObject* ball = GetBall();
        if (ball != 0 && ball->GetType() == GOT_SEA_HORSE_STAMPEDE_BALL &&
            static_cast<IThink_SeaHorseStampede_Ball*>(ball->m_think)->CountHolders() < 1) {
            CopyVector(&m_target, ball->m_frame->modelling.pos);
            m_targetSpeed = m_topSpeed;
            return true;
        }
        return false;
    }

    void SetState(int a_state);
    void Step(float a_dt);
    void UpdateNormal(float a_dt);
    bool PassBall();
    bool Tackle();
    void UpdateScripted(float a_dt);
    void UpdateShot(float a_dt);
    void AvoidPlayers();
    void UpdateComputer(float a_dt);
    void UpdateTeamPlay(GameObject* a_teamMate, IThink_SeaHorseStampede_Player* a_teamMateThink, float a_dt);
    void UpdateTeamPlayWithPadPlayer(GameObject* a_teamMate, IThink_SeaHorseStampede_Player* a_teamMateThink,
                                     float a_dt);
    void DropBall();
    void UpdateMoveAnims(IMoveBiPed* a_mover, IAnimate* a_animate);
    void MoveWithBall(float a_dt);

    /* 0x39C */ int m_state;  // State
    /* 0x3A0 */ IThink_SeaHorseStampede_PlayerSettings m_settings;
    /* 0x420 */ float m_speed;
    /* 0x424 */ float m_targetSpeed;
    /* 0x428 */ float m_shootBufferTime;    // getting the ball in this time shoots it
    /* 0x42C */ float m_shotSide;           // the stick's y when shoot was pressed
    /* 0x430 */ Vector3 m_target;           // a pad player's direction, a computer player's destination
    /* 0x43C */ Vector3 m_prevTarget;       // smooths a computer player's m_target
    /* 0x448 */ IThink_SeaHorseStampede_PlayerShot m_shot;
    /* 0x470 */ AnimControllerEntry m_anims[ANIM_COUNT];
    // Computer players:
    /* 0x620 */ float m_laneWidth;          // how clear a pass must be
    /* 0x624 */ float m_minPassDistance;
    /* 0x628 */ float m_shootDistance;      // from the goal, along x
    /* 0x62C */ float m_driftSide;          // 1 or -1: the side it weaves to
    /* 0x630 */ float m_driftAngle;         // its cosine's sign gives the side
    /* 0x634 */ float m_shootTimer;
    /* 0x638 */ float m_tackleTimer;
    /* 0x63C */ float m_turnSpeed;          // the mover's own
};

IThink_SeaHorseStampede_Player* CreateIThink_SeaHorseStampede_Player(GameObject* a_object,
                                                                     IThink_SeaHorseStampede_PlayerData* a_data);
void BindSeaHorseStampePlayerLib(gmMachine* a_machine);

#endif
