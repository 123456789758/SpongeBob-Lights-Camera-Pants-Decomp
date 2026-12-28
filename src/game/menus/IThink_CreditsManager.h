#ifndef GAME_ITHINK_CREDITSMANAGER_H
#define GAME_ITHINK_CREDITSMANAGER_H

#include "engine/objects/GameObject.h"

struct ObjectData;
class gmThread;
class gmMachine;

// The file name is made up (the original's isn't known).
// The credits screen's mode part. The script parts of the gmf names are real; the other names are
// made up.

class IThink_CreditsManager : public IThink {
public:
    IThink_CreditsManager();
    virtual ~IThink_CreditsManager();
    virtual void Release();
    virtual bool Activate();
    // Leaves the credits when a button is pressed
    virtual void Update(float a_dt);
};

// Makes the credits' mode part and registers its script functions
IThink_CreditsManager* CreateIThink_CreditsManager(GameObject* a_object, ObjectData* a_data);
// Named after their script functions (real); the gmf prefix is made up
int gmfCreditsManager_ExitCredits(gmThread* a_thread);
void BindCreditsManagerLib(gmMachine* a_machine);

#endif
