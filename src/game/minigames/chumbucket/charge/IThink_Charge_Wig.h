#ifndef GAME_ITHINK_CHARGE_WIG_H
#define GAME_ITHINK_CHARGE_WIG_H

#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/ModelObject.h"

// Charge!: the think part of the charge wig (IThink_Charge_Wig.cpp), a leftover: no level places
// or creates one. It would stand up and crackle with lightning as the player fills up.
// The file name is made up (the original's isn't known), and so are the names; "wig" follows the
// animation set spongebobchargewig.ant. Unknown things keep their address names.

class IRender;
class FxP2P;

// The wig's object data, after what every model object's has
struct IThink_Charge_WigData : public ModelObjectData {
    /* 0x6C */ const char* m_animSetName;
    /* 0x70 */ int unk70;               // only copied to unk160
    /* 0x74 */ const char* m_boneName;  // the player's bone it hangs from
    /* 0x78 */ float m_offsetX;
    /* 0x7C */ float m_offsetY;
    /* 0x80 */ float m_offsetZ;
    /* 0x84 */ float m_angleX;  // the angles are in degrees
    /* 0x88 */ float m_angleY;
    /* 0x8C */ float m_angleZ;
    /* 0x90 */ const char* m_lightningName;      // the effect
    /* 0x94 */ const char* m_startBoneName;      // the lightning goes from this bone of the wig
    /* 0x98 */ const char* m_endBoneName;        // to this one
    /* 0x9C */ float m_lowCharge;                // no lightning below this charge
    /* 0xA0 */ int m_lowCount;                   // lines of lightning up to m_midCharge
    /* 0xA4 */ float m_midCharge;
    /* 0xA8 */ int m_midCount;                   // up to m_highCharge
    /* 0xAC */ float m_highCharge;
    /* 0xB0 */ int m_highCount;                  // from there on
};

class IThink_Charge_Wig : public IThink {
public:
    enum Anim { ANIM_EMPTY, ANIM_FULL, ANIM_COUNT };

    IThink_Charge_Wig();
    virtual ~IThink_Charge_Wig();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    /* 0x28 */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x88 */ AnimController m_animController;
    /* 0x160 */ int unk160;  // copied from the object data, never read
    /* 0x164 */ const char* m_boneName;
    /* 0x168 */ float m_offsetX;
    /* 0x16C */ float m_offsetY;
    /* 0x170 */ float m_offsetZ;
    /* 0x174 */ float m_angleX;
    /* 0x178 */ float m_angleY;
    /* 0x17C */ float m_angleZ;
    /* 0x180 */ GameObjectHandle m_player;
    /* 0x184 */ float m_level;  // follows the player's charge
    /* 0x188 */ FxP2P* m_lightning;
    /* 0x18C */ const char* m_lightningName;
    /* 0x190 */ const char* m_startBoneName;
    /* 0x194 */ const char* m_endBoneName;
    /* 0x198 */ float m_lowCharge;
    /* 0x19C */ int m_lowCount;
    /* 0x1A0 */ float m_midCharge;
    /* 0x1A4 */ int m_midCount;
    /* 0x1A8 */ float m_highCharge;
    /* 0x1AC */ int m_highCount;
};

IThink_Charge_Wig* CreateIThink_Charge_Wig(GameObject* a_object, IThink_Charge_WigData* a_data);

// The wig's pre-draw callback: makes the lightning
void Charge_PreDrawWig(IRender* a_part);

#endif
