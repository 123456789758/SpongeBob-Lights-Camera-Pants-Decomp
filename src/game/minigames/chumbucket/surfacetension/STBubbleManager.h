#ifndef GAME_STBUBBLEMANAGER_H
#define GAME_STBUBBLEMANAGER_H

#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// Surface Tension: The bubble manager object (STBubbleManager.cpp).
// The file name is made up (the original's isn't known). The names are made up.

struct STBubbleManagerData : public ObjectData {
    /* 0x60 */ PartData* m_scriptData;
};

class STBubbleManager : public GameObject {
public:
    STBubbleManager(const GameObjectHandle& a_handle);
    virtual ~STBubbleManager();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x80138D38
    virtual unsigned int GetType() { return GOT_ST_BUBBLE_MANAGER; }
};

#endif
