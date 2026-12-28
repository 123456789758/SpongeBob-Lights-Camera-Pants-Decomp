#ifndef GAME_GOALIE_H
#define GAME_GOALIE_H

// The file name is made up (the original's isn't known).
// The goalie object. The names are made up (after its goalie_ animations in the level data).

#include "engine/objects/ScriptedObject.h"

struct GoalieData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
};

// A character that patrols (IThink_Patrol); object type 0x23
class Goalie : public ScriptedObject {
public:
    Goalie(const GameObjectHandle& a_handle);
    virtual ~Goalie();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
    // Gives the blender the animation set
    void LoadAnimationSet();

    /* 0x70 */ const char* m_animSetName;
};

#endif
