#ifndef GAME_MOPPLAYER_H
#define GAME_MOPPLAYER_H

#include "game/players/PlayerObject.h"

// Mother of Pearl: The player object (type 0x7E, MOPPlayer.cpp), whose think part is in
// IThink_MOP_Player.cpp.
// The file name is made up (the original's isn't known). The names are made up.

class MOPPlayer : public GenericPlayer {
public:
    MOPPlayer(const GameObjectHandle& a_handle);
    virtual ~MOPPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
