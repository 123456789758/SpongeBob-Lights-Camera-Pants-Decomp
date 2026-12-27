#ifndef ENGINE_UNK_80046E6C_H
#define ENGINE_UNK_80046E6C_H

#include "engine/objects/unk_80023F8C.h"
#include "gmTableObject.h"

class gmUserObject;
class gmFunctionObject;
struct Struct_80022270_Chunk;

// An object's script part (unk_80046E6C.cpp). Placeholder names throughout.

// The part: its script functions for being switched on and off, a table of values for its
// script, and the user object scripts see the object as
class Struct_8004729C : public Struct_80023F8C {
public:
    Struct_8004729C();
    virtual ~Struct_8004729C();
    // Releases it
    virtual void fn_vt0C();
    // Switches it on and off, and shows or hides it
    virtual bool fn_vt14();
    virtual void fn_vt18();
    virtual void fn_vt1C(bool show);

    // Starts the threads that wait on the object's resources
    void fn_800471B4();
    gmUserObject* fn_8004724C();
    // Runs f with the object as this
    void fn_800473AC(gmFunctionObject* f, bool now);
    // Sets the table's values from a chunk of data
    void fn_80047464(Struct_80022270_Chunk* chunk);
    // Sets and gets a value in the table
    void fn_80047530(const char* key, int value);
    void fn_80047570(const char* key, float value);
    void fn_800475AC(const char* key, const char* value);
    int fn_80047610(const char* key, int def);
    float fn_8004766C(const char* key, float def);
    const char* fn_800476D4(const char* key, const char* def);

    // The script functions run when it's switched on (-1 if none)
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ Struct_80022270_Chunk* unk10;
    // Whether it waits on the object's resources, is switched on, and is shown
    /* 0x14:0 */ int unk14_80 : 1;
    /* 0x14:1 */ int unk14_40 : 1;
    /* 0x14:2 */ int unk14_20 : 1;
    /* 0x18 */ gmTableObject unk18;
    /* 0x34 */ gmUserObject* unk34;
};

#endif
