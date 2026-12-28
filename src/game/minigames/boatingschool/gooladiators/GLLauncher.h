#ifndef GAME_GLLAUNCHER_H
#define GAME_GLLAUNCHER_H

#include "engine/objects/GameObject.h"
#include "engine/objects/ScriptedObject.h"

// Goo-ladiators: the goo launcher's object (type 0x4B).
// The file name is made up (the original's isn't known). The names are made up; unknown things
// keep their address names.

struct GLLauncherData : public ScriptedObjectData {
    /* 0x78 */ const char* m_streamName;  // which of the objects under it is its stream
    /* 0x7C */ float unk7C;               // only copied to unk2C
    /* 0x80 */ float unk80;               // only copied to unk30
};

class GLLauncher : public ScriptedObject {
public:
    GLLauncher(const GameObjectHandle& a_handle);
    virtual ~GLLauncher();
    // Also makes its IThink_GL_Launcher think part
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    // Finds its stream and hides the stream objects under it
    virtual void OnLoaded();
    virtual unsigned int GetType();

    // Tells the stream which rider fires it
    void SetRider(const GameObjectHandle& a_rider) const;
    GameObjectHandle GetStreamHandle() const {
        return m_stream;
    }

    /* 0x70 */ const char* m_streamName;
    /* 0x74 */ GameObjectHandle m_stream;
};

#endif
