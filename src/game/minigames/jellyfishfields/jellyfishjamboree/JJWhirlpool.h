#ifndef GAME_JJWHIRLPOOL_H
#define GAME_JJWHIRLPOOL_H

// Jellyfish Jamboree: The whirlpool object, type 0x56 (JJWhirlpool.cpp).
// The file name is made up (the original's isn't known). The names are made up; unknown things keep
// their address names.

#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

class IThink_JJ_Whirlpool;

// An object whose think part is the whirlpool
class JJWhirlpool : public ScriptedObject {
public:
    JJWhirlpool(const GameObjectHandle& a_handle);
    virtual ~JJWhirlpool();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    // Keeps its starting scale
    virtual void OnLoaded();
    virtual void OnPostLoaded();
    // 0x80193824
    virtual unsigned int GetType() { return GOT_JJ_WHIRLPOOL; }

    IThink_JJ_Whirlpool* GetThink() const;

    /* 0x70 */ Vector3 m_startScale;
    /* 0x7C */ Array<int> unk7C;  // never used
};

// The think part of a whirlpool object
inline IThink_JJ_Whirlpool* JJ_GetWhirlpoolThink(GameObject* a_object) {
    return static_cast<JJWhirlpool*>(a_object)->GetThink();
}

#endif
