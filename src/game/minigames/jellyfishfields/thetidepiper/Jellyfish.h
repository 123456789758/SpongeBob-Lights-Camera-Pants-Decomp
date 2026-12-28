#ifndef GAME_JELLYFISH_H
#define GAME_JELLYFISH_H

#include "engine/objects/ScriptedObject.h"
#include "engine/objects/GameObject.h"
#include "game/system/GameObjectType.h"

// The Tide Piper: The jellyfish object (Jellyfish.cpp) and its data. Jellyfish Jamboree uses it
// too.
// The file name is made up (the original's isn't known). The names are made up.

class IThink_Jellyfish;

struct JellyfishData : public ScriptedObjectData {
    /* 0x78 */ const char* m_animSetName;  // the animation set's name
    // The think part's values: see IThink_Jellyfish
    /* 0x7C */ float m_thrustStart;
    /* 0x80 */ float m_thrustStop;
    /* 0x84 */ float m_thrustAccel;
    /* 0x88 */ float m_thrustDecel;
    /* 0x8C */ const char* m_thrustAnimName;
    /* 0x90 */ float m_squashWidth;
    /* 0x94 */ float m_squashLength;
    /* 0x98 */ float m_squashPhase;
};

class Jellyfish : public ScriptedObject {
public:
    Jellyfish(const GameObjectHandle& a_handle);
    virtual ~Jellyfish();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    // 0x800DC2BC
    virtual unsigned int GetType() { return GOT_JELLYFISH; }

    // Reads m_scaleX, Y and Z from its matrix
    void ReadScale();
    void LoadAnims();

    /* 0x70 */ float m_scaleX;
    /* 0x74 */ float m_scaleY;
    /* 0x78 */ float m_scaleZ;
    /* 0x7C */ String m_animSetName;  // the animation set's name
};

#endif
