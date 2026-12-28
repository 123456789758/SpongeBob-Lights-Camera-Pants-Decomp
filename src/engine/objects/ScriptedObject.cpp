// The file name is made up (the original's isn't known).
// ScriptedObject, an object of type 2: a ModelObject that can also have more kinds of movement, a
// script, awareness and sound. The names are made up; unknown things keep their address names.
#include "engine/objects/GameObject.h"
#include "engine/world/World.h"
#include "engine/objects/ModelObject.h"
#include "engine/objects/ScriptedObject.h"
#include "engine/objects/parts/IAware.h"

// 0x80027A14
ScriptedObject::ScriptedObject(const GameObjectHandle& a_handle, int a_typeFlags)
    : ModelObject(a_handle, a_typeFlags | TYPE_FLAG_SCRIPTED_OBJECT) {}

// 0x80027A5C
ScriptedObject::~ScriptedObject() {}

// 0x80027AC4
bool ScriptedObject::Init(World* a_world, ObjectData* a_data) {
    ScriptedObjectData* data = static_cast<ScriptedObjectData*>(a_data);
    ModelObject::Init(a_world, a_data);
    if (data->m_moveData != 0) {
        if (data->m_moveData->m_kind == 2) {
            m_move = CreateIMoveBiPed(this, data->m_moveData);
        } else if (data->m_moveData->m_kind == 4) {
            m_move = CreateIMoveFly(this, data->m_moveData);
        }
    }
    if (data->m_scriptData != 0) {
        m_script = CreateIScript(this, data->m_scriptData, data->FindChunk(0xA0006));
    }
    if (data->m_awareData != 0) {
        m_aware = CreateIAware(this, data->m_awareData);
        SetIAwareManager(a_world->m_awareness, m_aware);
    }
    if (data->m_soundData != 0) {
        m_sound = CreateISound(a_world->m_sounds, this, data->m_soundData);
    }
    return true;
}
