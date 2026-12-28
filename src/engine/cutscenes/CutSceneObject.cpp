// The file name is made up (the original's isn't known).
// An object of type 8: set up from its data, it takes a cut scene player part (made by
// CutScenePlayer.cpp). The names are made up.
#include "engine/objects/GameObject.h"
#include "engine/world/World.h"
#include "engine/cutscenes/CutSceneObject.h"
#include "engine/cutscenes/CutScenePlayer.h"

// The cut scene object whose scene is playing (NULL if none)
GameObject* g_cutSceneObject;

// 0x80026928
CutSceneObject::CutSceneObject(const GameObjectHandle& a_handle, int a_type)
    : GameObject(a_handle, a_type | TYPE_FLAG_CUT_SCENE_OBJECT) {
    m_fileName = 0;
}

// 0x80026978
CutSceneObject::~CutSceneObject() {}

// 0x800269E0
bool CutSceneObject::Init(World* a_world, ObjectData* a_data) {
    CutSceneObjectData* cutSceneData = static_cast<CutSceneObjectData*>(a_data);
    if (cutSceneData->m_fileName == 0 || *cutSceneData->m_fileName == '\0') {
        return false;
    }
    if (!GameObject::Init(a_world, a_data)) {
        return false;
    }
    if (cutSceneData->m_scriptData != 0) {
        m_script = CreateIScript(this, cutSceneData->m_scriptData, cutSceneData->FindChunk(0xA0006));
    }
    m_nearPlane = cutSceneData->m_nearPlane;
    m_farPlane = cutSceneData->m_farPlane;
    m_fileName = cutSceneData->m_fileName;
    SetThink(new CutScenePlayer(this));
    return true;
}
