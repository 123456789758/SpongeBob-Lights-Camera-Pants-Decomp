#ifndef GAME_ITHINK_RB_WINCHER_H
#define GAME_ITHINK_RB_WINCHER_H

#include "game/players/IThinkPlayer.h"
#include "game/util/RenderMatrix.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/macros.h"

class gmMachine;
class gmThread;
class IMoveBiPed;
class IAnimate;

// Rope Burn: the wincher (on screen a Runner): the player on the roof who puts the batteries into
// the winches' terminals.
// The file name is made up (the original's isn't known). The names are made up; unknown things
// keep their address names.

// The game action the wincher reads
enum { RB_ACTION_BATTERY = 0x54 };  // A: picks a battery up or puts it down

// What the wincher is made from
struct IThink_RB_WincherData : public IThinkPlayerData {
    /* 0xC4 */ const char* m_managerName;
    /* 0xC8 */ const char* m_batteryBone;  // the bone a battery is carried on
};

class IThink_RB_Wincher : public IThinkPlayer {
public:
    // m_anims
    enum {
        ANIM_IDLE,
        ANIM_WALK,
        ANIM_RUN,
        ANIM_TURN,
        ANIM_BATTERY_IDLE,
        ANIM_BATTERY_MOVE,
        ANIM_BATTERY_TURN,
        ANIM_GRAB,
        ANIM_COUNT
    };
    // m_state
    enum {
        STATE_WALKING,
        STATE_SCRIPTED,
        STATE_GRABBING
    };

    IThink_RB_Wincher();
    virtual ~IThink_RB_Wincher();
    virtual void Release();
    // Also joins the manager
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_dt);
    // 0x801B54A8
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ARRAY_SIZE(m_anims);
        return m_anims;
    }
    virtual void NameAnimations();

    // By its pad or by itself
    void UpdateWalking(float a_dt);
    void UpdateScripted();
    // Picking a battery up
    void UpdateGrabbing();
    // Steers it when no pad does
    void UpdateBot(float a_dt);
    void UpdateAnimations(IMoveBiPed* a_mover, IAnimate* a_animate);
    // Call its script's function
    void CallScript(const char* a_name);
    void CallScriptWithFlag(const char* a_name, int a_flag);
    void CallScriptWithObject(const char* a_name, GameObject* a_object);
    void SetState(int a_state);
    // Moves its target towards a_position, smoothing out sudden turns
    void StepAside(IMoveBiPed* a_mover, const Vector3& a_position, float a_dt);

    /* 0x39C */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x51C */ int unk51C;                 // never used
    /* 0x520 */ const char* m_managerName;
    /* 0x524 */ GameObjectHandle m_manager;
    /* 0x528 */ const char* m_batteryBone;
    /* 0x52C */ int unk52C;                 // never used
    /* 0x530 */ RenderMatrix m_startMatrix;
    /* 0x570 */ unsigned int m_winchIndex;  // bot: which of its side's two winches it serves
    /* 0x574 */ int m_carriedColour;        // of the battery it carries (-1 if none)
    /* 0x578 */ int unk578[2];              // never used
    /* 0x580 */ int m_state;
    /* 0x584 */ int m_grabPhase;
    /* 0x588 */ int m_wantedColour;  // bot: the colour it's fetching (-1 if none)
    /* 0x58C */ bool m_isTakingBack;  // bot: putting a wrong battery back on the belt
};

IThink_RB_Wincher* CreateIThink_RB_Wincher(GameObject* a_object, IThink_RB_WincherData* a_data);
void BindRBWincherLib(gmMachine* a_machine);

#endif
