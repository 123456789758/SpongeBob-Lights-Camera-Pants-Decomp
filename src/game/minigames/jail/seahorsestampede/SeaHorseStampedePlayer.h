#ifndef GAME_SEAHORSESTAMPEDEPLAYER_H
#define GAME_SEAHORSESTAMPEDEPLAYER_H

#include "game/players/PlayerObject.h"

// Seahorse Stampede: The players' object (SeaHorseStampedePlayer.cpp).
// The file name is made up (the original's isn't known), and so are the names in it.

// A player's object, whose think part is IThink_SeaHorseStampede_Player
class SeaHorseStampedePlayer : public GenericPlayer {
public:
    SeaHorseStampedePlayer(const GameObjectHandle& a_handle);
    virtual ~SeaHorseStampedePlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
