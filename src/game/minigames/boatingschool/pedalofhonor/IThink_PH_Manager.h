#ifndef GAME_ITHINK_PH_MANAGER_H
#define GAME_ITHINK_PH_MANAGER_H

#include "engine/objects/GameObject.h"
#include "game/system/CallScriptFunction.h"
#include "gmVector3Lib.h"

class gmMachine;

// Pedal of Honor: The ramp manager's think part, which keeps the ramps that the scripts register.
// The file name is made up (the original's isn't known), as are the names; unknown things keep
// their address names.

enum {
    PH_LANE_COUNT = 4,
    PH_RAMP_TYPE_COUNT = 3  // small, medium, large
};

struct PH_RampType {
    /* 0x00 */ float m_length;
    /* 0x04 */ float m_width;
    /* 0x08 */ float m_boostScale;  // on the player's top speed
    /* 0x0C */ float m_boostTime;
    /* 0x10 */ float m_jumpSpeed;  // upwards
    /* 0x14 */ int m_points;
};

// A registered ramp
struct PH_Ramp {
    PH_Ramp(String a_name);

    /* 0x00 */ Vector3Inline m_position;  // x is its far end, where the jump starts
    /* 0x0C */ int m_type;
    /* 0x10 */ String m_name;
};

// 0x801D2C24
inline PH_Ramp::PH_Ramp(String a_name) {
    m_position.x = m_position.y = m_position.z = 0.0f;
    m_type = 0;
    m_name = a_name;
}

// What a ramp search finds
struct PH_RampHit {
    /* 0x00 */ int m_type;
    /* 0x04 */ float m_jumpSpeed;
    /* 0x08 */ float m_boostScale;
    /* 0x0C */ float m_boostTime;
    /* 0x10 */ float m_takeOffX;
    /* 0x14 */ int m_points;
};

// What the manager's think part is made from
struct IThink_PH_ManagerData : public ObjectData {
    /* 0x60 */ PartData* m_scriptData;
    /* 0x64 */ PH_RampType m_rampTypes[PH_RAMP_TYPE_COUNT];
};

// The ramps of each lane, sorted by x
class IThink_PH_Manager : public IThink {
public:
    // Inlined in its factory, so it has no address of its own
    IThink_PH_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    }
    virtual ~IThink_PH_Manager();
    virtual void Release();
    virtual bool Activate();
    virtual void Update(float a_dt);

    // The ramp a_position is on
    bool FindRampAt(Vector3Inline* a_position, int a_lane, PH_RampHit* a_out);
    // The first ramp that a_position is on, or that's still ahead
    bool FindNextRamp(Vector3Inline* a_position, int a_lane, Vector3Inline* a_out);
    // Registers the ramp at the object with the given name
    bool RegisterRamp(const String& a_name, int a_lane, int a_type);

    /* 0x28 */ PH_RampType m_rampTypes[PH_RAMP_TYPE_COUNT];
    /* 0x70 */ Array<PH_Ramp*> m_ramps[PH_LANE_COUNT];
};

// 0x801D2874
// Calls the object's script function a_name about a ramp
inline void PH_CallScriptRamp(const GameObject* a_object, const char* a_name, const Vector3Inline& a_position,
                              const float& a_length, const float& a_width, const String& a_zoneName,
                              const int& a_type) {
    if (BeginScriptCall(a_object, a_name)) {
        gmCallScript::AddParamUser(
            gmVector3_Create(gmCallScript::Thread()->GetMachine(), &a_position.x));
        gmCallScript::AddParamFloat(a_length);
        gmCallScript::AddParamFloat(a_width);
        gmCallScript::AddParamString(a_zoneName.CStr());
        gmCallScript::AddParamInt(a_type);
        gmCallScript::End();
    }
}

IThink_PH_Manager* CreateIThink_PH_Manager(GameObject* a_object, ObjectData* a_data);
void BindPHManagerLib(gmMachine* a_machine);

#endif
