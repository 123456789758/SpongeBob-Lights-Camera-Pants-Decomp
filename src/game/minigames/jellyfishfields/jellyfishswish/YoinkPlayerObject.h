#ifndef GAME_YOINKPLAYEROBJECT_H
#define GAME_YOINKPLAYEROBJECT_H

#include "game/players/PlayerObject.h"

// Jellyfish Swish: The player object (type 0x7C, YoinkPlayerObject.cpp), whose think part is in
// IThink_YoinkPlayer.cpp.
// The file name is made up (the original's isn't known). The names are made up.

class YoinkPlayerObject : public GenericPlayer {
public:
    YoinkPlayerObject(const GameObjectHandle& a_handle);
    virtual ~YoinkPlayerObject();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual unsigned int GetType();
};

#endif
