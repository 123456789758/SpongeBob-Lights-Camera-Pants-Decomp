#ifndef ENGINE_ISCRIPT_H
#define ENGINE_ISCRIPT_H

#include "engine/objects/IComponent.h"
#include "gmTableObject.h"

class gmUserObject;
class gmFunctionObject;
struct ObjectDataChunk;

// The file name is made up (the original's isn't known).
// IScript, an object's script part (IScript.cpp). The names are made up; unknown things keep
// their address names.

class IScript : public IComponent {
public:
    IScript();
    virtual ~IScript();
    virtual void Release();
    virtual bool Activate();
    virtual void Deactivate();
    virtual void SetVisible(bool a_isShown);

    // Starts the threads that wait on the object's resources
    void StartThreads();
    // The object as scripts see it
    gmUserObject* GetUserObject();
    // Runs a function with the object as this
    void RunFunction(gmFunctionObject* a_function, bool a_now);
    void SetValues(ObjectDataChunk* a_chunk);
    // Values in the script's table
    void SetInt(const char* a_key, int a_value);
    void SetFloat(const char* a_key, float a_value);
    void SetString(const char* a_key, const char* a_value);
    int GetInt(const char* a_key, int a_default);
    float GetFloat(const char* a_key, float a_default);
    const char* GetString(const char* a_key, const char* a_default);

    // The functions run when it's switched on (-1 for none)
    /* 0x08 */ unsigned int m_function;
    /* 0x0C */ unsigned int m_function2;
    /* 0x10 */ ObjectDataChunk* m_valuesChunk;
    /* 0x14:0 */ int m_runsOnlyWhileShown : 1;
    /* 0x14:1 */ int m_isActive : 1;
    /* 0x14:2 */ int m_isShown : 1;
    /* 0x18 */ gmTableObject m_table;
    /* 0x34 */ gmUserObject* m_userObject;  // the object as scripts see it, or NULL
};

#endif
