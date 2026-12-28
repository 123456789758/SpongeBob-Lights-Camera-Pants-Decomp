#ifndef GAME_ITHINK_GL_LAUNCHER_H
#define GAME_ITHINK_GL_LAUNCHER_H

#include "engine/objects/GameObject.h"

// Goo-ladiators: the goo launcher's think part. It holds the goo's force, length and colour and
// fires its launcher object's goo stream.
// The file name is made up (the original's isn't known). The names are made up; unknown things
// keep their address names.

class gmMachine;
class IThink_GL_Stream;
struct GLLauncherData;

class IThink_GL_Launcher : public IThink {
public:
    IThink_GL_Launcher() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
        m_firedStream.m_value = 0;
        unk2C = 0.33f;
        m_length = 0.33f;
        m_charge = 0.33f;
        unk30 = 0.5f;
        m_force = 0.5f;
        m_colour = 0;
    }
    virtual ~IThink_GL_Launcher();
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    virtual void Deactivate();

    void Reset();
    // The launcher's model shows while a_canShow and the force is at least 0.6
    void SetForce(bool a_canShow, float a_force);
    // Whether the stream it fired is still out
    bool IsFiring();
    // The launcher object's stream (NULL if none)
    IThink_GL_Stream* GetStream() const;
    // How long the goo takes to get a_distance away
    float GetTimeToReach(float a_distance);
    // How far the goo gets
    float GetReach();
    // The stream's thickness
    float GetRadius();
    void Fire(bool a_isInstant);
    GameObjectHandle GetFiredStreamHandle() const {
        return m_firedStream;
    }

    /* 0x28 */ GameObjectHandle m_firedStream;
    /* 0x2C */ float unk2C;     // loaded from the level, never read
    /* 0x30 */ float unk30;     // loaded from the level, never read
    /* 0x34 */ float m_length;
    /* 0x38 */ float m_force;
    /* 0x3C */ float m_charge;  // 0 to 1
    /* 0x40 */ int m_colour;
};

IThink_GL_Launcher* CreateIThink_GL_Launcher(GameObject* a_object, GLLauncherData* a_data);
// The think part of a stream object (NULL if there's no object)
IThink_GL_Stream* GL_FindStreamPart(GameObject* a_object);
// Registers nothing
void BindGLLauncherLib(gmMachine* a_machine);

#endif
