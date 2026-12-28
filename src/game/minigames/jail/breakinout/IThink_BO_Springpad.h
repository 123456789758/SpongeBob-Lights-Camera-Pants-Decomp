#ifndef GAME_ITHINK_BO_SPRINGPAD_H
#define GAME_ITHINK_BO_SPRINGPAD_H

#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/GameObject.h"
#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"

// Breakin' Out: the springpads' think part (IThink_BO_Springpad.cpp).
// The names are made up.

class IThink_BO_Watchlight;
struct ObjectData;
class BOManager;

class IThink_BO_Springpad : public IThink {
public:
    enum { STATE_READY, STATE_SPOOKED, STATE_HIDING, STATE_MOVING };
    enum { ANIM_IDLE, ANIM_RUN_SIDEWAYS, ANIM_RUN_FORWARD, ANIM_RUN_BACKWARD, ANIM_BOUNCE, ANIM_COUNT };

    IThink_BO_Springpad();
    virtual ~IThink_BO_Springpad();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    GameObject* GetGameObject() const { return IComponent::m_owner; }

    bool IsRunAnim(int a_anim) const { return m_hasRunAnim && m_runAnim == a_anim; }

    void SetState(int a_state, bool a_force);
    void UpdateMovement(float a_dt);
    void UpdateReady(float a_dt);
    void UpdateMoving(float a_dt);
    void UpdateAnimations(float a_dt);
    // Sets which way round it goes on the way to a spot
    void PickTurnSide(const Vector3* a_spot);
    BOManager* GetManager();
    void OnLit(IThink_BO_Watchlight* a_light);
    // Whether inmates can be let go at it
    bool IsReady();
    // Keeps it busy for a_time and the interval between inmates
    void SetBusy(float a_time);
    bool IsInReach(const Vector3* a_position);
    void PlayBounce();
    // No turning on the spot and no hard braking
    void SetUpMover();

    /* 0x028 */ int m_state;
    /* 0x02C */ float m_stateTime;
    /* 0x030 */ float m_busyTime;            // time left until it can take inmates again
    /* 0x034 */ int m_turnSide;              // 1 or 2, for BO_UpdateGoRound
    /* 0x038 */ Vector3* m_safeSpot;         // taken while spooked
    /* 0x03C */ Vector3* m_spot;             // its hot spot
    /* 0x040 */ Vector3* m_nextSpot;         // the hot spot a script asked it to go to next
    /* 0x044 */ float m_nearestDistance;     // the nearest it has got to the spot
    /* 0x048 */ float m_stuckTime;           // how long since it got nearer
    /* 0x04C */ bool m_isGoingRound;
    /* 0x050 */ BO_GoRoundState m_goRound;
    /* 0x084 */ BO_StuckCheck m_stuckCheck;
    /* 0x0A8 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x198 */ float m_reach;
    /* 0x19C */ float m_hideTime;
    /* 0x1A0 */ float m_inmateInterval;
    /* 0x1A4 */ const char* m_managerName;
    /* 0x1A8 */ GameObjectHandle m_manager;
    /* 0x1AC */ AnimController m_animController;
    /* 0x284 */ bool m_isFarAlongX;
    /* 0x285 */ bool m_isBouncing;
    /* 0x286 */ bool m_isBounceStarted;
    /* 0x288 */ int m_runAnim;
    /* 0x28C */ bool m_hasRunAnim;
    /* 0x290 */ float m_runAnimTime;         // how long it has had m_runAnim
    /* 0x294 */ float m_shuffleDelay;        // how long until it goes to m_nextSpot
};

IThink_BO_Springpad* CreateIThink_BO_Springpad(GameObject* a_owner, ObjectData* a_data);
void BO_SetUpSpringpadAnims(void* a_part);
extern const char* g_BO_springpadBounceEvent;

#endif
