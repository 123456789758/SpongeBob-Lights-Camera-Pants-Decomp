#ifndef GAME_ITHINK_HLC_PLAYERPANTS_H
#define GAME_ITHINK_HLC_PLAYERPANTS_H

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/macros.h"

// Hook, Line & Cheddar: The stretching pants' think part (IThink_HLC_PlayerPants.cpp).
// The file name is made up (the original's isn't known). The names are made up.

struct HLCPlayerPantsData;
class IThinkHLCPlayer;

// The pants' animations
enum HLCPantsAnim {
    HLC_PANTS_STRETCH,
    HLC_PANTS_RETRACT,
    HLC_PANTS_ANIM_COUNT
};

// Keeps the pants on a player's bone while they stretch down to it, then retracts them
class IThink_HLC_PlayerPants : public IThink {
public:
    IThink_HLC_PlayerPants()
        : IThink(0, UPDATE_BY_OWNER, 0), m_startY(0.0f), m_isStretching(false), m_isRetracting(false) {
        m_player.m_value = 0;
        m_animController.SetBlendTimes(0.1f, 0.1f);
        m_animController.m_owner = (AnimControllerOwner*)this;
        m_animController.m_setupCallback = NameAnimations;
        for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
            m_animController.AddEntry(&m_anims[i]);
        }
        m_animController.Reset();
    }
    virtual ~IThink_HLC_PlayerPants();
    virtual void Update(float dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    static void NameAnimations(void* a_pants);
    // The player they're on, and that player's think part
    GameObject* GetPlayerObject();
    class IThinkHLCPlayer* GetPlayer();
    void Stretch(GameObject* a_player, float a_startY);
    void Retract();

    /* 0x28 */ AnimController m_animController;
    /* 0x100 */ AnimControllerEntry m_anims[HLC_PANTS_ANIM_COUNT];
    /* 0x160 */ GameObjectHandle m_player;
    /* 0x164 */ float m_startY;  // where the player was hooked
    /* 0x168 */ bool m_isStretching;
    /* 0x169 */ bool m_isRetracting;
};

// Makes the pants' think part
IThink_HLC_PlayerPants* CreateIThink_HLC_PlayerPants(GameObject* a_object, HLCPlayerPantsData* a_data);

#endif
