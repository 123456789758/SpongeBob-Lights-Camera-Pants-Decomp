#ifndef ENGINE_CUTSCENEOBJECT_H
#define ENGINE_CUTSCENEOBJECT_H

// The file name is made up (the original's isn't known).
// The object type that plays a cut scene (CutSceneObject.cpp). The names are made up (after the
// scripts' CutScenePlay); unknown things keep their address names.

#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// What an object of type 8 is made from
struct CutSceneObjectData : public ObjectData {
    /* 0x60 */ PartData* m_scriptData;  // what its script is made from
    // The scene's file (it isn't made without one)
    /* 0x64 */ const char* m_fileName;
    // The near and far planes of the scene's camera
    /* 0x68 */ float m_nearPlane;
    /* 0x6C */ float m_farPlane;
};

// An object of type 8 (its part, the cut scene player, is made by CutScenePlayer.cpp)
class CutSceneObject : public GameObject {
public:
    CutSceneObject(const GameObjectHandle& a_handle, int a_type);
    virtual ~CutSceneObject();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x80026ACC
    virtual unsigned int GetType() { return GOT_CUT_SCENE_OBJECT; }

    /* 0x70 */ float m_nearPlane;
    /* 0x74 */ float m_farPlane;
    /* 0x78 */ const char* m_fileName;
};

#endif
