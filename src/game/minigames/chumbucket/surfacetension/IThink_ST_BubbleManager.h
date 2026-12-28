#ifndef GAME_ITHINK_ST_BUBBLEMANAGER_H
#define GAME_ITHINK_ST_BUBBLEMANAGER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"

// Surface Tension: The bubble manager's think part (IThink_ST_BubbleManager.cpp): the point
// bubbles the players pop, the bad bubbles and the Dirty Bubble. The tornado, mines and mini dirty
// bubbles are leftovers: no script makes them.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real; the other names are made up.

class gmThread;
class gmMachine;

// The kinds of point bubble
enum ST_PointBubbleKind {
    ST_BUBBLE_SMALL,
    ST_BUBBLE_MEDIUM,
    ST_BUBBLE_LARGE,
    ST_BUBBLE_EVIL,  // turns into a bad bubble if nobody pops it
    ST_BUBBLE_MULTI  // the "bubble blitz" ones; they move even while frozen
};

// The kinds of bad bubble
enum ST_BadBubbleKind {
    ST_BAD_TRAPPER,
    ST_BAD_LIGHTNING,
    ST_BAD_MINE,  // leftover: no script adds one
    ST_BAD_DIRTY,  // only its data: the Dirty Bubble is m_dirtyBubble
    ST_BAD_MINI_DIRTY  // leftover: no script adds one
};

// What a bubble is doing
enum ST_BubbleState {
    ST_STATE_RISING,
    ST_STATE_DRIFTING,  // at the top
    ST_STATE_BLOWN,     // towards the tornado (leftover)
    ST_STATE_CIRCLING,  // round the tornado (leftover)
    ST_STATE_DROPPING,  // a new bad bubble, going down to its height
    ST_STATE_BAD_DRIFTING,
    ST_STATE_CHASING  // a mine, after a player (leftover)
};

// m_state of the Dirty Bubble
enum ST_DirtyBubbleState { ST_DIRTY_NEW, ST_DIRTY_MOVING };

// The shadow under a bubble
struct ST_BubbleShadow {
    ST_BubbleShadow(float a_radius) {
        m_object = 0;
        m_groundCheckCount = 0;
        m_radius = a_radius;
    }

    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ int m_groundCheckCount;  // steps since it looked for the ground
    /* 0x08 */ float m_radius;
};

struct ST_Bubble {
    ST_Bubble() {
        m_object = 0;
        m_kind = 0;
        m_state = 0;
        m_velocity.x = 0.0f;
        m_velocity.y = 0.0f;
        m_velocity.z = 0.0f;
        m_acceleration.x = 0.0f;
        m_acceleration.y = 0.0f;
        m_acceleration.z = 0.0f;
        m_time = 0.0f;
        m_powerUpType = -1;
        m_shadow = 0;
    }

    /* 0x00 */ GameObjectHandle m_object;
    /* 0x04 */ int m_kind;   // ST_PointBubbleKind or ST_BadBubbleKind
    /* 0x08 */ int m_state;  // ST_BubbleState
    /* 0x0C */ Vector3 m_velocity;
    /* 0x18 */ Vector3 m_acceleration;  // slows down a bubble from an explosion
    /* 0x24 */ float m_time;            // a timer, or the angle of its sway or bob
    /* 0x28 */ int m_powerUpType;       // leftover: no script gives one, so it's always -1
    /* 0x2C */ ST_BubbleShadow* m_shadow;
};

// The data of a kind of point bubble
struct ST_PointBubbleType {
    /* 0x00 */ const char* m_templateName;
    /* 0x04 */ int m_points;
    /* 0x08 */ float m_riseSpeed;
    /* 0x0C */ float m_radius;
};

// The data of a kind of bad bubble
struct ST_BadBubbleType {
    /* 0x00 */ const char* m_templateName;
    /* 0x04 */ float m_speed;
    /* 0x08 */ float m_radius;    // how near sets it off (the Dirty Bubble: its size)
    /* 0x0C */ float m_duration;  // trapped, zapped or chasing time (the Dirty Bubble: hits to pop it)
    /* 0x10 */ float m_strength;  // trapper: presses to get out; mine and Dirty Bubble: push
    /* 0x14 */ float m_reachOrPoints;  // lightning and mine: reach; trapper and Dirty Bubble: points
};

// The manager's object data
struct IThink_ST_BubbleManagerData : public ObjectData {
    /* 0x60 */ PartData* m_scriptData;
    /* 0x64 */ float m_spawnDepth;
    /* 0x68 */ float m_topHeight;
    /* 0x6C */ float m_swayAmount;
    /* 0x70 */ float m_swayRate;
    /* 0x74 */ float m_driftSpeed;
    /* 0x78 */ float m_evilBubbleTime;
    /* 0x7C */ ST_PointBubbleType m_pointTypes[5];
    /* 0xCC */ float m_bobAmount;
    /* 0xD0 */ float m_bobRate;
    /* 0xD4 */ float m_badBubbleHeight;
    /* 0xD8 */ float m_badBubbleDropTime;
    /* 0xDC */ ST_BadBubbleType m_badTypes[5];
    /* 0x154 */ float m_tornadoRadius;
    /* 0x158 */ float m_tornadoPull;
    /* 0x15C */ const char* m_shadowName;
    /* 0x160 */ const char* m_centreName;
};

class IThink_ST_BubbleManager : public IThink {
public:
    IThink_ST_BubbleManager();
    virtual ~IThink_ST_BubbleManager();
    virtual void Update(float a_dt);
    // Finds the object bubbles set off towards (m_centreName)
    virtual bool Activate();
    virtual void Release();

    void AddPlayer(const GameObjectHandle& a_player);
    // The nearest player to a_position that can be hit, other than a_exclude
    GameObject* FindNearestPlayer(const Vector3& a_position, GameObjectHandle a_exclude);
    // Frees a bubble and its shadow (and its object, if a_destroy)
    void DeleteBubble(ST_Bubble* a_bubble, bool a_destroy);
    void UpdatePointBubbles(float a_dt);
    void UpdateBadBubbles(float a_dt);
    void UpdateDirtyBubble(float a_dt);
    // Freezes the bubbles and the players (a_on == 1), or lets them go
    void FreezeAll(int a_on);
    // Keeps a bubble's shadow on the ground under it
    void UpdateShadow(ST_Bubble* a_bubble);
    // Makes a point bubble at the object called a_name, or a bad bubble at a_position; returns the
    // new object's name ("" if it couldn't)
    String AddPointBubble(const char* a_name, int a_kind, int a_powerUpType);
    String AddBadBubble(Vector3& a_position, int a_kind);
    // Point bubbles that burst out from a_position
    void AddBubbleExplosion(int a_count, Vector3& a_position, int a_kind, int a_powerUpType,
                            Vector3* a_direction, float a_speed, float a_deceleration);
    // Pops what's in a cone in front of a player (a_angle in degrees, a_height above its feet);
    // returns the points (-1 if none)
    int PopBubbles(GameObject* a_player, float a_range, float a_angle, float a_height);
    // The nearest point bubble, Dirty Bubble or trapped player below a_height
    GameObject* FindNearestTarget(const Vector3& a_position, float a_height);
    // The nearest bad bubble or Dirty Bubble within a_range
    GameObject* FindNearestBadBubble(const Vector3& a_position, float a_range);
    // Whether a_position is outside the object "WorldBox"
    bool IsOutOfBounds(const Vector3& a_position);
    // The number of players in a_hole, not counting a_exclude
    int CountPlayersInHole(GameObjectHandle a_hole, GameObjectHandle a_exclude);
    // Destroys every bubble (a_tell: the scripts do it, from their OnForceDestroy events)
    void DestroyAllBubbles(bool a_tell);

    /* 0x28 */ int m_playerCount;
    /* 0x2C */ GameObjectHandle m_players[4];
    /* 0x3C */ ST_PointBubbleType m_pointTypes[5];
    /* 0x8C */ ST_BadBubbleType m_badTypes[5];
    /* 0x104 */ Array<ST_Bubble*> m_pointBubbles;
    /* 0x114 */ Array<ST_Bubble*> m_badBubbles;
    /* 0x124 */ ST_Bubble* m_dirtyBubble;  // its object follows the path, hidden
    /* 0x128 */ GameObjectHandle m_dirtyBubbleModel;  // the one seen, facing the camera
    /* 0x12C */ int m_dirtyBubbleHits;
    /* 0x130 */ bool m_isTornadoOn;
    /* 0x134 */ float m_tornadoRadius;
    /* 0x138 */ float m_tornadoPull;
    /* 0x13C */ float m_tornadoDuration;
    /* 0x140 */ float m_tornadoTime;
    /* 0x144 */ Vector3 m_tornadoCentre;
    /* 0x150 */ float m_spawnDepth;  // point bubbles start at y = -m_spawnDepth
    /* 0x154 */ float m_topHeight;   // where point bubbles stop rising
    /* 0x158 */ float m_swayAmount;  // rising point bubbles
    /* 0x15C */ float m_swayRate;
    /* 0x160 */ float m_driftSpeed;      // of point bubbles at the top
    /* 0x164 */ float m_evilBubbleTime;  // how long an evil bubble stays at the top
    /* 0x168 */ const char* m_shadowName;
    /* 0x16C */ const char* m_centreName;
    /* 0x170 */ Vector3 m_centre;  // bubbles set off towards it
    /* 0x17C */ float m_isFrozen;  // 0 or 1
    /* 0x180 */ float m_bobAmount;  // drifting bubbles
    /* 0x184 */ float m_bobRate;
    /* 0x188 */ float m_badBubbleHeight;
    /* 0x18C */ float m_badBubbleDropTime;
};

IThink_ST_BubbleManager* CreateIThink_ST_BubbleManager(GameObject* a_object,
                                                       IThink_ST_BubbleManagerData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfST_AddPointBubble(gmThread* a_thread);
int gmfST_AddBadBubble(gmThread* a_thread);
int gmfST_AddBubbleExplosion(gmThread* a_thread);
int gmfST_SpawnDirtyBubble(gmThread* a_thread);
int gmfST_StartTornado(gmThread* a_thread);
int gmfST_BM_Freeze(gmThread* a_thread);
int gmfST_DestroyAllBubbles(gmThread* a_thread);

void BindSTBubbleManagerLib(gmMachine* a_machine);

#endif
