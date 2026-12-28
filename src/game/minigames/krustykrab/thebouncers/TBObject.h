#ifndef GAME_TBOBJECT_H
#define GAME_TBOBJECT_H

#include "engine/objects/ScriptedObject.h"
#include "engine/EngineTypes.h"
#include "engine/util/SharedString.h"
#include "game/system/GameObjectType.h"

// The Bouncers: A thrown package's object (type 101): a barrel, sack or box that bounces from tray to
// tray. TBObject.cpp; its think part is in IThink_TB_Object.
// The names are made up.

// The bounces of a package's data
enum {
    TB_BOUNCE_FIRST,   // the throw to the first square
    TB_BOUNCE_LAST,    // off to the finish
    TB_BOUNCE_MIDDLE,  // from square to square
    TB_BOUNCE_MISS,    // to the floor
    TB_BOUNCE_COUNT
};

// One leg of a package's flight: how high it goes, how fast, how often it turns, and where on the
// tray it lands
struct TBObjectBounce {
    /* 0x00 */ float m_height;
    /* 0x04 */ float m_speed;
    // the flight reads it as a Vector3, which is only defined if it is one
#if AVOID_UB
    /* 0x08 */ Vector3 m_spin;
#else
    /* 0x08 */ RwV3d m_spin;
#endif
    /* 0x14 */ float m_offsetX;
};

struct TBObjectData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;
    /* 0x7C */ TBObjectBounce m_bounces[TB_BOUNCE_COUNT];
};

class TBObject : public ScriptedObject {
public:
    TBObject(const GameObjectHandle& a_handle);
    virtual ~TBObject();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x801D7BAC
    virtual unsigned int GetType() {
        return GOT_TB_OBJECT;
    }

    /* 0x70 */ String m_animSetName;
    /* 0x74 */ TBObjectBounce m_bounces[TB_BOUNCE_COUNT];
};

#endif
