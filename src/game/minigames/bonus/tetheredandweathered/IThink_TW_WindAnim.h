#ifndef GAME_ITHINK_TW_WINDANIM_H
#define GAME_ITHINK_TW_WINDANIM_H

#include "game/objects/IThink_AnimControl.h"

// Tethered & Weathered: The think part that blends an object's animations by the manager's wind
// (IThink_TW_WindAnim.cpp).
// The file name is made up (the original's isn't known). The names are made up.

class IThink_TW_WindAnim : public IThink_AnimControl {
public:
    IThink_TW_WindAnim();
    virtual ~IThink_TW_WindAnim();
    virtual void Update(float a_dt);
    virtual void Release();

    /* 0x1A0 */ float m_lastWind;  // the wind the weights were last set from
};

IThink_TW_WindAnim* CreateIThink_TW_WindAnim(GameObject* a_object, ObjectData* a_data);

#endif
