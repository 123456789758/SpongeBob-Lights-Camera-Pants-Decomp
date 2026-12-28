#ifndef GAME_ITHINK_ANIMCONTROL_H
#define GAME_ITHINK_ANIMCONTROL_H

// The file name is made up (the original's isn't known).
// IThink_AnimControl, a think part that blends three animations at weights the scripts set. The
// script functions' and animations' names are real; the others are made up or address names.

#include "engine/objects/GameObject.h"
#include "engine/animation/AnimControllerEntry.h"

class gmThread;
class gmMachine;
class AnimControlObject;

class IThink_AnimControl : public IThink {
public:
    enum { ANIM_COUNT = 3 };

    IThink_AnimControl();
    virtual ~IThink_AnimControl();
    virtual void Update(float a_dt);
    virtual bool Activate();
    // Adds the animations to the controller, and takes them out
    virtual void SetUpController();
    virtual void RemoveAnimations();
    virtual void Release();
    virtual void Deactivate();

    void SetWeights(float a_weight1, float a_weight2, float a_weight3);

    /* 0x28 */ float m_weight1;  // the first two weights
    /* 0x2C */ float m_weight2;
    /* 0x30 */ float m_weight3;
    /* 0x34 */ AnimController m_animController;
    /* 0x10C */ AnimControllerEntry m_anims[ANIM_COUNT];
    /* 0x19C */ const char* m_animSetName;
};

IThink_AnimControl* CreateIThink_AnimControl(AnimControlObject* a_object, ObjectData* a_data);
// Takes the animation set's name from the data
void LoadAnimControlData(IThink_AnimControl* a_part, ObjectData* a_data);

// Named after their script functions (real); the gmf prefix is made up
int gmfAnimControl_SetWeights(gmThread* a_thread);
int gmfAnimControl_SyncAnimations(gmThread* a_thread);

void BindAnimControlLib(gmMachine* a_machine);

// The controller's callbacks: names the animations, and ignores their events
void NameAnimControlAnims(void* a_data);
void OnAnimControlEvent(void* a_data, AnimControllerEntry* a_anim, const char* a_event);

#endif
