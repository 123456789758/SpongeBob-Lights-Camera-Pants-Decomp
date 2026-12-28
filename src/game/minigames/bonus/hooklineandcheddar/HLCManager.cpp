// Hook, Line & Cheddar: The line manager object (type 0x85), which keeps the settings and lists of
// line names from its data and makes the manager's think part.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/bonus/hooklineandcheddar/HLCManager.h"
#include "game/minigames/bonus/hooklineandcheddar/IThink_HLC_Manager.h"
#include "game/effects/FxP2P.h"
#include "game/util/SplitString.h"

inline Vector3::Vector3() {}

// A number from 0 to a_count - 1
static inline unsigned int HLC_Random(unsigned int a_count) {
    return rand() % a_count;
}

// 0x802769A0
HLCManager::HLCManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x80276A34
HLCManager::~HLCManager() {
}

// 0x80276ADC
bool HLCManager::Init(World* world, ObjectData* data) {
    HLCManagerData* managerData = static_cast<HLCManagerData*>(data);
    ScriptedObject::Init(world, data);
    m_cameraName = managerData->m_cameraName;
    m_playAreaLeft = managerData->m_playAreaLeft;
    m_playAreaRight = managerData->m_playAreaRight;
    m_playAreaTop = managerData->m_playAreaTop;
    m_playAreaBottom = managerData->m_playAreaBottom;
    m_minDepth = managerData->m_minDepth;
    m_maxDepth = managerData->m_maxDepth;
    m_playerSize = managerData->m_playerSize;
    m_safetyPauseTime = managerData->m_safetyPauseTime;
    m_safetyStartY = managerData->m_safetyStartY;
    m_mineSinkSpeed = managerData->m_mineSinkSpeed;
    m_mineStartHeight = managerData->m_mineStartHeight;
    m_mineLeaveDepth = managerData->m_mineLeaveDepth;
    m_mineHitRadius = managerData->m_mineHitRadius;
    m_mineBlastRadius = managerData->m_mineBlastRadius;
    SplitString(managerData->m_cheeseLineNames, &m_cheeseLineNames, ",");
    SplitString(managerData->m_safetyLineNames, &m_safetyLineNames, ",");
    SplitString(managerData->m_goldLineNames, &m_goldLineNames, ",");
    m_think = CreateIThink_HLC_Manager(this, data);
    return true;
}

// 0x80276C48
void HLCManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x80276C68
String HLCManager::GetRandomSafetyLineName() {
    return m_safetyLineNames.m_data[HLC_Random(m_safetyLineNames.m_size)];
}
