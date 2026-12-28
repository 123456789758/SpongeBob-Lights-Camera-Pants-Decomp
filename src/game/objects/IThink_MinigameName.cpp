// The file name is made up (the original's isn't known).
// IThink_MinigameName, the think part of the sample minigame's player, with only an idle
// animation. The animation's name is real; the other names are made up.
// No level places a MinigameExample.
#include "game/objects/IThink_MinigameName.h"
#include "engine/memory/EngineHeap.h"

// 0x800DF3FC
IThink_MinigameName::~IThink_MinigameName() {
}

// 0x800DF480
IThink_MinigameName* CreateIThink_MinigameName(GameObject* a_object, ObjectData* a_data) {
    IThink_MinigameName* part = (IThink_MinigameName*)MemAlloc(sizeof(IThink_MinigameName), 0);
    new (part) IThink_MinigameName;
    part->SetOwner(a_object);
    part->SetUp(reinterpret_cast<IThinkPlayerData*>(a_data), true);
    return part;
}

// 0x800DF544
void IThink_MinigameName::Release() {
    this->~IThink_MinigameName();
    MemFree(this);
}

// 0x800DF588
void IThink_MinigameName::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
}

// 0x800DF5BC
void IThink_MinigameName::OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event) {
    IThinkPlayer::OnAnimationEvent(a_anim, a_event);
}

// Dummy, not in the game: the linker stripped whatever used this string. What it did is unknown.
static const char* dummy() {
    return "MinigameName_ExampleMethod";
}
