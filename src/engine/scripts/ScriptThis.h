#ifndef ENGINE_SCRIPTTHIS_H
#define ENGINE_SCRIPTTHIS_H

// The file name is made up (the original's isn't known).
// What a script function is called on. The names are made up.

#include "engine/objects/GameObject.h"
#include "gmThread.h"

// The game object that is the script thread's "this"
static inline GameObject* GetThisObject(gmThread* a_thread) {
    return (GameObject*)a_thread->ThisUser_NoChecks();
}

#endif
