#ifndef GAME_BMPLAYER_H
#define GAME_BMPLAYER_H

#include "game/players/PlayerObject.h"
#include "game/system/GameObjectType.h"

// Beats Me: The object the players and Squilliam join the minigame as (BMPlayer.cpp).
// The file name is made up (the original's isn't known), and so are the names.

class IThink_BM_Player;

class BMPlayer : public GenericPlayer {
public:
    BMPlayer(const GameObjectHandle& a_handle);
    virtual ~BMPlayer();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Load();
    virtual bool Unload();
    virtual void OnLoaded();
    virtual void OnPostLoaded();
    // 0x80209C9C
    virtual unsigned int GetType() { return GOT_BM_PLAYER; }

    // 0x80209C90
    IThink_BM_Player* GetPlayerPart();
    // 0x80209C98
    void OnPreDraw();
};

// The player a_handle is a handle to (NULL if that's been freed)
inline BMPlayer* BM_GetPlayer(GameObjectHandle a_handle) {
    GameObject* object = GetObject(a_handle);
    if (object != 0) {
        return static_cast<BMPlayer*>(object);
    }
    return 0;
}

inline IThink_BM_Player* BM_GetPlayerPart(const GameObjectHandle& a_handle) {
    return BM_GetPlayer(a_handle)->GetPlayerPart();
}

#endif
