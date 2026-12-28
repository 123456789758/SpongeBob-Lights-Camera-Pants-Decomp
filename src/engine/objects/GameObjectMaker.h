#ifndef ENGINE_GAMEOBJECTMAKER_H
#define ENGINE_GAMEOBJECTMAKER_H

// The file name is made up (the original's isn't known).
// The maker of the game objects of one class, one registered for each object type. The names are
// made up; unknown things keep their address names.

#include "engine/objects/GameObject.h"

// 0x80021630 (the first of 9 instances)
template <class T>
class GameObjectMakerFor : public GameObjectMaker {
public:
    virtual GameObject* Make(const GameObjectHandle& a_handle) { return new T(a_handle, 0); }
};

#endif
