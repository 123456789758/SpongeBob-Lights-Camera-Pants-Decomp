// The file name is made up (the original's isn't known).
// The level module, the first of the game's modules: makes the SBLevel and passes it updates.
// The names are made up; unknown things keep their address names.
#include "game/system/SBLevelModule.h"
#include "game/system/SBLevel.h"
#include "engine/input/Input.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "gmUserObject.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x800D1A88
SBLevelModule::SBLevelModule() {
}

// 0x800D1AC4
SBLevelModule::~SBLevelModule() {
}

// 0x800D1B24
World* SBLevelModule::CreateWorld() {
    return new SBLevel;
}

// 0x800D1B5C
bool SBLevelModule::Update(float a_dt) {
    return LevelModule::Update(a_dt);
}

// 0x800D1B7C
bool SBLevelModule::Draw(float a_dt) {
    return LevelModule::Draw(a_dt);
}

// 0x800D1B9C
void SBLevelModule::OnSetUpdateEnabled(bool a_enabled) {
    LevelModule::OnSetUpdateEnabled(a_enabled);
    if (g_world != 0) {
        static_cast<SBLevel*>(g_world)->OnSetUpdateEnabled(a_enabled);
    }
}
