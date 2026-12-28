#ifndef GAME_ITHINKWORLDDISPLAY_H
#define GAME_ITHINKWORLDDISPLAY_H

#include "engine/objects/GameObject.h"

class WorldDisplay;
class gmMachine;
class gmThread;
struct WorldDisplayData;

// The file name is made up (the original's isn't known).
// WorldDisplay's update part (IThinkWorldDisplay.cpp), which updates its display module each frame.
// The names are made up.

class IThinkWorldDisplay : public IThink {
public:
    IThinkWorldDisplay() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {}
    // 0x801F8588
    virtual ~IThinkWorldDisplay() {}
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void Update(float a_dt);
};

IThinkWorldDisplay* CreateIThinkWorldDisplay(WorldDisplay* a_owner, WorldDisplayData* a_data);

void BindWorldDisplayLib(gmMachine* a_machine);
int gmfSetInputEnabled(gmThread* a_thread);
int gmfIsInputEnabled(gmThread* a_thread);

#endif
