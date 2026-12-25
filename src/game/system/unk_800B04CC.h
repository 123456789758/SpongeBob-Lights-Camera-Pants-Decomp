#ifndef GAME_UNK_800B04CC_H
#define GAME_UNK_800B04CC_H

// The console's reset button and disc errors, the texture file reader, and the movies (unk_800B04CC.cpp):
// the system that drives the movie screen each frame, and the screen itself, which reads a movie through
// the player (unk_800B314C.cpp) and draws its frames. Placeholder names throughout.

#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/sound/unk_8007490C.h"

struct RwStream;
struct RwTexture;
struct RwCamera;
class Struct_800B3894;

// The movie screen as the game's top level sees it
class Struct_800B30C4 {
public:
    // 0x800215A8
    virtual void fn_vt08() { delete this; }
    // Opens a movie by its name (false if it can't)
    virtual bool fn_vt0C(const char* name) = 0;
    // Closes it, plays it (once, or looping), stops it, steps it on, draws it, and what state it's in
    virtual bool fn_vt10() = 0;
    virtual bool fn_vt14(const char* name) = 0;
    virtual bool fn_vt18(const char* name) = 0;
    virtual bool fn_vt1C() = 0;
    virtual bool fn_vt20() = 0;
    virtual bool fn_vt24() = 0;
    virtual int fn_vt28() = 0;
    // 0x800215E0
    virtual ~Struct_800B30C4() {}
};

// The movie screen: a movie read through the player (lbl_804E6968), its frame's three planes (Y, U and V),
// the sound it plays and the name of the movie
class Struct_800B1BE8 : public Struct_800B30C4 {
public:
    Struct_800B1BE8() : unk4(0) {
        // NON-MATCHING: first draft
        unk8 = 0;
        unkC = 0;
        unk10 = 0;
        unk14 = 0;
        unk1E = false;
        unk1C = false;
        unk1D = false;
    }
    virtual ~Struct_800B1BE8();
    virtual bool fn_vt0C(const char* name);
    virtual bool fn_vt10();
    virtual bool fn_vt14(const char* name);
    virtual bool fn_vt18(const char* name);
    virtual bool fn_vt1C();
    virtual bool fn_vt20();
    virtual bool fn_vt24();
    // 0x800B3144
    // Its state
    virtual int fn_vt28() { return unk4; }

    // Tells the sound's callback what happened to it
    static void fn_800B1DC0(Struct_80071684_Playing* sound, void* data, int what);
    // Makes the frame's planes into tiles the GX can use (w and h are the frame's size)
    void fn_800B22F8(unsigned int w, unsigned int h);
    // Sets the GX up to draw the planes, draws them as a quad, and puts it back
    void fn_800B270C(unsigned int screenW, unsigned int screenH);
    void fn_800B2BBC(unsigned char* y, unsigned char* u, unsigned char* v, short x, short top, short w, short h,
                     short screenW, short screenH);
    void fn_800B2D78();
    // Stops the sound, and starts it again from the start
    void fn_800B2EC8();
    void fn_800B2F3C();
    // Stops the sound for good if it's playing
    void fn_800B3028();

    // What state it's in (0 closed, 1 open, 2 and 3 playing), the planes, the sound playing, the movie's
    // name, whether it has drawn a frame, whether the sound's to be resumed, and whether it's to stop
    /* 0x04 */ int unk4;
    /* 0x08 */ unsigned char* unk8;
    /* 0x0C */ unsigned char* unkC;
    /* 0x10 */ unsigned char* unk10;
    /* 0x14 */ Struct_80071684_Playing* unk14;
    /* 0x18 */ Struct_8009A2A8 unk18;
    /* 0x1C */ bool unk1C;
    /* 0x1D */ bool unk1D;
    /* 0x1E */ bool unk1E;
};

// The system that steps the movie screen on every frame
class Struct_800B18E0 : public Struct_8002A6E8 {
public:
    Struct_800B18E0();
    virtual ~Struct_800B18E0();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();

    // Opens a movie and plays it (once, or looping if loop is set)
    bool fn_800B1A84(const char* name, bool loop, int x);
    // Stops it (x isn't used)
    bool fn_800B1B1C(bool x);
};

// Makes the movie screen
Struct_800B30C4* fn_800B30C4();

// The reset button and the disc: sets them up, shuts them down, whether a reset is going on, and waits
// while the disc isn't right
void fn_800B05AC();
void fn_800B0630();
bool fn_800B0690();
void fn_800B0698(float dt);

// Reads a texture file (a DDS file) into a RenderWare texture (0 if it can't; size is how many
// bytes it takes)
RwTexture* fn_800B0F58(RwStream* stream, int* size);

// The movie screen that's playing, and the player (its movie)
extern Struct_800B30C4* lbl_804E6760;
extern Struct_800B3894* lbl_804E6968;

#endif
