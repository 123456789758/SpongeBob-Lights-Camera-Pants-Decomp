#ifndef GAME_ITHINK_RR_PLAYER_H
#define GAME_ITHINK_RR_PLAYER_H

#include "game/players/IThinkPlayer.h"
#include "game/util/RenderMatrix.h"

// Rubble Rabble: The characters' think part (IThink_RR_Player.cpp): what it's made from, what its
// states keep, the think part itself and its script function.
// The file name is made up (the original's isn't known). The script function's name is real; the
// other names are made up.

class gmMachine;
class gmThread;
class IMoveBiPed;
class IAnimate;
class IThink_RR_Conveyer;

// The data a character's think part is made from (only what's read)
struct IThink_RR_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_leftMarkerName;  // the ends of the character's track
    /* 0xC8 */ const char* m_rightMarkerName;
    /* 0xCC */ const char* m_conveyerName;
    /* 0xD0 */ float m_swingHitTimes[4];      // how far through the swing the hammer hits
    /* 0xE0 */ float m_swingSpeed;
    /* 0xE4 */ int m_chokeTimes;              // loops of the choke animation
    /* 0xE8 */ float m_chaseDuration;         // how long a computer player keeps after a rock
};

// What the states keep
struct IThink_RR_PlayerStates {
    IThink_RR_PlayerStates() {
        m_swingStep = 0;
        m_swingHit = 0;
        // copies m_swingHitTimes[3] before it's set; the factory sets all four
#if AVOID_UB
        m_swingHitTimes[0] = m_swingHitTimes[1] = m_swingHitTimes[2] = m_swingHitTimes[3] = 0.0f;
#else
        m_swingHitTimes[0] = m_swingHitTimes[1] = m_swingHitTimes[2] = m_swingHitTimes[3];
#endif
        m_swingAnim = 0;
        m_startMatrix.SetIdentity();
        m_leverStep = 0;
        m_chokeStep = 0;
        m_chokeCount = 0;
        m_chokeTimes = 1;
    }

    /* 0x00 */ int m_swingStep;
    /* 0x04 */ int m_swingHit;                  // the hit time used
    /* 0x08 */ float m_swingHitTimes[4];
    /* 0x18 */ AnimControllerEntry* m_swingAnim;
    /* 0x1C */ float m_swingSpeed;
    /* 0x20 */ RenderMatrix m_startMatrix;      // the object's matrix when made; swings face that way
    /* 0x60 */ int m_leverStep;
    /* 0x64 */ int m_chokeStep;
    /* 0x68 */ int m_chokeCount;
    /* 0x6C */ int m_chokeTimes;
};

// The character's track and conveyer
struct IThink_RR_PlayerPlaces {
    IThink_RR_PlayerPlaces() {
        m_conveyer = 0;
    }

    /* 0x00 */ const char* m_leftMarkerName;
    /* 0x04 */ const char* m_rightMarkerName;
    /* 0x08 */ const char* m_conveyerName;
    /* 0x0C */ GameObjectHandle m_conveyer;
    /* 0x10 */ Vector3 m_center;                // the middle of the track
    /* 0x1C */ float m_halfWidth;               // how far from it the character can go
};

// How the character is moving
struct IThink_RR_PlayerMotion {
    IThink_RR_PlayerMotion() {
        m_speed = 0.0f;
        m_direction.z = m_direction.y = m_direction.x = 0.0f;
        m_isYielding = false;
        m_isMoving = false;
    }

    /* 0x00 */ float m_speed;
    /* 0x04 */ Vector3 m_direction;
    /* 0x10 */ bool m_isYielding;               // stepping aside for the other character
    /* 0x11 */ bool m_isMoving;
};

// A computer player's state
struct IThink_RR_PlayerComputer {
    IThink_RR_PlayerComputer() {
        m_appleSwingTimer = 0.0f;
        m_chaseTime = 0.0f;
        m_rock = 0;
    }

    /* 0x00 */ float m_appleSwingTimer;         // at 1 it smacks a horse apple in reach
    /* 0x04 */ float m_chaseTime;               // time since the rock was picked
    /* 0x08 */ GameObjectHandle m_rock;         // the rock it's after
    /* 0x0C */ float m_chaseDuration;
};

// A character's think part: moving by the pad or as a computer player, swinging the hammer, pulling
// the lever, choking and being moved by the scripts
class IThink_RR_Player : public IThinkPlayer {
public:
    enum State { STATE_NORMAL, STATE_SCRIPTED, STATE_SWING, STATE_CHOKE, STATE_LEVER };
    enum Anim {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,
        ANIM_TURN,
        ANIM_SWING,
        ANIM_CHOKE_START,
        ANIM_CHOKE,
        ANIM_CHOKE_END,
        ANIM_LEVER,
        ANIM_COUNT
    };
    // The data's curves, in its order (named after their files, crv_0042_*.crv)
    enum Curve {
        CURVE_SWING_FORCE,
        CURVE_TARGET_LEADING,
        CURVE_SIZE_PLANNING,
        CURVE_APPLE_SMACKING,
        CURVE_SPEED
    };

    IThink_RR_Player() {}
    virtual ~IThink_RR_Player();
    virtual bool Activate();
    virtual void Release();
    virtual void Update(float a_dt);
    // 0x8011B578
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }

    void SetState(int a_state);
    void UpdateNormal(float a_dt);
    void UpdateScripted();
    void UpdateSwing();
    void UpdateLever();
    void UpdateChoke();
    virtual void NameAnimations();
    void UpdateMoveAnims(IMoveBiPed* a_mover, IAnimate* a_animate);
    void KeepOnTrack();
    void UpdateComputer(float a_dt);

    /* 0x39C */ int m_state;
    /* 0x3A0 */ IThink_RR_PlayerStates m_actions;
    /* 0x410 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x5C0 */ IThink_RR_PlayerPlaces m_places;
    /* 0x5E0 */ IThink_RR_PlayerMotion m_motion;
    /* 0x5F4 */ IThink_RR_PlayerComputer m_computer;
};

IThink_RR_Player* CreateIThink_RR_Player(GameObject* a_object, ObjectData* a_data);

void BindRRPlayerLib(gmMachine* a_machine);

// RR_Player_SetScriptedState(on)
// Named after its script function (real); the gmf prefix is made up
int gmfRR_Player_SetScriptedState(gmThread* a_thread);

#endif
