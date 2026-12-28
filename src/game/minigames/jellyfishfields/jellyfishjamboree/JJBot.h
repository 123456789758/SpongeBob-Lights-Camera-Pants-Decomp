#ifndef GAME_JJBOT_H
#define GAME_JJBOT_H

#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IMove.h"
#include "engine/world/World.h"
#include "engine/world/WaypointGraph.h"

// Jellyfish Jamboree: The computer player (JJBot.cpp).
// The file name is made up (the original's isn't known). The names are made up, except the names of
// the values read from the script (real (script)); unknown things keep their address names.

class IThink_JJ_Player;

// A yes or no that's picked again at each half of a square wave and can't stay no for too long
struct JJBotDecision {
    JJBotDecision();

    /* 0x00 */ float m_lastTrueTime;
    /* 0x04 */ int m_halfPeriod;  // the half of the wave it was picked in
    /* 0x08 */ bool m_isTrue;
};

// What the computer player is doing
enum JJ_BotState {
    JJ_BOT_LOOK,   // looking for something to do
    JJ_BOT_CHASE,  // going after a jellyfish
    JJ_BOT_SLING,  // aiming the net and pulling it back
    JJ_BOT_RETURN,  // taking its jellyfish to the extractor
    JJ_BOT_OFF  // not started
};

// Why it's moving
enum JJ_BotMove {
    JJ_BOT_MOVE_NONE,
    JJ_BOT_MOVE_CHASE,
    JJ_BOT_MOVE_DODGE,
    JJ_BOT_MOVE_EXTRACTOR,
    JJ_BOT_MOVE_OPPONENT
};

// The computer player: it nets jellyfish, keeps away from the ones that would zap it and from
// whirlpools, takes its jellyfish to the extractor and slings them at other players
class JJBot {
public:
    JJBot();
    // 0x8018B830
    virtual ~JJBot() {}

    void SetPlayer(const GameObjectHandle* a_player);
    // a_isFree: the player isn't busy (in a whirlpool, reaching with the pole and so on)
    void Update(float a_deltaTime, bool a_isFree);
    // Turns towards the extractor and pulls the sling back until the aim is good
    void StepSling(float a_deltaTime);
    // Keeps away from zapping jellyfish and whirlpools
    void LookForDanger(float a_deltaTime);
    // Sets a_aim to where the extractor will be when a sling along a_direction gets there. False if
    // that's outside the return range, its far end brought in by a_margin.
    bool AimAtExtractor(Vector3* a_direction, Vector3* a_aim, float a_margin);
    // The point a_distance in front of the extractor
    Vector3 GetExtractorFront(float a_distance);
    void ReturnToExtractor(float a_deltaTime);
    void StopMoving();
    // Whether the way to a_target is clear
    bool CanGoStraightTo(const Vector3* a_target, bool a_isZoneCheck, float a_radius);
    // Walks towards a_target, stopping a_stopDistance short of it
    void GoTowards(const Vector3* a_target, int a_move, bool a_isAlwaysShort, float a_deltaTime,
                   float a_stopDistance);
    void ChaseJellyfish(float a_deltaTime);
    // Whether nothing is in the way of a sling at the extractor
    bool HasClearSling();
    // Reads its values from the player's script
    void ReadProperties();
    // Whether this is a new place to go or a new reason to go there
    bool IsNewDestination(const Vector3* a_target, int a_move);
    // Sets off to a_target, along a path if a_usePath and the way isn't clear
    void GoTo(const Vector3* a_target, int a_move, bool a_usePath);
    // Whether to take its jellyfish to the extractor instead of going after a_jellyfish
    bool ShouldReturn(GameObject* a_jellyfish);
    void LookForAction(float a_deltaTime);
    // The nearest sling spot's player (NULL if nobody is worth slinging at)
    GameObject* FindOpponent();
    // Where to sling from to hit a_opponent
    Vector3 GetSlingSpot(GameObject* a_opponent);
    // The nearest jellyfish worth catching (NULL if none)
    GameObject* FindJellyfish();
    void StartChase(GameObject* a_jellyfish);
    // The player's object and think part
    GameObject* GetPlayerObject() const;
    IThink_JJ_Player* GetPlayerThink() const;
    void SetState(int a_state);
    // How far off along x it may aim
    float GetAimError();
    void Start();
    // Whether a swipe would reach a_point
    bool IsInReach(Vector3 a_point, float a_range, float a_width);
    // The player's position, without the height
    Vector3 GetPosition() const;
    // Random choices by skill: more often true the less, or the more, skilled it is
    bool RollMistake();
    bool RollSkill();
    // From 0 to 1
    float GetSkill();
    bool UpdateDecision(int a_decision, float a_deltaTime, float a_halfPeriod, float a_maxFalseTime,
                        float a_chance);
    void RequestPath(const Vector3* a_goal);
    // Whether it's following a path or waiting for one
    bool IsUsingPath();
    void FollowPath(IMoveBiPed* a_mover);
    // Backs away from a player it keeps bumping into
    bool HandleBump(float a_deltaTime);
    void ForgetPath();

    // Stops if it's walking or following a path
    void StopIfMoving() {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
        bool isWalking = false;
        if (mover != 0 && mover->HasFlags(MOVE_STATE_TO_TARGET)) {
            isWalking = true;
        }
        if (isWalking || IsUsingPath()) {
            StopMoving();
        }
    }

    /* 0x004 */ int m_state;  // JJ_BotState
    // The buttons it presses
    /* 0x008 */ bool m_pressSwipe;
    /* 0x009 */ bool m_holdsSling;
    /* 0x00A */ bool unkA;  // set to false, never read
    /* 0x00C */ float m_stateTime;
    /* 0x010 */ float m_time;
    /* 0x014 */ bool m_holdStill;  // don't walk this frame: zapping jellyfish are that way
    /* 0x018 */ float m_stuckTime;
    // How far it has moved in the last 60 frames, the sum since the history last wrapped round (which
    // replaces it then, to drop rounding errors) and each frame's movement
    /* 0x01C */ Vector3 m_recentMove;
    /* 0x028 */ Vector3 m_moveSum;
    /* 0x034 */ Vector3 m_moveHistory[60];
    /* 0x304 */ int m_moveIndex;
    /* 0x308 */ bool m_skipMove;  // there's no last position yet
    /* 0x30C */ Vector3 m_destination;
    /* 0x318 */ int m_moveMode;  // JJ_BotMove
    /* 0x31C */ Array<Vector3> m_path;  // from the destination back to the start
    /* 0x32C */ int m_pathIndex;  // the point it's walking to (-1 if none)
    /* 0x330 */ WaypointPath m_pathRequest;
    /* 0x344 */ bool m_isPathRequested;
    /* 0x348 */ GameObjectHandle m_bumpedPlayer;
    /* 0x34C */ float m_bumpTime;
    /* 0x350 */ float m_bumpIgnoreTime;
    /* 0x354 */ float m_aimError;
    /* 0x358 */ float unk358;  // set to 0, never read
    /* 0x35C */ float m_lastDodgeTime;
    /* 0x360 */ Vector3 m_lastDodgeDirection;
    /* 0x36C */ GameObjectHandle m_targetJellyfish;
    /* 0x370 */ float m_retargetTime;  // since it last picked a jellyfish
    /* 0x374 */ float m_moveDelay;  // until it next decides where to walk
    /* 0x378 */ Vector3 m_lastAim;  // to where it aimed last frame (zero if too far off)
    /* 0x384 */ JJBotDecision m_decisions[1];  // whether to look for danger
    /* 0x390 */ GameObjectHandle m_player;
    /* 0x394 */ float m_minPursueTime;  // how long a jellyfish must have been in view
    // Read from the script. m_slingReturnPlayerAngle is never used.
    /* 0x398 */ float m_extractorReturnOffset;
    /* 0x39C */ float m_maxSwipeTargetingError;
    /* 0x3A0 */ float m_slingReturnPlayerAngle;
    /* 0x3A4 */ float m_maxReturnTargetingError;
    /* 0x3A8 */ float m_minJellyfishPursueTime;
};

// Where a_player would sling from to hit a_opponent
Vector3 JJ_GetSlingSpot(GameObject* a_player, GameObject* a_opponent);
// How far a_player is from the sling spot for a_opponent
float JJ_SlingSpotDistance(const GameObjectHandle* a_opponent, GameObject* a_player);
// Filters for the computer player a_bot: another player worth slinging at, and a jellyfish worth
// catching
bool JJ_IsSlingTarget(const GameObjectHandle* a_player, void* a_bot);
bool JJ_IsCatchable(const GameObjectHandle* a_jellyfish, void* a_bot);
// a_target, moved sideways (as seen from a_from) by up to a_spread at random
Vector3 JJ_SpreadTarget(const Vector3* a_target, const Vector3* a_from, float a_spread,
                        float a_unused);
// Whether a_first is the smaller
bool IsSmaller(const float* a_first, const float* a_second);
// The object nearest a_position that passes the filter
GameObjectHandle JJ_FindNearest(const Array<GameObjectHandle>& a_list, const Vector3* a_position,
                                bool (*a_filter)(const GameObjectHandle*, void*), void* a_arg);
// The object with the best score that passes the filter (a_bestScore gets the score)
template <class Key>
GameObjectHandle JJ_FindBest(const Array<GameObjectHandle>& a_list, Key a_key,
                             float (*a_score)(const GameObjectHandle*, Key),
                             bool (*a_isBetter)(const float*, const float*),
                             bool (*a_filter)(const GameObjectHandle*, void*), void* a_arg,
                             float* a_bestScore);

#endif
