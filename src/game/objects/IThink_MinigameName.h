#ifndef GAME_ITHINK_MINIGAMENAME_H
#define GAME_ITHINK_MINIGAMENAME_H

// The file name is made up (the original's isn't known).
// IThink_MinigameName, MinigameExample's think part: the sample of a minigame's player, with only
// an idle animation. The names are made up, after the string "MinigameName_ExampleMethod".
// No level places a MinigameExample.

#include "game/players/IThinkPlayer.h"

class IThink_MinigameName : public IThinkPlayer {
public:
    enum { ANIM_IDLE, ANIM_COUNT };

    IThink_MinigameName() {}
    virtual ~IThink_MinigameName();
    virtual void Release();
    // 0x800DF5EC
    virtual AnimControllerEntry* GetAnimations(int* a_count) {
        *a_count = ANIM_COUNT;
        return m_anims;
    }
    virtual void NameAnimations();
    virtual void OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event);

    /* 0x39C */ AnimControllerEntry m_anims[ANIM_COUNT];
};

IThink_MinigameName* CreateIThink_MinigameName(GameObject* a_object, ObjectData* a_data);

#endif
