#ifndef GAME_ITHINK_FS_CLIMBINGHOLD_H
#define GAME_ITHINK_FS_CLIMBINGHOLD_H

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/minigames/downtown/flinginandswingin/FSClimbingHold.h"

// Flingin' & Swingin': A climbing hold's think part: it idles until a slingshot bends and releases
// it.
// The file name is made up (the original's isn't known). IThink_FS_ClimbingHold is real (its state
// table's name); the other names are made up.

class IThink_FS_ClimbingHold : public IThink, public FSM {  // real (string)
public:
    // m_anims, one for each state
    enum {
        ANIM_IDLE,
        ANIM_SLINGSHOT_LOAD,
        ANIM_SLINGSHOT_RELEASE,
        ANIM_COUNT
    };

    IThink_FS_ClimbingHold();
    virtual ~IThink_FS_ClimbingHold();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    FSClimbingHold* GetHold() const {
        return static_cast<FSClimbingHold*>(IComponent::m_owner);
    }

    // Calls a function of the object's script
    void CallScript(const String& a_name, GameObject* a_first, GameObject* a_second, bool a_isDelayed);
    Vector3 GetPosition();
    Vector3 GetPegPosition();  // the model's peg bone
    void Take();
    bool IsTaken();
    int GetWaypoint();
    void StartSlingshotLoad();
    void StartSlingshotRelease();
    void StartIdle();
    bool IsSlingshotLoaded();  // the load animation is nearly over

    static void SetUpAnims(void* a_data);

    // The states
    void EnterIdle();
    void StepIdle(float a_dt);
    void EnterSlingshotLoad();
    void StepSlingshotLoad(float a_dt);
    void EnterSlingshotRelease();
    void StepSlingshotRelease(float a_dt);

    /* 0x44 */ AnimController m_animController;
    /* 0x11C */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x1AC */ bool m_isTaken;  // a player has held it; stays set
    /* 0x1B0 */ int m_waypoint;  // the nearest one
    /* 0x1B4 */ GameObjectHandle m_linkedHold;  // nothing reads it
    /* 0x1B8 */ float m_stateTime;
};

IThink_FS_ClimbingHold* CreateIThink_FS_ClimbingHold(GameObject* a_object, ObjectData* a_data);

#endif
