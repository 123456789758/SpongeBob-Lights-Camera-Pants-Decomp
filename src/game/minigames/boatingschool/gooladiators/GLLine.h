#ifndef GAME_GLLINE_H
#define GAME_GLLINE_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"
#include "game/system/GameObjectType.h"

// Goo-ladiators: the hook's object (type 0x4A).
// The file name is made up (the original's isn't known). The names are made up.

class FxP2P;

// Speeds and accelerations of the hook's moves; see IThink_GL_Line
struct GLLineData : public ScriptedObjectData {
    /* 0x78 */ const char* m_beamName;  // the beam that draws the line
    /* 0x7C */ float m_waitTime;
    /* 0x80 */ float m_reachSpeed;
    /* 0x84 */ float m_leaveSpeed;
    /* 0x88 */ float m_lowerSpeed;
    /* 0x8C */ float m_lowerAcceleration;
    /* 0x90 */ float m_liftSpeed;
    /* 0x94 */ float m_carrySpeed;
    /* 0x98 */ float m_carryHeight;
};

class GLLine : public ScriptedObject {
public:
    GLLine(const GameObjectHandle& a_handle);
    virtual ~GLLine();
    // Also makes its IThink_GL_Line think part
    virtual bool Init(World* a_world, ObjectData* a_data);
    // Turns the beam's index into the beam
    virtual void OnLoaded();
    // 0x80150514
    virtual unsigned int GetType() { return GOT_GL_LINE; }

    union {
        /* 0x70 */ int m_beamIndex;  // until OnLoaded()
        /* 0x70 */ FxP2P* m_beam;
    };
};

#endif
