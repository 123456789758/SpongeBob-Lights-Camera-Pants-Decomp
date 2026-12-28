// The file name is made up (the original's isn't known).
// SBZone: a zone that waits until the level lets zones start, and isn't playable while the loading
// screen is up. The names are made up.
#include "game/system/SBZone.h"
#include "engine/world/Zone.h"
#include "engine/system/GameLoop.h"
#include "game/system/SBLevel.h"
#include "game/system/SBLevelModule.h"
#include "game/menus/SBLoadingModule.h"

// 0x800DA9D0
SBZone::SBZone(World* a_world, ZoneData* a_data)
    : Zone(a_world, a_data) {
    m_isStartPending = false;
}

// 0x800DAA1C
SBZone::~SBZone() {
}

// 0x800DAA84
bool SBZone::IsPlayable() {
    ModuleList* screen = GetScreen(1);
    if (screen != 0) {
        SBLoadingModule* loading = (SBLoadingModule*)screen->GetModule("SBLoadingModule");
        if (loading != 0 && !loading->IsLoaded(false)) {
            return false;
        }
    }
    return IsFullyLoaded();
}

// 0x800DAAFC
void SBZone::AddObjectsToUpdateLists() {
    if (!static_cast<SBLevel*>(g_world)->m_canZonesStart) {
        m_isStartPending = true;
        return;
    }
    Zone::AddObjectsToUpdateLists();
}

// 0x800DAB38
void SBZone::StartIfPending() {
    if (m_isStartPending) {
        Zone::AddObjectsToUpdateLists();
        m_isStartPending = false;
    }
}
