#ifndef ENGINE_UNK_8007490C_H
#define ENGINE_UNK_8007490C_H

#include "engine/unk_types.h"
#include "engine/physics/unk_80007BC8.h"

// The sound driver's interface: what the rest of the game sees of the sound system
// (unk_8007164C.cpp makes the one it has). Placeholder names throughout.

// A sound playing (the driver's own; see unk_80071310.h)
struct Struct_80071684_Playing;

// What a sound's callback is told: it stopped (0), was paused (1), resumed (2) or started (3)
typedef void (*Struct_80071684_Callback)(Struct_80071684_Playing* s, void* data, int what);

class Struct_8007490C {
public:
    // 0x80021498
    virtual void fn_vt08() { delete this; }
    // Loads the sounds with the given name, and lets go of them
    virtual bool fn_vt0C(const char* name) = 0;
    virtual void fn_vt10() = 0;
    // What the sound with the given name is: its flags, the distances it's heard between, its
    // length, its volume and its pitch (false if there's no such sound)
    virtual bool fn_vt14(const char* name, unsigned int* flags, float* min, float* max,
                         float* length, float* volume, float* pitch) = 0;
    // Plays the sound with the given name (fading in over fade), calling cb as it goes
    virtual Struct_80071684_Playing* fn_vt18(const char* name, Struct_80071684_Callback cb,
                                             void* data, float fade) = 0;
    // Stops a sound (fading out over fade), pauses it and resumes it, and forgets its callback
    virtual void fn_vt1C(Struct_80071684_Playing* s, float fade) = 0;
    virtual void fn_vt20(Struct_80071684_Playing* s) = 0;
    virtual void fn_vt24(Struct_80071684_Playing* s) = 0;
    virtual void fn_vt28(Struct_80071684_Playing* s) = 0;
    // Its pitch, its volume and its level
    virtual void fn_vt2C(Struct_80071684_Playing* s, float v) = 0;
    virtual void fn_vt30(Struct_80071684_Playing* s, float v) = 0;
    virtual void fn_vt34(Struct_80071684_Playing* s, float v) = 0;
    // Where it is (or what it follows), and how fast it moves (or what it follows)
    virtual void fn_vt38(Struct_80071684_Playing* s, const Struct_80007C74* p) = 0;
    virtual void fn_vt3C(Struct_80071684_Playing* s, const Struct_80007C74* p) = 0;
    virtual void fn_vt40(Struct_80071684_Playing* s) = 0;
    virtual bool fn_vt44(Struct_80071684_Playing* s) = 0;
    virtual void fn_vt48(Struct_80071684_Playing* s, const Struct_80007C74* v) = 0;
    virtual void fn_vt4C(Struct_80071684_Playing* s, const Struct_80007C74* v) = 0;
    virtual void fn_vt50(Struct_80071684_Playing* s) = 0;
    virtual bool fn_vt54(Struct_80071684_Playing* s) = 0;
    // Its reverb
    virtual void fn_vt58(Struct_80071684_Playing* s, int x, float a, float b, float c) = 0;
    // Whether it can be heard
    virtual bool fn_vt5C(Struct_80071684_Playing* s) = 0;
    // Where the listener is (or what it follows), how fast it moves (or what it follows), and
    // how it's turned (or what it follows)
    virtual void fn_vt60(const RwV3d* p) = 0;
    virtual void fn_vt64(const RwV3d* p) = 0;
    virtual void fn_vt68(const RwV3d* v) = 0;
    virtual void fn_vt6C(const RwV3d* v) = 0;
    virtual void fn_vt70(const Struct_80007BC8* m) = 0;
    virtual void fn_vt74(const Struct_80007BC8* m) = 0;
    // Puts the listener back where it starts
    virtual void fn_vt78() = 0;
    // Moves it on a frame
    virtual void fn_vt7C(float dt) = 0;
    // The sound effects' and the music's volumes
    virtual void fn_vt80(float v) = 0;
    virtual void fn_vt84(float v) = 0;
    virtual float fn_vt88() = 0;
    virtual float fn_vt8C() = 0;
    // How much speed changes the pitch, and how near sounds are panned less
    virtual void fn_vt90(float v) = 0;
    virtual void fn_vt94(float v) = 0;
    // Pauses every sound, resumes them, and stops them (waiting for them if wait)
    virtual void fn_vt98() = 0;
    virtual void fn_vt9C() = 0;
    virtual void fn_vtA0(bool wait) = 0;
    // The volume of every sound
    virtual void fn_vtA4(float v) = 0;
    // Whether it's in stereo, and sets it
    virtual bool fn_vtA8() = 0;
    virtual void fn_vtAC(bool stereo) = 0;
    // 0x800214D0
    virtual ~Struct_8007490C() {}
};

// Makes the sound driver (unk_8007164C.cpp), and the one the game uses (unk_8002096C.cpp)
Struct_8007490C* fn_8007490C();
extern Struct_8007490C* lbl_804E6758;

#endif
