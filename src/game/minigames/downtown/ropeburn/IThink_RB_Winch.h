#ifndef GAME_ITHINK_RB_WINCH_H
#define GAME_ITHINK_RB_WINCH_H

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"

// Rope Burn: the winch's rope: the think part of a winch object that turns the winch, sways the
// rope and draws it.
// The file name is made up (the original's isn't known). The RB_Winch_ names are real (scripts),
// the rest made up.

class gmMachine;
class gmThread;
class FxP2P;
class IRender;
struct RBWinchData;

class IThink_RB_Winch : public IThink {
public:
    // Inlined in CreateIThink_RB_Winch
    IThink_RB_Winch() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_effect = 0;
        m_scroll = 0.0f;
        m_topSpeed = 2.0f;
        m_acceleration = 1.0f;
        m_winchRadius = 1.0f;
        m_swayAmount = 0.1f;
        m_swaySpeed = 0.1f;
        m_ropeOffset = 0.25f;
        m_climberPosition.x = 0.0f;
        m_climberPosition.y = 0.0f;
        m_climberPosition.z = 0.0f;
        m_speed = 0.0f;
        m_targetSpeed = 0.0f;
        m_winchAngle = 0.0f;
        m_swayAngle = 0.0f;
        m_ropeVisibleLength = 15.0f;
    }
    virtual ~IThink_RB_Winch();
    virtual void Release();
    // Finds the rope's effect
    virtual bool Activate();
    virtual void Deactivate();
    // Turns the winch and sways the rope
    virtual void Update(float a_dt);

    // Where the rope leaves the winch
    void GetRopePosition(Vector3* a_out);
    void StartWinding();
    void StopWinding();

    /* 0x28 */ float m_ropeLength;
    /* 0x2C */ const char* m_effectName;
    /* 0x30 */ FxP2P* m_effect;  // the effect (FxP2P) that draws the rope
    /* 0x34 */ float m_scroll;             // of the rope's texture
    /* 0x38 */ float m_topSpeed;           // when winding
    /* 0x3C */ float m_acceleration;
    /* 0x40 */ float m_winchRadius;
    /* 0x44 */ float m_swayAmount;  // along x
    /* 0x48 */ float m_swaySpeed;
    /* 0x4C */ float m_ropeOffset;  // along x, from the winch
    /* 0x50 */ Vector3 m_climberPosition;
    /* 0x5C */ float m_speed;
    /* 0x60 */ float m_targetSpeed;
    /* 0x64 */ float m_winchAngle;
    /* 0x68 */ float m_swayAngle;
    /* 0x6C */ float m_ropeVisibleLength;  // drawn this far above and below the climber
};

IThink_RB_Winch* CreateIThink_RB_Winch(GameObject* a_object, RBWinchData* a_data);
// Draws the rope before the winch is drawn
void RB_DrawRope(IRender* a_render);
// Named after their script functions (real); the gmf prefix is made up
int gmfRB_Winch_GetRopeX(gmThread* a_thread);
int gmfRB_Winch_SetRopeVisibleLength(gmThread* a_thread);
void BindRBWinchLib(gmMachine* a_machine);

#endif
