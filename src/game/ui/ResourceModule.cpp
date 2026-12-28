// The file name is made up (the original's isn't known).
// A base of modules that show layouts (SBLoadingModule's): it holds the resources a module takes and
// lets go of them when it stops. The names are made up.
#include "game/ui/ResourceModule.h"

// 0x801F8A00
ResourceModule::ResourceModule() {
}

// 0x801F8A80
ResourceModule::~ResourceModule() {
}

// 0x801F8B10
bool ResourceModule::Start() {
    return true;
}

// 0x801F8B18
bool ResourceModule::Update(float a_dt) {
    return true;
}

// 0x801F8B20
bool ResourceModule::Stop() {
    m_resourceUser.UnloadResources();
    m_resourceUser.DropResources();
    return true;
}
