#ifndef GAME_MOPCLAMU_H
#define GAME_MOPCLAMU_H

#include "game/objects/AnimControlObject.h"

// Mother of Pearl: The Clamu's object (type 0x7F, MOPClamu.cpp), whose think part is in
// IThink_MOP_Clamu.cpp.
// The file name is made up (the original's isn't known). The names are made up.

class MOPClamu : public AnimControlObject {
public:
    MOPClamu(const GameObjectHandle& a_handle, int a_type);
    virtual ~MOPClamu();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
