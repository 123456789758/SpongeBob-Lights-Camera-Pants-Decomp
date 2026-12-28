#ifndef ENGINE_IPFX_H
#define ENGINE_IPFX_H

#include "engine/objects/parts/IRenderModel.h"
#include "engine/objects/parts/IScript.h"

// The file name is made up (the original's isn't known).
// The particle effect part (IPfx.cpp). The names are made up; unknown things keep their
// address names.

// A particle effect's data
struct IPfxData {
    /* 0x00 */ int m_kind;
    /* 0x04 */ const char* m_modelName;
    /* 0x08 */ unsigned char m_isShown;
    /* 0x09 */ unsigned char m_isLit;
    /* 0x0A */ unsigned char m_warmsUp;
    /* 0x0B */ unsigned char m_isEmitting;
    /* 0x0C */ unsigned char m_randomStart;
    /* 0x0D */ unsigned char m_isOneShot;
    /* 0x10 */ int m_trailLength;
    /* 0x14 */ int m_srcBlend;
    /* 0x18 */ int m_destBlend;
};

// The particle effect part (type 4)
class IPfx : public IRenderModel, public Signal {
public:
    IPfx(GameObject* a_object);
    // 0x80046CE8
    virtual ~IPfx() {}
    virtual void Update(float a_dt);
    virtual bool Activate();
    virtual void Release();
    // 0x80046D6C
    virtual int GetType() { return 4; }
    virtual bool PrepareDraw();
    virtual void Deactivate();
    // 0x80046D68
    // Called after each step of the emitters; nothing overrides it
    virtual void OnStepped() {}

    // Sets it up from its data
    bool Setup(GameObject* a_object, PartData* a_data);
    // Warms the emitters up; a_restart warms them again from scratch
    void WarmUp(bool a_restart);
    void SetEmitting(bool a_isEmitting);

    /* 0x58:0 */ unsigned char m_randomStart : 1;  // warms up by a random time
    /* 0x58:1 */ unsigned char m_needsWarmUp : 1;       // warm up next time, else just restart
    /* 0x58:2 */ unsigned char m_warmsUp : 1;       // whether its data warms it up
    /* 0x58:3 */ unsigned char m_isEmitting : 1;
    /* 0x58:4 */ unsigned char m_isRunning : 1;  // emitting, or particles are still alive
    /* 0x58:5 */ unsigned char m_isOneShot : 1;
    /* 0x58:6 */ unsigned char m_isWindFollower : 1;  // set by IPfxWindFollower, never read
    /* 0x5C */ int m_trailLength;
    /* 0x60 */ int m_srcBlend;
    /* 0x64 */ int m_destBlend;
};

#endif
