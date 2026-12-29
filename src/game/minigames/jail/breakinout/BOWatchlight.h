#ifndef GAME_BOWATCHLIGHT_H
#define GAME_BOWATCHLIGHT_H

#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Breakin' Out: the watch lights' object (BOWatchlight.cpp). On screen the game calls them
// spotlights.
// The names are made up.

class IThink_BO_Watchlight;

// What a watch light is made from
struct BOWatchlightData : public ScriptedObjectData {};

// A watch light (type 0x75)
class BOWatchlight : public ScriptedObject {
public:
    BOWatchlight(const GameObjectHandle& a_handle);
    virtual ~BOWatchlight();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual void AddToUpdateLists();
    IThink_BO_Watchlight* GetThink() const;
    // 0x80225C30
    //! @bug: gives the inmates' type, not GOT_BO_WATCHLIGHT (0x75), which it's registered as. The
    //! light's script functions test for GOT_BO_JAILFISH, so they work; no contact list holds a light.
#if FIX_BUGS
    virtual unsigned int GetType() { return GOT_BO_WATCHLIGHT; }
#else
    virtual unsigned int GetType() { return GOT_BO_JAILFISH; }
#endif
};

#endif
