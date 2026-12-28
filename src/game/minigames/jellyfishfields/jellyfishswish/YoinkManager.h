#ifndef GAME_YOINKMANAGER_H
#define GAME_YOINKMANAGER_H

#include "engine/objects/GameObject.h"

// Jellyfish Swish: The jellyfish manager's object (type 0x7D, YoinkManager.cpp), whose think part
// is in IThink_Yoink_Manager.cpp.
// The file name is made up (the original's isn't known). The names are made up.

class YoinkManager : public GameObject {
public:
    YoinkManager(const GameObjectHandle& a_handle);
    virtual ~YoinkManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
