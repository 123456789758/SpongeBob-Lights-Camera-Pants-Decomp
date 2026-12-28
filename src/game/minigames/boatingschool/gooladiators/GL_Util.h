#ifndef GAME_GL_UTIL_H
#define GAME_GL_UTIL_H

#include "engine/objects/GameObject.h"

// Goo-ladiators: a helper several of its files share.
// The file name is made up (the original's isn't known), and so is the helper's.

// The object a handle is for (NULL if it's gone)
static inline GameObject* GL_GetObject(GameObjectHandle a_handle) {
    GameObject* object = GetObject(a_handle);
    if (object != 0) {
        return object;
    }
    return 0;
}

#endif
