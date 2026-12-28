#ifndef GAME_JJJELLYFISH_H
#define GAME_JJJELLYFISH_H

#include "engine/objects/GameObject.h"
#include "game/minigames/jellyfishfields/thetidepiper/Jellyfish.h"

// Jellyfish Jamboree: The jellyfish object (JJJellyfish.cpp): The Tide Piper's, with a size and its
// own think part.
// The file name is made up (the original's isn't known). The names are made up, except the names of
// the values read from the script (real (script)).

class IThink_JJ_Jellyfish;

enum JJ_JellyfishSize {
    JJ_JELLYFISH_SMALL,
    JJ_JELLYFISH_MEDIUM,
    JJ_JELLYFISH_LARGE,
    JJ_JELLYFISH_SIZE_COUNT
};

// The minigame's jellyfish (GOT_JJ_JELLYFISH)
class JJJellyfish : public Jellyfish {
public:
    JJJellyfish(const GameObjectHandle& a_handle);
    virtual ~JJJellyfish();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual void OnPostLoaded();
    virtual unsigned int GetType();

    void SetModelScale(float a_scale);

    /* 0x80 */ int m_size;  // a JJ_JellyfishSize
    /* 0x84 */ float m_scale;  // the scale it's drawn at
};

// Sets a jellyfish's size, and scales its model once it's loaded
void JJ_SetJellyfishSize(GameObject* a_jellyfish, int a_size);
// Scales a jellyfish's matrix along each of its axes
void JJ_SquashJellyfish(GameObject* a_jellyfish, const Vector3* a_scale);

// The think part of a jellyfish
IThink_JJ_Jellyfish* JJ_GetJellyfishThink(GameObject* a_object);

#endif
