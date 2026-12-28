// Hook, Line & Cheddar: The fishing line object (type 0x87), which makes the line's think part (see
// IThinkHLCLine.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCPlayer.h"
#include "game/minigames/bonus/hooklineandcheddar/HLCLine.h"
#include "game/minigames/bonus/hooklineandcheddar/IThinkHLCLine.h"
#include "game/effects/FxP2P.h"

inline Vector3::Vector3() {}

inline Vector3 operator+(const RwV3d& a_first, const Vector3& a_second) {
    return Vector3(a_first.x + a_second.x, a_first.y + a_second.y, a_first.z + a_second.z);
}

// 0x802765C8
HLCLine::HLCLine(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x80276628
HLCLine::~HLCLine() {
}

// 0x802766A0
bool HLCLine::Init(World* world, ObjectData* data) {
    HLCLineData* lineData = static_cast<HLCLineData*>(data);
    ScriptedObject::Init(world, data);
    m_managerName = lineData->m_managerName;
    m_lineEffect = (FxP2P*)FindResourceIndex(lineData->m_lineEffectName);
    m_kind = lineData->m_kind;
    unk7C = lineData->unk84;
    unk80 = lineData->unk88;
    m_releaseMin = lineData->m_releaseMin;
    m_releaseMax = lineData->m_releaseMax;
    m_detachedRise = lineData->m_detachedRise;
    m_respawnRise = lineData->m_respawnRise;
    m_safetyRise = lineData->m_safetyRise;
    m_safetyLeave = lineData->m_safetyLeave;
    m_goldRise = lineData->m_goldRise;
    m_steerAccel = lineData->m_steerAccel;
    m_steerDrag = lineData->m_steerDrag;
    m_steerSpeeds = lineData->m_steerSpeeds;
    m_reelPitches = lineData->m_reelPitches;
    m_gentleFall = lineData->m_gentleFall;
    m_fastFall = lineData->m_fastFall;
    m_freeSway = lineData->m_freeSway;
    m_riddenSway = lineData->m_riddenSway;
    m_attachRadius = lineData->m_attachRadius;
    m_hookRadius = lineData->m_hookRadius;
    m_warnRadius = lineData->m_warnRadius;
    m_chargeRange = lineData->m_chargeRange;
    m_hookCharge = lineData->m_hookCharge;
    m_loadUp = lineData->m_loadUp;
    m_loadDown = lineData->m_loadDown;
    m_think = CreateIThinkHLCLine(this, data);
    if (m_render != 0) {
        m_render->m_preDraw = IThinkHLCLine::DrawLine;
    }
    return true;
}

// 0x80276948
// The line's effect is loaded now: looks it up by its index
void HLCLine::OnLoaded() {
    m_lineEffect = (FxP2P*)GetResourceData((int)m_lineEffect);
    GameObject::OnLoaded();
}
