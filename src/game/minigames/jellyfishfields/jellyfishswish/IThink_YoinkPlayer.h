#ifndef GAME_ITHINK_YOINKPLAYER_H
#define GAME_ITHINK_YOINKPLAYER_H

#include <new>
#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IRenderPart.h"
#include "game/players/IThinkPlayer.h"
#include "game/util/RenderMatrix.h"
#include "engine/animation/AnimBlender.h"
#include "engine/math/VectorSet.h"

// Jellyfish Swish: The player (IThink_YoinkPlayer.cpp): the think part of the player's object,
// which walks the platform with its net and bungee jumps off it to catch jellyfish and fling them
// into the bins.
// The file name is made up (the original's isn't known). The gmf function is named after its script
// function (real); the other names are made up. Unknown things keep their address names.

class gmMachine;
class gmThread;
class FxP2P;

// What the player's think part is made from (only what's read is named)
struct Yoink_PlayerData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_frontLimitName;
    /* 0xC8 */ const char* m_rightLimitName;
    /* 0xCC */ const char* m_leftLimitName;
    /* 0xD0 */ const char* m_lowerLimitName;
    /* 0xD4 */ const char* m_managerName;
    /* 0xD8 */ const char* m_netHeadBoneName;
    /* 0xDC */ float unkDC;  // only copied to unk8C
    /* 0xE0 */ float m_catchRadius;
    /* 0xE4 */ float unkE4;  // only copied to unk94
    /* 0xE8 */ float unkE8;  // only copied to unk9C
    /* 0xEC */ float unkEC;  // only copied to unkA0
    /* 0xF0 */ float m_jumpDistance;
    /* 0xF4 */ float m_diveTime;
    /* 0xF8 */ float m_swipeTime;
    /* 0xFC */ float m_stretch;
    /* 0x100 */ float m_reboundAcceleration;
    /* 0x104 */ float m_landSlowTime;
    /* 0x108 */ float m_landAnimLead;
    /* 0x10C */ const char* m_pinTemplate;
    /* 0x110 */ const char* m_ropeTieOffName;
    /* 0x114 */ const char* m_ropeBoneName;
    /* 0x118 */ const char* m_ropeEffectName;
    /* 0x11C */ float m_catchStart;
    /* 0x120 */ float m_catchEnd;
    /* 0x124 */ float m_flingPhase;
    /* 0x128 */ float m_swipeSpeed;
    /* 0x12C */ float m_pushSpeed;
};

// The bungee jump and the fling after it
struct IThink_YoinkPlayerJump {
    enum {
        PHASE_START,
        PHASE_DIVE,        // off the edge
        PHASE_FALL,        // until the jump button is let go
        PHASE_SWIPE,       // swings the net
        PHASE_END_BOUNCE,  // the rope ran out without a swipe
        PHASE_REBOUND,     // back up
        PHASE_SLOW,        // still rising, above the platform
        PHASE_COME_DOWN,
        PHASE_FLING,  // lands and flings its jellyfish
        PHASE_FINISH_FLING,
        PHASE_LAND_EMPTY  // lands with nothing to fling
    };

    IThink_YoinkPlayerJump() {
        m_phase = 0;
        SetVector(m_startPosition, 0.0f, 0.0f, 0.0f);
        SetVector(m_edgePosition, 0.0f, 0.0f, 0.0f);
        SetVector(m_position, 0.0f, 0.0f, 0.0f);
        m_velocityY = 0.0f;
        m_time = 0.0f;
        m_stretchScale = 0.0f;
        m_netHeadBone = -1;
        m_pin = 0;
        m_isJumping = false;
        m_isAtEdge = false;
        m_hasSwiped = false;
        m_isBottomOutPending = false;
    }

    /* 0x00 */ int m_phase;
    /* 0x04 */ Vector3 m_startPosition;
    /* 0x10 */ Vector3 m_edgePosition;
    /* 0x1C */ Vector3 m_position;
    /* 0x28 */ float m_velocityY;
    /* 0x2C */ float m_slowFromVelocity;  // the velocity it's braking from
    /* 0x30 */ float m_time;
    /* 0x34 */ float m_peakY;  // how high the rebound goes
    /* 0x38 */ float m_stretchScale;  // harder falls stretch the player more
    /* 0x3C */ float m_timeToLand;    // -1 once the landing animation has started
    /* 0x40 */ int m_netHeadBone;
    /* 0x44 */ GameObjectHandle m_pin;  // the belaying pin the rope runs over
    /* 0x48 */ bool m_isJumping;
    /* 0x49 */ bool m_isAtEdge;
    /* 0x4A */ bool m_hasSwiped;  // nothing reads it
    /* 0x4B */ bool m_isBottomOutPending;
};

// The places it walks and jumps between, how it moves, and what it uses
struct IThink_YoinkPlayerSettings {
    IThink_YoinkPlayerSettings() {
        SetVector(m_frontLimit, 0.0f, 0.0f, 0.0f);
        SetVector(m_lowerLimit, 0.0f, 0.0f, 0.0f);
        m_manager = 0;
        unk98 = -1.0f;
        m_ropeBone = -1;
        m_rope = 0;
    }

    /* 0x00 */ const char* m_frontLimitName;
    /* 0x04 */ const char* m_rightLimitName;
    /* 0x08 */ const char* m_leftLimitName;
    /* 0x0C */ const char* m_lowerLimitName;
    /* 0x10 */ Vector3 m_frontLimit;
    /* 0x1C */ Vector3 m_leftLimit;
    /* 0x28 */ Vector3 m_rightLimit;
    /* 0x34 */ Vector3 m_lowerLimit;
    // Where it starts
    /* 0x40 */ RenderMatrix m_startMatrix;
    /* 0x80 */ const char* m_managerName;
    /* 0x84 */ GameObjectHandle m_manager;
    /* 0x88 */ const char* m_netHeadBoneName;
    /* 0x8C */ float unk8C;  // loaded from the level, never read
    /* 0x90 */ float m_catchRadius;  // of the net
    /* 0x94 */ float unk94;  // loaded from the level, never read
    /* 0x98 */ float unk98;  // set to -1, never read
    /* 0x9C */ float unk9C;  // loaded from the level, never read
    /* 0xA0 */ float unkA0;  // loaded from the level, never read
    /* 0xA4 */ float m_jumpDistance;
    /* 0xA8 */ float m_diveTime;
    /* 0xAC */ float m_swipeTime;
    /* 0xB0 */ float m_stretch;
    /* 0xB4 */ float m_reboundAcceleration;
    /* 0xB8 */ float m_landSlowTime;
    /* 0xBC */ float m_landAnimLead;
    /* 0xC0 */ const char* m_pinTemplate;
    /* 0xC4 */ const char* m_ropeTieOffName;
    /* 0xC8 */ const char* m_ropeBoneName;
    /* 0xCC */ const char* m_ropeEffectName;
    /* 0xD0 */ FxP2P* m_rope;  // the kelp rope's effect
    /* 0xD4 */ int m_ropeBone;           // the bone it's tied to
    /* 0xD8 */ RwV3d m_ropeTieOff;
    // The part of the swipe (0 to 1) in which the net catches
    /* 0xE4 */ float m_catchStart;
    /* 0xE8 */ float m_catchEnd;
    /* 0xEC */ float m_flingPhase;  // how far into the landing the jellyfish are flung
    /* 0xF0 */ float m_swipeSpeed;
    /* 0xF4 */ float m_pushSpeed;
    /* 0xF8 */ int m_padF8[2];
};

// The jellyfish the AI is after
struct IThink_YoinkPlayerTarget {
    IThink_YoinkPlayerTarget() {
        m_jellyfish = 0;
        SetVector(unk4, 0.0f, 0.0f, 0.0f);
    }

    /* 0x00 */ GameObjectHandle m_jellyfish;
    /* 0x04 */ Vector3 unk4;  // set to 0, never read
};

class IThink_YoinkPlayer : public IThinkPlayer {
public:
    enum { STATE_PLAYING, STATE_SCRIPTED };
    enum {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,
        ANIM_TURN,
        ANIM_BUMP_LEFT,
        ANIM_BUMP_RIGHT,
        ANIM_START_JUMP,
        ANIM_FALL,
        ANIM_SWING_NET,
        ANIM_END_BOUNCE,
        ANIM_REBOUND,
        ANIM_LAND,
        ANIM_LAND_NO_THROW,
        ANIM_COUNT
    };
    // Jumps from the edge; held, it runs to the edge, or falls further before swiping
    enum { BUTTON_JUMP = 0x6B };  // A

    IThink_YoinkPlayer();
    virtual ~IThink_YoinkPlayer();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
    // 0x8024E2D4
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();

    void SetScriptedState(int a_state) {
        if (a_state != m_state) {
            switch (m_state) {
                case STATE_PLAYING:
                    break;
                case STATE_SCRIPTED: {
                    IMoveBiPed* mover =
                        static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
                    mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
                    mover->SetTopSpeed(0.0f);
                    mover->SetFlags(0);
                    break;
                }
            }
            switch (a_state) {
                case STATE_PLAYING:
                    break;
                case STATE_SCRIPTED: {
                    IMoveBiPed* mover =
                        static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
                    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
                    mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
                    mover->SetFlags(0);
                    break;
                }
            }
            m_state = a_state;
        }
    }
    // PlayAnim fades to the animation as usual, StartAnim fades the others out almost at once
    void PlayAnim(AnimControllerEntry& a_anim, IAnimate* a_animate) {
        m_animController.BeginUpdate(a_animate);
        a_anim.m_weight = 1.0f;
        m_animController.EndUpdate();
    }
    void StartAnim(AnimControllerEntry& a_anim, IAnimate* a_animate) {
        m_animController.BeginUpdate(a_animate);
        m_animController.FadeOutAll(0.01f);
        a_anim.m_weight = 1.0f;
        m_animController.EndUpdate();
    }
    // Walks the player by its pad or by the AI
    void UpdateWalking(float a_dt);
    // Only animates it
    void UpdateScripted(float a_dt);
    void UpdateJump(float a_dt);
    // Only at the edge
    void StartJump();
    // By the mover's speed (or turns)
    void BlendWalkAnims(IMoveBiPed* a_mover, IAnimate* a_animate);
    void CheckEdge(float a_dt);
    void UpdateAI(float a_dt);
    // Calls the object's script function
    void CallScript(const char* a_name);
    // 0x8024E204
    // Turns a matrix about its own x axis
    static void RotateAboutX(RwMatrixTag* a_matrix, float a_angle) {
        float upX, upY, upZ;
        float sine = sinf(a_angle);
        float cosine = cosf(a_angle);
        float negSine = -sine;
        upX = a_matrix->up.x;
        a_matrix->up.x = upX * cosine + a_matrix->at.x * sine;
        a_matrix->at.x = upX * negSine + a_matrix->at.x * cosine;
        upY = a_matrix->up.y;
        a_matrix->up.y = upY * cosine + a_matrix->at.y * sine;
        a_matrix->at.y = upY * negSine + a_matrix->at.y * cosine;
        upZ = a_matrix->up.z;
        a_matrix->up.z = upZ * cosine + a_matrix->at.z * sine;
        a_matrix->at.z = upZ * negSine + a_matrix->at.z * cosine;
    }

    /* 0x39C */ int m_state;
    /* 0x3A0 */ IThink_YoinkPlayerJump m_jump;
    /* 0x3EC */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x65C */ int m_pad65C;
    /* 0x660 */ IThink_YoinkPlayerSettings m_settings;
    /* 0x760 */ IThink_YoinkPlayerTarget m_target;  // the AI's
};

IThink_YoinkPlayer* CreateIThink_YoinkPlayer(GameObject* a_object, Yoink_PlayerData* a_data);
// Draws the kelp rope
void Yoink_DrawRope(IRender* a_render);
// Named after their script functions (real); the gmf prefix is made up
int gmfYoinkPlayer_SetScriptedState(gmThread* a_thread);
void BindYoinkPlayerLib(gmMachine* a_machine);

#endif
