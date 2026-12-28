#ifndef GAME_ITHINK_MM_MACHINE_H
#define GAME_ITHINK_MM_MACHINE_H

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/objects/parts/Module.h"
#include "engine/input/Gamepad.h"
#include "game/objects/IThink_AnimControl.h"

// Machine Meltdown: the think part of a machine, which breaks down and is fixed, and its script
// functions (IThink_MM_Machine.cpp).
// The file name is made up (the original's isn't known). The names after gmf are real (scripts),
// the rest made up; unknown things keep their address names.

class gmThread;
class gmMachine;

struct IThink_MM_MachineData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
    /* 0x7C */ float m_efficiency;  // to start with
    /* 0x80 */ float m_decayRate;   // lost per second
    /* 0x84 */ const char* m_managerName;
    /* 0x88 */ const char* m_generatorName;  // its own name for the generator itself
    /* 0x8C */ const char* m_triggerName;
    /* 0x90 */ const char* m_secondTriggerName;
    /* 0x94 */ const char* m_curveName;  // shapes the displayed efficiency
};

// A machine is broken at efficiency 0, and a broken generator stops the others too. Its animations
// blend from working to broken by its efficiency.
class IThink_MM_Machine : public IThink_AnimControl {
public:
    // (inlined into the maker; it has no address of its own)
    IThink_MM_Machine() {
        unk1A0 = 0;
        m_generator = 0;
        m_trigger = 0;
        m_secondTrigger = 0;
        m_curve = 0;
        m_lastEfficiency = 1.0f;
        m_efficiency = 1.0f;
        m_repair = 0.0f;
        m_displayEfficiency = 1.0f;
        m_decayDelay = -1.0f;
        SetUpController();
    }
    virtual ~IThink_MM_Machine();
    virtual bool Activate();
    virtual void Update(float a_dt);
    virtual void Release();
    virtual void Deactivate();

    /* 0x1A0 */ GameObjectHandle unk1A0;       // cleared, never read
    /* 0x1A4 */ GameObjectHandle m_generator;  // empty on the generator itself
    /* 0x1A8 */ const char* m_managerName;
    /* 0x1AC */ const char* m_generatorName;
    /* 0x1B0 */ const char* m_triggerName;
    /* 0x1B4 */ const char* m_secondTriggerName;
    /* 0x1B8 */ GameObjectHandle m_trigger;  // where it's repaired from
    /* 0x1BC */ GameObjectHandle m_secondTrigger;  // for the other player
    /* 0x1C0 */ float m_decayRate;
    /* 0x1C4 */ Curve* m_curve;
    /* 0x1C8 */ float m_lastEfficiency;
    /* 0x1CC */ float m_efficiency;  // 0 to 1
    /* 0x1D0 */ float m_repair;      // given, not applied yet
    /* 0x1D4 */ float m_displayEfficiency;  // follows m_efficiency smoothly
    /* 0x1D8 */ float m_decayDelay;  // no decay until this is below 0
};

IThink_MM_Machine* CreateIThink_MM_Machine(GameObject* a_object, IThink_MM_MachineData* a_data);
// Calls a function of the machine's script
void MM_CallScript(IThink_MM_Machine* a_machine, const char* a_name);
// Registers the script functions
void BindMMMachineLib(gmMachine* a_machine);

#endif
