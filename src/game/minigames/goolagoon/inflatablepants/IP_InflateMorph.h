#ifndef GAME_IP_INFLATEMORPH_H
#define GAME_IP_INFLATEMORPH_H

#include "engine/objects/parts/Module.h"

class GameObject;
struct AnimControllerEntry;

// Inflatable Pants: Morphs a character's skins by how full its pants are (IP_InflateMorph.cpp).
// The file name is made up (the original's isn't known). The names are made up.

// Gives an object's skins a morph animation and sets how far they're morphed
class IP_InflateMorph {
public:
    IP_InflateMorph();
    // 0x801B992C
    virtual ~IP_InflateMorph() {
    }
    // Morphs a_object's skins by a_fill with the morph animation of a_anim (takes it off if a_anim is NULL)
    void Update(float a_fill, GameObject* a_object, AnimControllerEntry* a_anim);
    // Gives the morph animation to every skin in a_clump
    void SetAnimation(RpClump* a_clump, void* a_animation);

    /* 0x04 */ void* m_animation;
    /* 0x08 */ int m_atomicCount;  // the skins that were given it
    /* 0x0C */ float m_fill;
};

#endif
