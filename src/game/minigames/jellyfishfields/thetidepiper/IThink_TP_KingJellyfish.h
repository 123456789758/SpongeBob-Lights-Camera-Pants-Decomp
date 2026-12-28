#ifndef GAME_ITHINK_TP_KINGJELLYFISH_H
#define GAME_ITHINK_TP_KINGJELLYFISH_H

#include "engine/objects/parts/IMoveBiPed.h"
#include "game/objects/IThink_AnimControl.h"
#include "game/minigames/jellyfishfields/thetidepiper/TPKingJellyfish.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "game/system/CallScriptFunction.h"
#include "gmCallScript.h"

// The Tide Piper: King Jellyfish's think part (IThink_TP_KingJellyfish.cpp): during its sentinel
// hover it wanders, zaps players and saves the jellyfish near it.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real; the other names are made up.

class IThink_TP_KingJellyfish : public IThink_AnimControl {
public:
    IThink_TP_KingJellyfish();
    virtual ~IThink_TP_KingJellyfish();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    TPKingJellyfish* GetKing() { return (TPKingJellyfish*)IComponent::m_owner; }
    void Bob(float a_dt, IMoveBiPed* a_mover);
    // A random place in the area it wanders (inlined everywhere)
    void PickRandomPlace(float* a_x, float* a_z);
    // Wanders, goes for the best player and saves jellyfish
    void Hunt(float a_dt, IMoveBiPed* a_mover);
    // Knocks a_target down (a_king is this part's object)
    void Zap(TPKingJellyfish* a_king, GameObject* a_target);
    void StepScripted(float a_dt);
    // False if there's no object called a_name
    bool GetObjectPosition(RwV3d* a_position, const char* a_name);

    /* 0x1A0 */ GameObjectHandle m_target;  // the player it's after
    /* 0x1A4 */ Vector3 m_destination;
    /* 0x1B0 */ RwV3d m_hoverStart;  // where it appears, at hover height
    /* 0x1BC */ RwV3d m_hoverEnd;    // where it goes when the sentinel hover ends
    /* 0x1C8 */ float m_boundFrontX;  // the area it wanders
    /* 0x1CC */ float m_boundBackX;
    /* 0x1D0 */ float m_boundFrontZ;
    /* 0x1D4 */ float m_boundBackZ;
    /* 0x1D8 */ float m_bobAngle;
    /* 0x1DC */ float m_placeTime;     // since it picked a random place
    /* 0x1E0 */ float m_cooldownTime;  // since it zapped
    /* 0x1E4 */ float m_stayTime;      // left to stay still after a zap
    /* 0x1E8 */ int unk1E8;            // set to 0, never read
    /* 0x1EC */ bool m_isScripted;  // leftover: no script sets it
    /* 0x1ED */ bool m_isSentinel;
    /* 0x1EE */ bool m_isLeaving;
    /* 0x1EF */ bool m_canZap;
    /* 0x1F0 */ bool m_isZapping;
};

IThink_TP_KingJellyfish* CreateIThink_TP_KingJellyfish(GameObject* a_object, ObjectData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfTP_KingJellyfishSetScriptedState(gmThread* a_thread);
int gmfTP_StartSentinelHover(gmThread* a_thread);

extern gmFunctionEntry s_TP_KingJellyfishLib[4];

// 0x802B9BEC
// Calls a_object's script function with a_other
inline void TP_KingCallWithObject(const GameObject* a_object, const char* a_name, GameObject* a_other)
{
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
        gmCallScript::End();
    }
}

void BindTPKingJellyfishLib(gmMachine* a_machine);

// Named after their script functions (real); the gmf prefix is made up
int gmfTP_EndSentinelHover(gmThread* a_thread);
int gmfTP_IsSentinel(gmThread* a_thread);

#endif
