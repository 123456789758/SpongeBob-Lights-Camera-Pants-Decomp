#ifndef GAME_ITHINK_CHARGE_TURNTABLE_H
#define GAME_ITHINK_CHARGE_TURNTABLE_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "gmThread.h"
#include "gmMachine.h"

// Charge!: the think part of the turntable, which spins and carries whoever stands on it
// (IThink_Charge_Turntable.cpp).
// The file name is made up (the original's isn't known). The name after gmf is real (script), the
// rest made up.

struct IThink_Charge_TurntableData : public ScriptedObjectData {
    /* 0x78 */ float m_radius;
    /* 0x7C */ float m_speed;  // degrees a second
};

class IThink_Charge_Turntable : public IThink {
public:
    IThink_Charge_Turntable()
        : IThink(0, UPDATE_IN_SHOWN_ZONE, 0), m_radius(1.0f), m_speed(0.0f), m_targetSpeed(0.0f), m_angle(0.0f)
    {
    }
    virtual ~IThink_Charge_Turntable();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();

    /* 0x28 */ float m_radius;       // it carries what's nearer than this
    /* 0x2C */ float m_speed;        // radians a second
    /* 0x30 */ float m_targetSpeed;  // m_speed eases towards this
    /* 0x34 */ float m_angle;
};

IThink_Charge_Turntable* CreateIThink_Charge_Turntable(GameObject* a_object, ObjectData* a_data);
// Turns a_object with the turntable if it's on it
extern "C" void Charge_CarryOnTurntable(IThink* a_part, GameObject* a_object, float a_dt);
void BindChargeTurntableLib(gmMachine* a_machine);

// Named after their script functions (real); the gmf prefix is made up
int gmfCharge_SetTurntableSpeed(gmThread* a_thread);

extern gmFunctionEntry s_charge_TurntableLib[1];

#endif
