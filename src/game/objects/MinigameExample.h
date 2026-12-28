#ifndef GAME_MINIGAMEEXAMPLE_H
#define GAME_MINIGAMEEXAMPLE_H

// The file name is made up (the original's isn't known).
// MinigameExample, object type 0x2C: the sample of a minigame's player object. The names are made
// up, after the string "MinigameName_ExampleMethod".
// No level places one.

#include "game/players/PlayerObject.h"

class MinigameExample : public GenericPlayer {
public:
    MinigameExample(const GameObjectHandle& a_handle);
    virtual ~MinigameExample();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
