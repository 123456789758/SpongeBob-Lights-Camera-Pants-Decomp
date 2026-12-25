#ifndef GAME_UNK_801F7948_H
#define GAME_UNK_801F7948_H

#include "engine/objects/unk_80021BB0.h"

class Struct_801F85F0;
class gmMachine;
class gmThread;
struct Struct_801F86B0_Data;

// The display object's update part (unk_801F7948.cpp). The names are made up.

// The part that draws the object's GUI each frame
class Struct_801F79D4 : public Struct_8002CE84 {
public:
    // NON-MATCHING: first draft
    Struct_801F79D4() : Struct_8002CE84(0, 4, 0) {}
    virtual ~Struct_801F79D4();
    virtual void fn_vt0C();
    virtual bool fn_vt14();
    virtual void fn_vt18();
    virtual void fn_vt2C(float dt);
};

// Makes one for an object
Struct_801F79D4* fn_801F7948(Struct_801F85F0* owner, Struct_801F86B0_Data* data);

// Registers the display object's script functions
void fn_801F8538(gmMachine* machine);
int fn_801F8444(gmThread* a_thread);
int fn_801F84C4(gmThread* a_thread);

#endif
