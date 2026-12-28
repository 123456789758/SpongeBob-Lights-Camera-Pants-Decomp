#ifndef GAME_ANIMCONTROLOBJECT_H
#define GAME_ANIMCONTROLOBJECT_H

// The file name is made up (the original's isn't known).
// AnimControlObject, object type 0x40: a scripted object whose think part blends three animations.
// The names are made up.

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

class AnimControlObject : public ScriptedObject {
public:
    AnimControlObject(const GameObjectHandle& a_handle, int a_type);
    virtual ~AnimControlObject();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x8012772C
    virtual unsigned int GetType() { return GOT_ANIM_CONTROL_OBJECT; }
};

#endif
