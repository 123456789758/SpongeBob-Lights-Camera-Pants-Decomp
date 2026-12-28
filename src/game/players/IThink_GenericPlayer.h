#ifndef GAME_ITHINK_GENERICPLAYER_H
#define GAME_ITHINK_GENERICPLAYER_H

// The file name is made up (the original's isn't known).
// IThink_GenericPlayer, the plain player's behaviour part. The gmf function's script name is real;
// the other names are made up, and unknown things keep their address names.

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "game/players/IThinkPlayer.h"
#include "game/players/PlayerObject.h"

class gmMachine;
class gmThread;
class IMoveBiPed;

// Walks, runs and jumps with the pad, relative to the camera
class IThink_GenericPlayer : public IThinkPlayer {
public:
    enum { STATE_NORMAL, STATE_SCRIPTED };
    // Named after the animations' names
    enum {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,
        ANIM_TURN,
        ANIM_JUMP,
        ANIM_LAND,
        ANIM_RUN_LAND,
        ANIM_FALL,
        ANIM_HURT,
        ANIM_COUNT
    };

    IThink_GenericPlayer() {
        m_isInAir = m_isLanding = m_isRunLanding = m_isHurt = false;
        m_floorTime = 0.0f;
        m_padDelay = 0.0f;
        m_state = STATE_NORMAL;
    }
    virtual ~IThink_GenericPlayer();
    virtual void Update(float a_dt);
    // 0x801956F4
    virtual bool IsPadControlled() {
        return m_state == STATE_NORMAL && m_padIndex >= 0 && !IsDead();
    }
    // 0x80195764
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();
    virtual void OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event);
    virtual void UpdateMovement(float a_dt);
    virtual void UpdateAnimations(const Vector3* a_move, IAnimate* a_animate, GameObject* a_object,
                                  IMoveBiPed* a_mover, bool a_jumpAllowed, bool a_jumping, bool a_landed,
                                  float a_dt, float a_fallSpeed);
    // 0x80195754
    virtual bool CanWalk() {
        return true;
    }
    // Called instead of walking when CanWalk is false
    // 0x801956F0
    virtual void UpdateWithoutWalking(float a_dt) {}
    // Whether something else has taken over the animations
    // 0x8019575C
    virtual bool UpdateAnimationTakeover(float a_dt) {
        return false;
    }

    /* 0x39C */ int m_state;  // STATE_*
    /* 0x3A0 */ bool m_isInAir;
    /* 0x3A1 */ bool m_isLanding;
    /* 0x3A2 */ bool m_isRunLanding;
    /* 0x3A3 */ bool m_isHurt;
    /* 0x3A4 */ float m_landWeight;  // the landing animation's weight
    /* 0x3A8 */ float m_floorTime;   // how much longer it counts as on the floor
    /* 0x3AC */ float m_padDelay;    // until the pad is listened to
    /* 0x3B0 */ AnimControllerEntry m_anims[ANIM_COUNT];
};

IThink_GenericPlayer* CreateIThink_GenericPlayer(GameObject* a_object, IThinkPlayerData* a_data);
void BindGenericPlayerLib(gmMachine* a_machine);
// Named after its script function (real); the gmf prefix is made up
int gmfGenericPlayer_SetScriptedState(gmThread* a_thread);

#endif
