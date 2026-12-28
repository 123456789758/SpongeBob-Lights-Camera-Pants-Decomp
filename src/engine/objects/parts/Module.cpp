// The file name is made up (the original's isn't known).
// Only the inline functions of the game's systems (Module.h) and of the lists of them
// (ModuleList.h) are left of this file in the game. The names are made up.
#include "engine/objects/parts/Module.h"
#include "engine/world/ModuleList.h"

// Not in the game: stands for stripped code that used the inline functions here (the original has
// copies of them). Its name, arguments and body are a guess
static void dummy(ModuleList* a_systems, Module* a_system) {
    a_systems->CreateModules();
    delete a_system;
}
