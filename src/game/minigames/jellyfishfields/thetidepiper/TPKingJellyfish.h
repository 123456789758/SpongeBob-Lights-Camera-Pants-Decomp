#ifndef GAME_TPKINGJELLYFISH_H
#define GAME_TPKINGJELLYFISH_H

#include "game/objects/AnimControlObject.h"
#include "game/system/GameObjectType.h"

// The Tide Piper: King Jellyfish's object (TPKingJellyfish.cpp): its values. Its think part is
// IThink_TP_KingJellyfish.
// The file name is made up (the original's isn't known). The names are made up.

class TPKingJellyfish : public AnimControlObject {
public:
    TPKingJellyfish(const GameObjectHandle& a_handle, int a_type);
    virtual ~TPKingJellyfish();
    virtual bool Init(World* a_world, ObjectData* a_data);
    // 0x802BA05C
    virtual unsigned int GetType() { return GOT_TP_KING_JELLYFISH; }

    /* 0x70 */ const char* m_managerName;  // never read
    /* 0x74 */ float m_hoverHeight;
    /* 0x78 */ float m_bobHeight;
    /* 0x7C */ float m_bobSpeed;
    /* 0x80 */ const char* m_boundBackName;  // objects at two corners of where it wanders
    /* 0x84 */ const char* m_boundFrontName;
    /* 0x88 */ float m_saveRadius;
    /* 0x8C */ float m_zapRadius;
    /* 0x90 */ float m_zapCooldown;
    /* 0x94 */ float unk94;  // radians; loaded from the level, never read
    /* 0x98 */ float m_targetRange;
    /* 0x9C */ float unk9C;  // loaded from the level, never read
    /* 0xA0 */ float unkA0;  // loaded from the level, never read
    /* 0xA4 */ float m_placePeriod;  // between picks of a random place
    /* 0xA8 */ float m_zapStayTime;  // how long it stays still after a zap
    /* 0xAC */ const char* m_hoverStartName;
    /* 0xB0 */ const char* m_hoverEndName;
    // The weights its targets are scored by: netters and pipers
    /* 0xB4 */ float m_sameTargetWeight;
    /* 0xB8 */ float m_netterCaughtWeight;
    /* 0xBC */ float m_netterPerJellyfishWeight;
    /* 0xC0 */ float m_netterDistWeight;
    /* 0xC4 */ float m_netterFacingWeight;
    /* 0xC8 */ float m_netterKingFacingWeight;
    /* 0xCC */ float unkCC;  // loaded from the level, never read
    /* 0xD0 */ float m_piperDistWeight;  // these three are only set with FIX_BUGS (see Init)
    /* 0xD4 */ float m_piperFacingWeight;
    /* 0xD8 */ float m_piperKingFacingWeight;
};

#endif
