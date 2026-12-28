// Flingin' & Swingin': The player connection object (type 0x45): it copies its data and picks the
// hold its players start at.
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.
#include "game/minigames/downtown/flinginandswingin/FSPlayerConnection.h"
#include "game/util/SplitString.h"
#include "game/minigames/downtown/flinginandswingin/IThink_FS_PlayerConnection.h"
#include <stdlib.h>

// 0x8013A2E0
FSPlayerConnection::FSPlayerConnection(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x8013A388
FSPlayerConnection::~FSPlayerConnection() {
}

// 0x8013A428
bool FSPlayerConnection::Init(World* a_world, ObjectData* a_data) {
    FSPlayerConnectionData* data = static_cast<FSPlayerConnectionData*>(a_data);
    ScriptedObject::Init(a_world, a_data);
    unk80 = data->unk7C;
    m_respawnDrop = data->m_respawnDrop;
    m_respawnHoldTime = data->m_respawnHoldTime;
    m_gravity = data->m_gravity;
    m_pushPower = data->m_pushPower;
    m_brakePower = data->m_brakePower;
    m_dragDelay = data->m_dragDelay;
    m_drag = data->m_drag;
    m_damping = data->m_damping;
    m_highAngle = data->m_highAngle;
    m_highAngleDamping = data->m_highAngleDamping;
    m_deadZoneX = data->m_deadZoneX;
    m_deadZoneY = data->m_deadZoneY;
    m_holdAngle = data->m_holdAngle;
    m_maxSwingSpeed = data->m_maxSwingSpeed;
    m_boostStickX = data->m_boostStickX;
    m_minBoostSpeed = data->m_minBoostSpeed;
    m_maxBoostSpeed = data->m_maxBoostSpeed;
    m_minBoostAngle = data->m_minBoostAngle;
    m_maxBoostAngle = data->m_maxBoostAngle;
    m_cameraMaxFall = data->m_cameraMaxFall;
    m_cameraMinY = data->m_cameraMinY;
    m_cameraMinX = data->m_cameraMinX;
    m_cameraMaxX = data->m_cameraMaxX;
    m_minFlingWait = data->m_minFlingWait;
    m_maxFlingWait = data->m_maxFlingWait;
    m_cameraName = data->m_cameraName;
    m_grabRange = data->m_grabRange;
    m_handHeight = data->m_handHeight;
    m_hangOffset = data->m_hangOffset;
    m_boundsTopLeftName = data->m_boundsTopLeftName;
    m_boundsBottomRightName = data->m_boundsBottomRightName;
    SplitString(String(data->m_startHoldNames), &m_startHoldNames, ",");
    m_think = CreateIThink_FS_PlayerConnection(this, a_data);
    return true;
}

// 0x8013A5AC
void FSPlayerConnection::OnLoaded() {
    GameObject::OnLoaded();
    unsigned int count = m_startHoldNames.m_size;
    m_startHold = m_world->FindObject(m_startHoldNames.m_data[rand() % count].CStr());
}
