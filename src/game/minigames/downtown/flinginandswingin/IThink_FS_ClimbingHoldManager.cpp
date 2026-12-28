// Flingin' & Swingin': The climbing hold manager's think part, which does nothing.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/downtown/flinginandswingin/IThink_FS_ClimbingHoldManager.h"
#include <new>

// 0x8013B6E4
IThink_FS_ClimbingHoldManager::~IThink_FS_ClimbingHoldManager() {
}

// 0x8013B74C
IThink* CreateIThink_FS_ClimbingHoldManager(GameObject* a_object, ObjectData* a_data) {
    IThink_FS_ClimbingHoldManager* think =
        (IThink_FS_ClimbingHoldManager*)MemAlloc(sizeof(IThink_FS_ClimbingHoldManager), 0);
    new (think) IThink_FS_ClimbingHoldManager(0);
    think->SetOwner(a_object);
    return think;
}

// 0x8013B7D0
void IThink_FS_ClimbingHoldManager::Release() {
    this->~IThink_FS_ClimbingHoldManager();
    MemFree(this);
}

// 0x8013B814
void IThink_FS_ClimbingHoldManager::Update(float a_dt) {
}

// 0x8013B818
bool IThink_FS_ClimbingHoldManager::Activate() {
    return true;
}

// 0x8013B820
void IThink_FS_ClimbingHoldManager::Deactivate() {
}
