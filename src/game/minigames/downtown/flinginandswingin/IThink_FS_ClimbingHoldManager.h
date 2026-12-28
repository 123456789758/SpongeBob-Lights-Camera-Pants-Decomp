#ifndef GAME_ITHINK_FS_CLIMBINGHOLDMANAGER_H
#define GAME_ITHINK_FS_CLIMBINGHOLDMANAGER_H

#include "engine/objects/GameObject.h"

// Flingin' & Swingin': The climbing hold manager's think part, which does nothing.
// The file name is made up (the original's isn't known). The names are made up.

class IThink_FS_ClimbingHoldManager : public IThink {
public:
    IThink_FS_ClimbingHoldManager(GameObject* a_object) : IThink(a_object, UPDATE_IN_SHOWN_ZONE, 0) {}
    virtual ~IThink_FS_ClimbingHoldManager();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();
};

IThink* CreateIThink_FS_ClimbingHoldManager(GameObject* a_object, ObjectData* a_data);

#endif
