#ifndef ENGINE_UNK_800446B4_H
#define ENGINE_UNK_800446B4_H

#include "engine/objects/parts/unk_8011B778.h"
#include "gmTableObject.h"

class gmUserObject;
class gmFunctionObject;

// An object's particle effect (unk_80044B78.cpp) and its script part (unk_80046EA8.cpp).
// Placeholder names throughout.

// A particle effect's data
struct Struct_80044CFC_Data {
    int unk0[2];
    unsigned char unk8[2];
    // Whether it starts emitting, emits, is a one shot, and starts at a random point
    unsigned char unkA;
    unsigned char unkB;
    unsigned char unkC;
    unsigned char unkD;
    int unk10;
    int unk14;
    int unk18;
};

// An object's particle effect: RenderWare particle emitters in its model's clump, that can be
// warmed up when it's switched on, stopped after one shot, and set from the scripts
class Struct_80044C10 : public Struct_8011B778, public Struct_8006C9A0 {
public:
    Struct_80044C10(Struct_80021F3C* o);
    virtual ~Struct_80044C10() {}
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // Its type
    virtual int fn_vt40() { return 4; }
    virtual bool fn_vt44();
    virtual void fn_vt18();
    virtual void fn_vt74() {}

    // Sets it up for o from data
    bool fn_80044CFC(Struct_80021F3C* o, Struct_80024768* data);
    // Warms the emitters up (again if restart)
    void fn_80044FD8(bool restart);
    // Starts and stops it emitting
    void fn_800454D4(bool on);

    // Whether it starts at a random point, warms up, starts emitting (unk58_20 when first
    // switched on), emits, is running, is a one shot
    unsigned char unk58_80 : 1;
    unsigned char unk58_40 : 1;
    unsigned char unk58_20 : 1;
    unsigned char unk58_10 : 1;
    unsigned char unk58_08 : 1;
    unsigned char unk58_04 : 1;
    unsigned char unk58_02 : 1;
    int unk5C;
    int unk60;
    int unk64;
};

// An object's script part: its script functions for being switched on and off, a table of values
// for its script, and the user object scripts see the object as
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
    unsigned int unk8;
    unsigned int unkC;
    Struct_80022270_Chunk* unk10;
    // Whether it waits on the object's resources, is switched on, and is shown
    int unk14_80 : 1;
    int unk14_40 : 1;
    int unk14_20 : 1;
    gmTableObject unk18;
    gmUserObject* unk34;
};

#endif
