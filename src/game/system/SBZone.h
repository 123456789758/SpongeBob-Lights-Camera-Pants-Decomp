#ifndef GAME_SBZONE_H
#define GAME_SBZONE_H

#include "engine/world/Zone.h"
#include "engine/objects/GameObject.h"

// The file name is made up (the original's isn't known).
// SBZone (SBZone.cpp). The names are made up.

class gmThread;
class gmMachine;

// A zone whose start waits until the level lets zones start
class SBZone : public Zone {
public:
    SBZone(World* a_world, ZoneData* a_data);
    virtual ~SBZone();
    // False while the loading screen is up
    virtual bool IsPlayable();
    virtual void AddObjectsToUpdateLists();

    void StartIfPending();

    /* 0x9C */ bool m_isStartPending;
};

#endif
