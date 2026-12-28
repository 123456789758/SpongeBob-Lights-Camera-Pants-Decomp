// Inflatable Pants: Morphs a character's skins by how full its pants are, and names the player's
// think part's animations.
// The file name is made up (the original's isn't known). The names are made up.

#include "engine/objects/parts/IRenderPart.h"
#include "game/minigames/boatingschool/pedalofhonor/IThink_PH_Player.h"
#include "game/minigames/goolagoon/inflatablepants/IP_InflateMorph.h"
#include "engine/animation/AnimClip.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/RpClump.h"

struct RpGeometry;

extern "C" {
void* RpDMorphGeometryGetNumDMorphTargets(RpGeometry* geometry);
float* RpDMorphAtomicGetDMorphValues(RpAtomic* atomic);
void RpDMorphAtomicSetAnimation(RpAtomic* atomic, void* animation);
}

// 0x801D7720
IP_InflateMorph::IP_InflateMorph() {
    m_animation = 0;
    m_atomicCount = 0;
    m_fill = 0.0f;
}

// 0x801D7744
static RpAtomic* SetSkinAnimation(RpAtomic* a_atomic, void* a_data) {
    IP_InflateMorph* morph = static_cast<IP_InflateMorph*>(a_data);
    if (morph != 0 && RpDMorphGeometryGetNumDMorphTargets(a_atomic->geometry) != 0) {
        RpDMorphAtomicSetAnimation(a_atomic, morph->m_animation);
        morph->m_atomicCount++;
    }
    return a_atomic;
}

// 0x801D77A8
// Sets a skin's first morph value
static RpAtomic* SetSkinMorphValue(RpAtomic* a_atomic, void* a_data) {
    IP_InflateMorph* morph = static_cast<IP_InflateMorph*>(a_data);
    if (morph != 0 && RpDMorphGeometryGetNumDMorphTargets(a_atomic->geometry) != 0) {
        float* values = RpDMorphAtomicGetDMorphValues(a_atomic);
        if (values != 0) {
            *values = morph->m_fill;
        }
    }
    return a_atomic;
}

// 0x801D780C
void IP_InflateMorph::Update(float a_fill, GameObject* a_object, AnimControllerEntry* a_anim) {
    if (a_object->m_render != 0) {
        RpClump* clump = a_object->m_render->GetClump();
        if (clump != 0) {
            if (a_anim != 0) {
                void* animation = a_anim->m_anim != 0 ? a_anim->m_anim->m_morphAnim : 0;
                if (animation != 0 && m_animation != animation) {
                    SetAnimation(clump, animation);
                }
                m_fill = a_fill;
                RpClumpForAllAtomics(clump, SetSkinMorphValue, this);
            } else if (m_animation != 0) {
                SetAnimation(clump, 0);
            }
        }
    }
}

// 0x801D78F4
void IP_InflateMorph::SetAnimation(RpClump* a_clump, void* a_animation) {
    m_animation = a_animation;
    m_atomicCount = 0;
    RpClumpForAllAtomics(a_clump, SetSkinAnimation, this);
    if (a_animation == 0) {
        m_fill = 0.0f;
        RpClumpForAllAtomics(a_clump, SetSkinMorphValue, this);
    }
}
