#ifndef GAME_ITHINK_RB_CLIMBER_H
#define GAME_ITHINK_RB_CLIMBER_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "game/players/IThinkPlayer.h"
#include "engine/macros.h"

// Rope Burn: the climber: climbs up and down a winch's rope, jumps between two ropes and falls when it
// runs into a window.
// The file name is made up (the original's isn't known). The RB_Climber_ names are real (scripts),
// the rest made up; unknown things keep their address names.

class gmMachine;
class SoundInstance;
class IMoveBiPed;

// The game action the climber reads
enum { RB_ACTION_JUMP = 0x57 };  // A

// What the climber is made from
struct IThink_RB_ClimberData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_cameraTargetName;
    /* 0xC8 */ float m_climbUpSpeed;
    /* 0xCC */ float m_climbDownSpeed;
    /* 0xD0 */ float m_windingAnimScale;
    /* 0xD4 */ float m_gravity;
    /* 0xD8 */ float m_cameraTargetLag;
    /* 0xDC */ const char* m_firstWinchName;
    /* 0xE0 */ const char* m_secondWinchName;
    /* 0xE4 */ float m_climbHeight;
    /* 0xE8 */ float m_jumpTime;
    /* 0xEC */ float m_fallTime;
    /* 0xF0 */ float m_jumpExtraHeight;
    /* 0xF4 */ int unkF4;  // loaded from the level, never read
    /* 0xF8 */ float m_maxFallSpeed;
    /* 0xFC */ int m_waitsForRope;
};

// The climber's settings and what it's doing
struct IThink_RB_ClimberState {
    // m_state
    enum {
        STATE_CLIMBING,
        STATE_JUMPING,
        STATE_FALLING
    };

    IThink_RB_ClimberState();
    // How far above itself a jump needs to be clear
    float GetJumpReach() const {
        float halfTime = 0.5f * m_jumpTime;
        float height = fabsf(0.5f * m_gravity * (halfTime * halfTime));
        return 2.0f + height + m_jumpExtraHeight;
    }

    /* 0x00 */ const char* m_cameraTargetName;  // the object the camera follows (DUM_camTarget)
    /* 0x04 */ GameObjectHandle m_cameraTarget;
    /* 0x08 */ float m_climbUpSpeed;
    /* 0x0C */ float m_climbDownSpeed;
    /* 0x10 */ float m_windingAnimScale;  // ClimbDown plays this much faster on a winding winch
    /* 0x14 */ float m_gravity;
    /* 0x18 */ float m_cameraTargetLag;     // how far below the climber the camera target may stay
    /* 0x1C */ float m_cameraTargetOffset;  // in height
    /* 0x20 */ Vector3 m_start;             // the lowest height, and the depth it stays at
    /* 0x2C */ const char* m_winchNames[2];
    /* 0x34 */ GameObjectHandle m_winches[2];
    /* 0x3C */ float m_climbHeight;  // the top, above m_start
    /* 0x40 */ float m_jumpTime;
    /* 0x44 */ float m_fallTime;  // how long it falls after leaving the windows
    /* 0x48 */ float m_jumpExtraHeight;
    /* 0x4C */ float m_maxFallSpeed;  // negative
    /* 0x50 */ int m_waitsForRope;    // bot: may wait for the other winch before jumping to it
    /* 0x54 */ bool m_isInLedgeZone;  // at a window
    /* 0x55 */ bool m_isScripted;
    /* 0x58 */ int m_state;
    /* 0x5C */ float m_speed;  // climbing, up is positive
    /* 0x60 */ int m_rope;     // which of the two winches it's on
    /* 0x64 */ int unk64;      // set to 0, never read
    /* 0x68 */ float m_autoClimbTime;  // left to climb by itself after landing; -1 or less if not
    /* 0x6C */ bool unk6C;             // would stop that climbing; never set true
    /* 0x6D */ bool m_isAtRopeEnd;
    /* 0x6E */ bool m_isWinchWinding;
    /* 0x6F */ bool m_isAtTop;
    /* 0x70 */ bool m_isAtBottom;
    /* 0x74 */ float m_jumpSpeed;  // vertical, in a jump or a fall
    /* 0x78 */ int m_jumpPhase;    // 0 take off, 1 in the air, 2 land
    /* 0x7C */ float m_jumpTimeLeft;
    /* 0x80 */ int m_fromRope;
    /* 0x84 */ int m_toRope;
    /* 0x88 */ float m_fallTimeLeft;
};

// The ledges (the windows' triggers) the bot keeps clear of
struct IThink_RB_ClimberLedges {
    IThink_RB_ClimberLedges();
    // Whether there's one within a_height above a_position (below if a_height is negative)
    bool HasLedgeNear(const Vector3& a_position, float a_height) const;

    /* 0x00 */ float m_testTime;  // until the next test
    /* 0x04 */ Array<Vector3> m_positions;
    /* 0x14 */ Array<Vector3> m_sizes;
    /* 0x24 */ bool m_isClearAbove;
    /* 0x25 */ bool m_isClearBelow;
};

class IThink_RB_Climber : public IThinkPlayer {
public:
    // m_anims
    enum {
        ANIM_IDLE,
        ANIM_CLIMB_UP,
        ANIM_CLIMB_DOWN,
        ANIM_JUMP,
        ANIM_FALL,
        ANIM_JUMP_FALL,
        ANIM_COUNT
    };

    IThink_RB_Climber();
    virtual ~IThink_RB_Climber();
    virtual void Update(float a_dt);
    // Finds the camera target and the winches
    virtual bool Activate();
    virtual void Release();
    // 0x8019022C
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    virtual void NameAnimations();

    void SetState(int a_state);
    void UpdateClimbing(float a_dt);
    void UpdateJumping(float a_dt);
    void UpdateFalling(float a_dt);
    // Picks the animation from the speed
    void UpdateClimbAnimation(IMoveBiPed* a_mover, IAnimate* a_animate);
    // Keeps it on its rope, moving with the winch if a_isWithWinch
    void MoveOnRope(bool a_isWithWinch, float a_dt);
    void MoveCameraTarget();
    // Steers it when no pad does
    void UpdateBot(float a_dt);
    void UpdateClimbSounds();
    // Calls its script's function
    void CallScript(const char* a_name);

    /* 0x39C */ IThink_RB_ClimberState m_climb;
    /* 0x428 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x548 */ IThink_RB_ClimberLedges m_ledges;
    /* 0x570 */ SoundInstance* m_climbUpSound;
    /* 0x574 */ SoundInstance* m_climbDownSound;
};

IThink_RB_Climber* CreateIThink_RB_Climber(GameObject* a_object, IThink_RB_ClimberData* a_data);
void BindRBClimberLib(gmMachine* a_machine);
// Named after their script functions (real); the gmf prefix is made up
int gmfRB_Climber_SetInLedgeZone(class gmThread* a_thread);
int gmfRB_Climber_MarkLedgeTrigger(class gmThread* a_thread);
int gmfRB_Climber_UnmarkLedgeTrigger(class gmThread* a_thread);
int gmfRB_Climber_SetScriptedState(class gmThread* a_thread);
int gmfRB_Climber_GetClimbHeight(class gmThread* a_thread);

#endif
