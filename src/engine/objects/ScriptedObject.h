#ifndef ENGINE_SCRIPTEDOBJECT_H
#define ENGINE_SCRIPTEDOBJECT_H

// The file name is made up (the original's isn't known).
// ScriptedObject, an object of type 2. The names are made up; unknown things keep their address
// names.

#include "engine/objects/ModelObject.h"
#include "game/system/GameObjectType.h"

// What a ScriptedObject is made from: more parts' data
struct ScriptedObjectData : public ModelObjectData {
    /* 0x6C */ PartData* m_scriptData;  // script
    /* 0x70 */ void* m_awareData;
    /* 0x74 */ void* m_soundData;            // sound
};

// A ModelObject that can also have a script, awareness and sound
class ScriptedObject : public ModelObject {
public:
    ScriptedObject(const GameObjectHandle& a_handle, int a_typeFlags);
    virtual ~ScriptedObject();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x80027BCC
    virtual unsigned int GetType() { return GOT_SCRIPTED_OBJECT; }
};

#endif
