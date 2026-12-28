#ifndef GAME_GLPLAYER_H
#define GAME_GLPLAYER_H

#include "engine/objects/GameObject.h"
#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Goo-ladiators: the rider's object (type 0x48).
// The file name is made up (the original's isn't known). The names are made up.

class IThink_GL_Player;

// A player object that remembers where it started
class GLPlayer : public GenericPlayer {
public:
    GLPlayer(const GameObjectHandle& a_handle);
    virtual ~GLPlayer();
    // Also makes its IThink_GL_Player think part
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void AddToUpdateLists();
    virtual bool Unload();
    // Also adds itself to the manager's riders
    virtual void OnLoaded();
    virtual void OnPostLoaded();
    // 0x8014DEDC
    virtual unsigned int GetType() { return GOT_GL_PLAYER; }

    void RememberStart();

    /* 0x80 */ const char* m_hookBoneName;      // the hook holds it by this bone
    /* 0x84 */ const char* m_launcherBoneName;  // the goo launcher is attached to this one
    /* 0x88 */ Vector3 m_startPosition;
    /* 0x94 */ Vector3 m_startFacing;
    /* 0xA0 */ float m_dropHeight;  // how high above the start the hook lets go
};

// The IThink_GL_Player think part of a rider's object (NULL if it has none)
IThink_GL_Player* GL_GetRiderPart(GameObject* a_object);
// Whether that rider is riding, in the arena and not invincible
bool GL_IsTargetable(const GameObject* a_object);

#endif
