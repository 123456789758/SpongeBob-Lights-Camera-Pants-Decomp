// The Tide Piper: King Jellyfish's object: copies its values from the object data and gets the
// think part (IThink_TP_KingJellyfish.cpp).
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/jellyfishfields/thetidepiper/TPKingJellyfish.h"
#include "game/minigames/jellyfishfields/thetidepiper/IThink_TP_KingJellyfish.h"
#include "game/system/SBZone.h"
#include "engine/input/Gamepad.h"

// 0x802B9E6C
TPKingJellyfish::TPKingJellyfish(const GameObjectHandle& a_handle, int a_type)
    : AnimControlObject(a_handle, a_type), m_managerName(0), m_boundBackName(0), m_boundFrontName(0),
      m_hoverStartName(0), m_hoverEndName(0)
{
#if AVOID_UB
    m_piperDistWeight = m_piperFacingWeight = m_piperKingFacingWeight = 0.0f;
#endif
}

// 0x802B9EC8
TPKingJellyfish::~TPKingJellyfish()
{
}

struct TPKingJellyfishData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;  // AnimControlObject's
    /* 0x7C */ const char* m_managerName;
    /* 0x80 */ float m_hoverHeight;
    /* 0x84 */ float m_bobHeight;
    /* 0x88 */ float m_bobSpeed;
    /* 0x8C */ const char* m_boundBackName;
    /* 0x90 */ const char* m_boundFrontName;
    /* 0x94 */ float m_saveRadius;
    /* 0x98 */ float m_zapRadius;
    /* 0x9C */ float m_zapCooldown;
    /* 0xA0 */ float unkA0;  // only copied to unk94
    /* 0xA4 */ float m_targetRange;
    /* 0xA8 */ float unkA8;  // only copied to unk9C
    /* 0xAC */ float unkAC;  // only copied to unkA0
    /* 0xB0 */ float m_placePeriod;
    /* 0xB4 */ const char* m_hoverStartName;
    /* 0xB8 */ const char* m_hoverEndName;
    /* 0xBC */ float m_sameTargetWeight;
    /* 0xC0 */ float m_netterCaughtWeight;
    /* 0xC4 */ float m_netterPerJellyfishWeight;
    /* 0xC8 */ float m_netterDistWeight;
    /* 0xCC */ float m_netterFacingWeight;
    /* 0xD0 */ float m_netterKingFacingWeight;
    // Without FIX_BUGS, Init puts all four into unkCC; the last three are meant for the members of the same names
    /* 0xD4 */ float unkD4;  // only copied to unkCC
    /* 0xD8 */ float m_piperDistWeight;
    /* 0xDC */ float m_piperFacingWeight;
    /* 0xE0 */ float m_piperKingFacingWeight;
    /* 0xE4 */ float m_zapStayTime;
};

// 0x802B9F30
bool TPKingJellyfish::Init(World* a_world, ObjectData* a_data)
{
    AnimControlObject::Init(a_world, a_data);
    const TPKingJellyfishData* kingData = (const TPKingJellyfishData*)a_data;
    m_managerName = kingData->m_managerName;
    m_hoverHeight = kingData->m_hoverHeight;
    m_bobHeight = kingData->m_bobHeight;
    m_bobSpeed = kingData->m_bobSpeed;
    m_boundBackName = kingData->m_boundBackName;
    m_boundFrontName = kingData->m_boundFrontName;
    m_saveRadius = kingData->m_saveRadius;
    m_zapRadius = kingData->m_zapRadius;
    m_zapCooldown = kingData->m_zapCooldown;
    unk94 = 0.017453292f * kingData->unkA0;
    m_targetRange = kingData->m_targetRange;
    unk9C = kingData->unkA8;
    unkA0 = kingData->unkAC;
    m_placePeriod = kingData->m_placePeriod;
    m_hoverStartName = kingData->m_hoverStartName;
    m_hoverEndName = kingData->m_hoverEndName;
    m_sameTargetWeight = kingData->m_sameTargetWeight;
    m_netterCaughtWeight = kingData->m_netterCaughtWeight;
    m_netterPerJellyfishWeight = kingData->m_netterPerJellyfishWeight;
    m_netterDistWeight = kingData->m_netterDistWeight;
    m_netterFacingWeight = kingData->m_netterFacingWeight;
    m_netterKingFacingWeight = kingData->m_netterKingFacingWeight;
    //! @bug: all four go into unkCC, so m_piperDistWeight, m_piperFacingWeight and
    //! m_piperKingFacingWeight are never set: the King scores pipers with leftover memory
    unkCC = kingData->unkD4;
#if FIX_BUGS
    m_piperDistWeight = kingData->m_piperDistWeight;
    m_piperFacingWeight = kingData->m_piperFacingWeight;
    m_piperKingFacingWeight = kingData->m_piperKingFacingWeight;
#else
    unkCC = kingData->m_piperDistWeight;
    unkCC = kingData->m_piperFacingWeight;
    unkCC = kingData->m_piperKingFacingWeight;
#endif
    m_zapStayTime = kingData->m_zapStayTime;
    m_think = CreateIThink_TP_KingJellyfish(this, a_data);
    return true;
}
