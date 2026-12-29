#ifndef GAME_ITHINK_TW_KITEPLAYER_H
#define GAME_ITHINK_TW_KITEPLAYER_H

#include "game/util/RenderMatrix.h"
#include "engine/macros.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_GroundPlayer.h"

class IMoveFly;
class FxP2P;

// Tethered & Weathered: The kite's think part (IThink_TW_KitePlayer.cpp): flies the kite on its
// rope, drops it when it crashes, and moves the tail that trails behind it and carries clams.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

// The game action the kite reads
enum { TW_ACTION_DROP_CLAMS = 0x37 };  // A

// A point of the kite's tail
struct TW_TailPoint {
    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ Vector3 m_velocity;
};

class IThink_TW_KitePlayer : public IThinkPlayer {
public:
    enum {
        ANIM_IDLE,
        ANIM_ZAPPED_START,
        ANIM_ZAPPED_STUNNED,
        ANIM_ZAPPED_RECOVER,
        ANIM_CRASH,
        ANIM_KITE_RUN,
        ANIM_STAND_IDLE,
        ANIM_CARRIED_IDLE,
        ANIM_COUNT
    };
    // m_state
    enum {
        STATE_FLY,
        STATE_SCRIPTED,
        STATE_ZAPPED,  // still flying; a leftover, never entered
        STATE_FALL,
        STATE_CRASHED,
        STATE_RETURN,  // on its way back to the runner
        STATE_CARRIED,
        STATE_LAUNCHED,
        STATE_CHANGE_OVER
    };

    IThink_TW_KitePlayer();
    virtual ~IThink_TW_KitePlayer();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // 0x800FCF90
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    virtual void NameAnimations();  // names the animations

    void UpdateTail(float a_dt);
    void UpdateControl(bool* a_turn, float a_dt);
    // Chooses for a kite with no pad, and what it does between choices
    void UpdateAI(bool* a_turn, bool* a_drop, float* a_steerX, float* a_steerY, float a_dt);
    void SteerToHeight(float* a_steerX, float* a_steerY, float a_dt);
    void Launch();  // the runner lets the carried kite go
    void DropClams(bool a_crashed);
    // The a_index'th pair of tail points, which holds one clam
    Vector3 GetTailPairPosition(int a_index);
    Vector3 GetTailPairDirection(int a_index);
    void KeepInPlane();
    bool ReturnToRunner();  // true once it's there
    void Push(Vector3 a_offset);
    void UpdateScripted(float a_dt);
    float GetWindSpeed(float a_wind);  // how fast a wind takes it along

    /* 0x39C */ AnimControllerEntry m_anims[ANIM_COUNT];
    // It drifts about, around where the wind and the rope put it
    /* 0x51C */ float m_driftTimer;  // until it picks a new target
    /* 0x520 */ Vector3 m_drift;
    /* 0x52C */ Vector3 m_driftTarget;
    /* 0x538 */ float m_climbSpeed;
    /* 0x53C */ float m_tilt;          // up or down, in radians
    /* 0x540 */ float m_facing;        // -1 or 1
    /* 0x544 */ float m_targetFacing;  // -1 or 1
    /* 0x548 */ bool m_ropeTight;      // the rope is (nearly) at full length
    /* 0x54C */ Vector3 m_looseVelocity;  // while it falls or has been launched
    /* 0x558 */ float m_planeZ;
    /* 0x55C */ bool m_hasControl;
    /* 0x560 */ int m_state;
    /* 0x564 */ float m_stunTimer;
    /* 0x568 */ int unk568;      // set to 0, never read
    /* 0x56C */ Vector3 m_push;  // wears off
    /* 0x578 */ int m_tailBone;
    /* 0x57C */ int m_ropeBone;
    /* 0x580 */ GameObjectHandle m_kiteModel;  // folds when the kite falls
    /* 0x584 */ float m_foldSpeed;             // and unfolds
    /* 0x588 */ float m_catchHeight;           // above its origin, where it catches clams
    /* 0x58C */ Vector3 m_modelScale;
    // The model warps: three waves and how strong they are
    /* 0x598 */ float m_warpPhase1;
    /* 0x59C */ float m_warpPhase2;
    /* 0x5A0 */ float m_warpPhase3;
    /* 0x5A4 */ float m_warpLevel;
    /* 0x5A8 */ float m_targetWarpLevel;
    /* 0x5B0 */ RenderMatrix m_modelMatrix;  // as first attached
    // From the data (angles in radians)
    /* 0x5F0 */ float m_yaw;  // turned out of the plane
    /* 0x5F4 */ float m_minTilt;
    /* 0x5F8 */ float m_maxTilt;
    /* 0x5FC */ float m_tiltSpeed;
    /* 0x600 */ float m_ropeLength;
    /* 0x604 */ float m_tiltWindFactor;  // how much more the wind takes it when tilted
    /* 0x608 */ float m_windFactor;
    /* 0x60C */ float m_liftFactor;
    /* 0x610 */ float m_minHeight;    // above the floor; below it the kite falls
    /* 0x614 */ float m_crashHeight;  // where a falling kite crashes
    /* 0x618 */ float m_sink;
    /* 0x61C */ float m_driftTimeMin;
    /* 0x620 */ float m_driftTimeMax;
    /* 0x624 */ float m_driftRange;
    /* 0x628 */ float m_driftSpeed;
    /* 0x62C */ float m_stunTime;   // also the fall's timer without FIX_BUGS
    /* 0x630 */ float m_fallDelay;  // how long it hangs before it drops
    /* 0x634 */ float unk634;       // loaded from the level, never read
    /* 0x638 */ float m_pushDrag;
    /* 0x63C */ float unk63C;       // loaded from the level, never read
    /* 0x640 */ float m_pickUpDistance;
    /* 0x644 */ float m_launchSpeed;
    /* 0x648 */ float m_fallGravity;
    /* 0x64C */ int m_clamCount;
    /* 0x650 */ float m_steerDirection;  // -1, 0 or 1; which way dropped clams go
    /* 0x654 */ int m_maxClams;
    /* 0x658 */ Array<TW_TailPoint> m_tail;
    /* 0x668 */ FxP2P* m_tailEffect;  // draws the tail
    /* 0x66C */ int m_tailLength;               // in points
    /* 0x670 */ float m_tailSegmentLength;
    /* 0x674 */ float m_tailPointMass;
    /* 0x678 */ float m_tailWindFactor;
    /* 0x67C */ float m_tailGravity;
    /* 0x680 */ const char* m_tailEffectName;
    /* 0x684 */ bool m_changeOverComplete;
    /* 0x688 */ float m_upTurnSpeed;  // the mover's, in degrees
    /* 0x68C */ float m_aiTimer;      // since it last chose
    // For the computer: how far past its own position it looks for the other runner before dropping,
    // and where it may drop
    /* 0x690 */ float m_aiDropReach;
    /* 0x694 */ float m_aiDropMinX;
    /* 0x698 */ float m_aiDropMaxX;
    /* 0x69C */ float unk69C;          // loaded from the level, never read
    /* 0x6A0 */ float unk6A0;          // loaded from the level, never read
    /* 0x6A4 */ float m_aiClimbSpeed;  // used to judge which clams it can reach
#if FIX_BUGS
    /* 0x6A8 */ float m_fallTimer;  // of the fall (m_stunTime then keeps the stun's length)
#endif
};

// The render part's callback: draws the tail
void TW_DrawKiteTail(IRender* a_render);

IThink_TW_KitePlayer* CreateIThink_TW_KitePlayer(GameObject* a_object, ObjectData* a_data);

#endif
