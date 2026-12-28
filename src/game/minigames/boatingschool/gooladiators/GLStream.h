#ifndef GAME_GLSTREAM_H
#define GAME_GLSTREAM_H

#include "engine/objects/GameObject.h"
#include "game/objects/AnimControlObject.h"
#include "game/system/GameObjectType.h"

// Goo-ladiators: the goo stream's object (type 0x4E).
// The file name is made up (the original's isn't known). The names are made up.

class IThink_GL_Stream;

class GLStream : public AnimControlObject {
public:
    GLStream(const GameObjectHandle& a_handle, int a_type);
    virtual ~GLStream();
    // Also makes its IThink_GL_Stream think part
    virtual bool Init(World* a_world, ObjectData* a_data);
    // Moves it to the origin, so it sits where what it hangs on is
    virtual void OnLoaded();
    // 0x8016D000
    virtual unsigned int GetType() { return GOT_GL_STREAM; }

    /* 0x70 */ const char* m_streamName;
};

IThink_GL_Stream* GL_GetStreamPart(GameObject* a_object);

#endif
