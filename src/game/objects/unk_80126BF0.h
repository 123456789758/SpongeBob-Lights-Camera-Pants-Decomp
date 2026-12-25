#ifndef GAME_UNK_80126BF0_H
#define GAME_UNK_80126BF0_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"

// The three-way animation blend (unk_80126BF0.cpp): a part that keeps three animations of an
// object (Anim1 to Anim3) and the weight each plays at, which the scripts set. Placeholder names
// throughout.

class gmThread;
class gmMachine;
class Struct_80127590;

// The blend's part: its controller and its three animations, with the weight each plays at
class Struct_80126BF0 : public Struct_8002CE84 {
public:
    Struct_80126BF0();
    virtual ~Struct_80126BF0();
    // Steps it on: puts the weights on the animations
    virtual void fn_vt2C(float dt);
    // Switches it on (the object's animation part plays the controller)
    virtual bool fn_vt14();
    // Sets the controller up with the animations, and takes them off again
    virtual void fn_vt3C();
    virtual void fn_vt40();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // Sets the three weights (and puts them on the animations)
    void fn_8012702C(float a, float b, float c);

    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ Struct_8001CAB8 unk34;
    /* 0x10C */ Struct_8001C9D4 unk10C[3];
    // The name of the set of animations the object's controller plays
    /* 0x19C */ const char* unk19C;
};

// Makes the blend's part for o from its data
Struct_80126BF0* fn_80126D20(Struct_80127590* o, Struct_80022270* data);
// Sets its animation set from the data
void fn_80126E24(Struct_80126BF0* p, Struct_80022270* data);

// The scripts' functions: the weights set directly, and the animations' phases set from them
int fn_80127124(gmThread* a_thread);
int fn_8012731C(gmThread* a_thread);

// Registers the scripts' functions for the blend
void fn_80127550(gmMachine* a_machine);

// Names the three animations, and takes their events (the blend's controller calls them)
void fn_801270A8(void* data);
void fn_80127120(void* data, Struct_8001C9D4* s, const char* event);

#endif
