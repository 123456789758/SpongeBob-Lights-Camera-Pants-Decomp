#ifndef GAME_IP_BOT_H
#define GAME_IP_BOT_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "game/minigames/goolagoon/inflatablepants/IP_PantsAir.h"

// Inflatable Pants: The bot, which steers a player no pad does (IP_Bot.cpp): it picks a way past the
// next post's nets and works the pump, the release valve and the stick to get there.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

class IPPlayer;
class IThink_IP_Manager;
class IThink_IP_Player;

// A net on a post: where it's placed, and how far above that its top and bottom are
struct IP_Net {
    /* 0x00 */ Vector3 m_pos;
    /* 0x0C */ float m_top;
    /* 0x10 */ float m_bottom;
    /* 0x14 */ GameObjectHandle m_object;
};

// The middle of the space above a net (a_gap > 0) or below it
Vector3 IP_GetGapPoint(const IP_Net* a_net, float a_gap);

// A post of the course and its nets
struct IP_NetPost {
    /* 0x00 */ Vector3 m_pos;                  // the post object's
    /* 0x0C */ float m_gap;                    // the space between its nets
    /* 0x10 */ float m_height;                 // m_pos's height over the ground
    /* 0x14 */ Array<IP_Net> m_nets;           // the highest first
    /* 0x24 */ GameObjectHandle m_post;
    /* 0x28 */ GameObjectHandle m_trigger;     // the post's trigger
    /* 0x2C */ bool m_isShown;

    unsigned int GetNetCount() const { return m_nets.m_size; }
};

// Where the bot is heading
struct IP_BotTarget {
    IP_BotTarget() : m_isSet(0), m_pos(0.0f, 0.0f, 0.0f), m_isMistake(false), m_post(0) {}
    ~IP_BotTarget() {}
    void Set(const Vector3& a_position) {
        m_isSet = 1;
        m_pos = a_position;
    }

    /* 0x00 */ int m_isSet;
    /* 0x04 */ Vector3 m_pos;
    /* 0x10 */ bool m_isMistake;  // picked to miss the next post's way on purpose
    /* 0x14 */ IP_NetPost* m_post;
};

// The bot's slips
enum IP_Slip {
    IP_SLIP_NONE,
    IP_SLIP_RELEASE,  // lets air out
    IP_SLIP_PUMP
};

class IP_Bot {
public:
    IP_Bot();
    // 0x801BCA70
    virtual ~IP_Bot() {
    }

    void SetPlayer(const GameObjectHandle* a_player);
    void Start();
    void SetState(int a_state);
    // Lets go of the pump, the valve and the stick
    void ReleaseControls();
    // Sets the controls for this frame
    void Update(float a_dt);
    // Whether no post is within a_range across
    bool IsClearOfPosts(float a_range);
    // Whether it's in the right half of the screen
    bool IsInRightHalf();
    void OnPumped();
    void fn_801BA358();
    void fn_801BA370(float a_dt);
    // Pumps, unless that would keep the pants over inflated too long (the numbers aren't used)
    void WantPump(int, int);
    // Steers round the things in the way
    void AvoidObstacles(float a_dt);
    // Works out the pump, the valve and the stick for this frame
    void SetControls(float a_dt);
    // Sets the stick at once
    void SetStick(float a_x, float a_y);
    void SteerToTarget();
    // Pumps or lets air out to get to a_target's height
    void SteerHeight(const Vector3* a_position, Vector3* a_target);
    // Holds back or presses on, and backs off from the level's collision
    void SteerAcross(const Vector3* a_position, const Vector3* a_target);
    // Heads screen left for a moment
    void BackOff();
    bool IsTargetMistake();
    // Where it will be in a_time seconds
    Vector3 PredictPosition(float a_time);
    // Aims past the next post's nets
    void PickTarget();
    void fn_801BC1CC();
    bool HasTarget();
    void DropTarget();
    void SetTarget(const IP_BotTarget* a_target);
    Vector3 GetPosition();
    void OnPlayerBumped(IThink_IP_Player* a_other);
    // The way past a_post's nets: over the top one, between two or under the lowest
    IP_BotTarget PickGap(const Vector3& a_from, IP_NetPost* a_post);
    // The next post ahead (NULL if none), and its index
    IP_NetPost* FindNextPost(int* a_index);
    // Chance, by its skill
    bool MakesMistake();
    bool GetsItRight();
    // 0 to 1
    float GetSkill();
    IThink_IP_Manager* GetManager();
    IPPlayer* GetPlayer() const;
    IThink_IP_Player* GetPlayerThink() const;

    /* 0x04 */ int m_state;  // 0 not started, 1 steering (nothing sets another)
    /* 0x08 */ IP_BotTarget m_target;
    /* 0x20 */ bool m_hasTarget;
    /* 0x24 */ float m_stateTime;
    /* 0x28 */ float m_groundCheckTime;  // since the ground was last checked
    /* 0x2C */ bool m_isNearGround;      // the ground is close below
    /* 0x30 */ float m_groundCheckY;     // the height it was checked from
    /* 0x34 */ float m_edgeCheckTime;
    /* 0x38 */ float m_slipTime;         // since the last slip ended
    /* 0x3C */ float m_runCheckTime;     // since it chose which way to run
    /* 0x40 */ bool m_watchesLeftEdge;   // minds the screen's left edge
    /* 0x44 */ float m_blockedTime;      // since the level was in the way
    /* 0x48 */ float m_passedTime;       // since it passed a target
    /* 0x4C */ float unk4C;              // set to 0, never read
    /* 0x50 */ GameObjectHandle unk50;   // cleared, never set
    /* 0x54 */ bool m_wantsPump;
    /* 0x55 */ bool m_wantsRelease;      // to let air out
    /* 0x58 */ float m_wantedStickX;     // the stick moves toward these
    /* 0x5C */ float m_wantedStickY;
    /* 0x60 */ float m_stickX;
    /* 0x64 */ float m_stickY;
    /* 0x68 */ float m_liftAccel;        // follows the player's
    /* 0x6C */ Vector3 m_runDirection;   // to run in (zero: none)
    /* 0x78 */ bool m_stopsMover;        // stops the player's mover while there's no way to run
    /* 0x79 */ bool m_sawObstacle;       // something was in the way last time
    /* 0x7C */ float m_obstacleTime;     // since then
    /* 0x80 */ Vector3 m_targetOffset;   // from it to the target when that was set
    /* 0x8C */ int unk8C;                // never set
    /* 0x90 */ float unk90;              // only counts while unk8C is set (never)
    /* 0x94 */ float m_backOffTime;      // left of backing off
    /* 0x98 */ int unk98;                // never set above 0
    /* 0x9C */ float m_retargetTime;     // since it last picked a target
    /* 0xA0 */ int m_slip;               // IP_Slip: a needless action, for a while
    /* 0xA4 */ GameObjectHandle m_player;
};

#endif
