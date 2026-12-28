#ifndef GAME_WORLDDISPLAY_H
#define GAME_WORLDDISPLAY_H

#include "engine/objects/ScriptedObject.h"

class SBDisplayModule;

// The file name is made up (the original's isn't known).
// WorldDisplay (WorldDisplay.cpp), an object that shows a display module's layouts in the world. The
// names are made up; unknown things keep their address names.

struct WorldDisplayData : public ScriptedObjectData {
    /* 0x78 */ const char* m_fontFile;
    /* 0x7C */ unsigned char m_isEnabled;
    /* 0x7D */ unsigned char m_inputEnabled;
};

// Object type 81
class WorldDisplay : public ScriptedObject {
public:
    WorldDisplay(const GameObjectHandle& a_handle);
    virtual ~WorldDisplay();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual bool Unload();
    virtual void OnLoaded();
    virtual unsigned int GetType();

    // Updates the display module where the object is
    void UpdateDisplay(float a_dt);

    /* 0x70 */ float m_dt;  // the last frame's time
    /* 0x74 */ const char* m_fontFile;
    /* 0x78 */ bool m_isEnabled;  // whether it's shown
    /* 0x79 */ bool m_inputEnabled;
    /* 0x7C */ SBDisplayModule* m_displayModule;
};

#endif
