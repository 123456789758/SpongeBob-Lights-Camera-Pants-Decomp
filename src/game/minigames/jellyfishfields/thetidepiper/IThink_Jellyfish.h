#ifndef GAME_ITHINK_JELLYFISH_H
#define GAME_ITHINK_JELLYFISH_H

#include "engine/objects/GameObject.h"

// The Tide Piper: The jellyfish's think part (IThink_Jellyfish.cpp): swimming in strokes and
// squashing as it does. Jellyfish Jamboree's jellyfish build on it.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real; the other names are made up.

class gmThread;
class gmMachine;
struct JellyfishData;

// The values the Tide Piper's script gives m_state (it never sets following or fleeing)
enum TP_JellyfishState {
    TP_JELLYFISH_SWARMING = 1,
    TP_JELLYFISH_WANDERING,
    TP_JELLYFISH_FOLLOWING,
    TP_JELLYFISH_FLEEING,
    TP_JELLYFISH_EXITING
};

// Speeds the mover up during the thrust part of the swim animation, and slows it the rest
class IThink_Jellyfish : public IThink {
public:
    IThink_Jellyfish();
    virtual ~IThink_Jellyfish();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x800DC058
    virtual bool TellsPlayersItTouches() { return true; }

    // Takes the values from the object's data
    void SetData(JellyfishData* a_data);
    // Sets the speed of the thrust animation
    void SetThrustAnimSpeed(float a_speed);
    // The thrust animation's length (0 until the model's there)
    float GetThrustAnimLength();
    // The time in the thrust animation (-1 if there's no model)
    float GetThrustAnimTime();

    /* 0x28 */ char unk28;                // set to 0, never read
    /* 0x2C */ float m_thrustAnimLength;  // 0 until it's asked for with a model
    /* 0x30 */ const char* m_thrustAnimName;
    // The part of the animation it thrusts in, as fractions (it may wrap past the end)
    /* 0x34 */ float m_thrustStart;
    /* 0x38 */ float m_thrustStop;
    /* 0x3C */ float m_thrustAccel;  // the acceleration while thrusting
    /* 0x40 */ float m_thrustDecel;  // and the rest of the time
    // The squash at m_squashPhase, across and along
    /* 0x44 */ float m_squashWidth;
    /* 0x48 */ float m_squashLength;
    /* 0x4C */ float m_squashPhase;
    /* 0x50 */ int m_state;
};

IThink_Jellyfish* CreateIThink_Jellyfish(GameObject* a_object, JellyfishData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfJellyfishGetState(gmThread* a_thread);
int gmfJellyfishSetState(gmThread* a_thread);
int gmfJellyfishSetThrustAnimStart(gmThread* a_thread);
int gmfJellyfishSetThrustAnimStop(gmThread* a_thread);
int gmfJellyfishSetThrustAccel(gmThread* a_thread);
int gmfJellyfishSetThrustDecel(gmThread* a_thread);
void BindJellyfishLib(gmMachine* a_machine);

#endif
