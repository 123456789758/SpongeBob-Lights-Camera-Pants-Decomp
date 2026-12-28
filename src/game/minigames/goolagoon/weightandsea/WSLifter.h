#ifndef GAME_WSLIFTER_H
#define GAME_WSLIFTER_H

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Weight & Sea: The lifters' object, one for Larry and one for the whale, Don (WSLifter.cpp). The file
// name and the names in it are made up.

class WSLifter : public GenericPlayer {
public:
    WSLifter(const GameObjectHandle& a_handle);
    virtual ~WSLifter();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x8019D5E0
    virtual unsigned int GetType() { return GOT_WS_LIFTER; }
};

#endif
