#ifndef GAME_LSBOT_H
#define GAME_LSBOT_H

// Loot Scootin': The computer player: it steers a player's character when no pad does (LSBot.cpp).
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

#include "engine/objects/ScriptedObject.h"

class IThink_LSPlayer;
class LSPlayer;

// The computer player's goal
enum LSBotGoal {
    LS_BOT_NO_GOAL,
    LS_BOT_COLLECT,  // load ingots
    LS_BOT_RETURN,   // take them to the chest
};

// What it's getting out of the way of
enum LSBotDanger {
    LS_BOT_NO_DANGER,
    LS_BOT_DUTCHMAN,
    LS_BOT_CANNONBALL,
};

// The buttons it presses
enum LSBotButton {
    LS_BOT_PRESS_LOAD = 1,
    LS_BOT_PRESS_UNLOAD = 2,
};

// The kinds of decision it makes, each with its own timer
enum LSBotDecisionKind {
    LS_BOT_DECIDE_DODGE,
    LS_BOT_DECIDE_LOAD_POINT,
    LS_BOT_DECIDE_BALANCE,
    LS_BOT_DECIDE_COUNT,
};

struct LSBotDecision {
    LSBotDecision();

    /* 0x00 */ float m_lastTrueTime;
    /* 0x04 */ int m_halfPeriod;  // the half of its period it was last made in
    /* 0x08 */ bool m_isTrue;
};

class LSBot {
public:
    LSBot();
    virtual ~LSBot();

    void Start();
    void Update(float a_dt);
    GameObject* GetPlayerGameObject() const;
    IThink_LSPlayer* GetPlayerThink() const;
    float GetSpeed() const;
    const Vector3* GetDirection() const;
    bool ShouldAvoidWalls() const;
    // Makes one of two players that bump into each other give way
    void HandleBump();
    float GetTimeSinceYield() const;
    void YieldTo(LSBot* a_other);
    bool IsYielding() const;
    void Think(float a_dt);
    // Moves to keep the stack up; true if it's balancing
    bool Balance(float a_dt);
    void PickFirstGoal();
    void ReturnToChest(float a_dt);
    void CollectIngots(float a_dt);
    void HeadForChest();
    void HeadTowards(const Vector3* a_point);
    void PressLoad();
    void PressUnload();
    const RwV3d* GetPosition() const;
    void LookForDanger(float a_dt);
    bool DodgeCannonball(const GameObject* a_cannonball);
    bool DodgeDutchman(GameObject* a_dutchman);
    void KeepDodgeInBounds();
    float GetRadius() const;
    Vector3 GetChestPoint() const;
    bool IsInLoadZone() const;
    // A place to load the next ingot, on one side of the deck or the other
    Vector3 PickLoadPoint();
    // A place between two x positions, away from the other players
    Vector3 PickFreePoint(float a_minX, float a_maxX);
    bool IsPlayerNear(const Vector3* a_point, float a_range);
    void SetGoal(int a_goal);
    bool RollSkillCheck() const;
    // a_choice, or the opposite if the skill (or a_minChance) roll fails
    bool RollSkill(bool a_choice, float a_minChance) const;
    float GetSkill() const;
    // A yes or no, rolled once each half of a_period, and yes after a_patience seconds of no
    bool Decide(int a_kind, float a_dt, float a_period, float a_patience, float a_chance);
    void SetPlayer(GameObjectHandle a_player);

    /* 0x04 */ int m_goal;    // an LSBotGoal
    /* 0x08 */ int m_danger;  // an LSBotDanger
    /* 0x0C */ float m_nextDangerCheck;
    /* 0x10 */ float m_nextPointPick;
    /* 0x14 */ float unk14;   // set to -100, never read
    /* 0x18 */ float unk18;   // set to 0, never read
    /* 0x1C */ float m_time;
    /* 0x20 */ float m_yieldTime;
    /* 0x24 */ float m_goalTime;
    /* 0x28 */ float m_walkRamp;   // seconds since it stopped standing; eases it back to speed
    /* 0x2C */ float m_standTime;  // how much longer it stands still
    /* 0x30 */ bool m_isBalancing;
    /* 0x31 */ bool m_isStanding;
    /* 0x34 */ int unk34;                 // set to 0, never read
    /* 0x38 */ Vector3 m_wantedDirection;
    /* 0x44 */ Vector3 m_direction;       // eased towards the wanted one
    /* 0x50 */ Vector3 m_dodgeDirection;
    /* 0x5C */ float m_speed;             // 0 to 1
    /* 0x60 */ Vector3 m_loadPoint;
    /* 0x6C */ bool m_hasLoadPoint;
    /* 0x70 */ unsigned int m_fallCount;  // since it last started unloading
    /* 0x74 */ int m_buttons;             // LSBotButton bits
    /* 0x78 */ int m_wantedIngots;        // loads this many before going back
    /* 0x7C */ LSBotDecision m_decisions[LS_BOT_DECIDE_COUNT];
    /* 0xA0 */ float m_lastAngle;         // the stack's last lean
    // The sum of the last leaning speeds, the one building up to replace it, and the speeds
    /* 0xA4 */ float m_leanSpeedSum;
    /* 0xA8 */ float m_nextLeanSpeedSum;
    /* 0xAC */ float m_leanSpeeds[8];
    /* 0xCC */ int m_leanSpeedIndex;
    /* 0xD0 */ bool m_isBackingOff;       // then it doesn't steer around walls
    /* 0xD4 */ GameObjectHandle m_player;
    /* 0xD8 */ float m_startDelay;
    /* 0xDC */ Array<GameObjectHandle> m_otherPlayers;
};

#endif
