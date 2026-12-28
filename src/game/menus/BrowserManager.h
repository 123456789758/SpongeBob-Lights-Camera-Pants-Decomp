#ifndef GAME_BROWSERMANAGER_H
#define GAME_BROWSERMANAGER_H

#include "engine/objects/ScriptedObject.h"

// The file name is made up (the original's isn't known).
// The collection browser's object, whose mode part is in IThinkBrowserManager.cpp. The names are
// made up.

// The object that shows the collection browser (object type 0x88)
class BrowserManager : public ScriptedObject {
public:
    BrowserManager(const GameObjectHandle& a_handle);
    virtual ~BrowserManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();
};

#endif
