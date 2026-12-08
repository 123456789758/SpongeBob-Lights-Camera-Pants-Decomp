#ifndef ENGINE_UNK_80020014_H
#define ENGINE_UNK_80020014_H

#include "engine/unk_types.h"
#include "engine/unk_8007490C.h"
#include "engine/unk_80093398.h"
#include "engine/unk_8006FB30.h"
#include "engine/unk_800706E0.h"

class Struct_80029550;
struct RwCamera;

// The game's top level (unk_80020014.cpp): the fonts, starting the game's systems up and shutting
// them down, a frame, and the screens. Placeholder names throughout.

// The game's systems, made by their own units: only their virtual functions are known

// (unk_800A61E8.cpp)
class Struct_800B30C4 {
public:
    virtual void fn_vt08() { delete this; }
    virtual void fn_vt0C() = 0;
    virtual void fn_vt10() = 0;
    virtual void fn_vt14() = 0;
    virtual void fn_vt18() = 0;
    virtual void fn_vt1C() = 0;
    virtual void fn_vt20() = 0;
    virtual void fn_vt24() = 0;
    virtual void fn_vt28() = 0;
    virtual ~Struct_800B30C4() {}
};

// The pads (unk_80020014.cpp)
extern Struct_8006FB30* lbl_804E675C;

// A screen the game shows (one per slot)
class Struct_800213D0 {
public:
    virtual void fn_vt08();
    virtual void fn_vt0C();
    virtual void fn_vt10();
    // Moves it on a frame
    virtual void fn_vt14(float dt);
    // Draws it for the object about to be drawn
    virtual void fn_vt18(float dt);

    int unk4;
    int unk8;
    // Whether it's showing
    bool unkC;
};

// The font cache: empties it, lets go of every font held, frees it, lets go of a font, starts one
// loading into it, and waits for those
void fn_80020014();
void fn_80020030();
void fn_800200B0();
void fn_800200FC(const char* name);
void fn_8002018C(const char* name);
void fn_80020288();
// Loads the font with the given name (false if it can't)
bool fn_80020510(const char* name);
// Lets go of the font with the given name
bool fn_8002084C(const char* name);

// Starts the game's systems up (false if they don't), shuts them down, and moves them on a frame
bool fn_8002096C();
void fn_80020D74();
void fn_80020F50(float dt);

// Shows the screen in slot
void fn_800213BC(int slot);
// Puts screen in slot
void fn_800213D0(int slot, Struct_800213D0* screen);
// The screen in slot
Struct_800213D0* fn_800213F0(int slot);

struct RpWorld;
struct RpLight;

// The lights (unk_800AAF34.cpp): each light added is given a slot
class Struct_800AAF34 {
public:
    // Adds a light, and gives its slot
    unsigned char fn_800AAF34(RpLight* light, int);
    // Takes out the light in a slot
    void fn_800AB044(unsigned char slot);
    // Makes the light in a slot the ambient one
    void fn_800AB698(unsigned char slot);
};

// The world (unk_80172180.cpp)
class Struct_800ABC78 {
public:
    // Moves it on a frame
    void fn_800ABC78(float dt);
};

class Struct_80176014 {
public:
    Struct_800ABC78* fn_physics() { return &unk10; }

    int unk0[4];
    Struct_800ABC78 unk10;
    int unk14[14];
    RpWorld* unk4C;
    // The camera the world's drawn with, and the frustum it's drawn through when unkF0 is set (a
    // portal's)
    RwCamera* unk50;
    Struct_80093398 unk54;
    int unkF0;
    int unkF4;
    int unkF8;
    // The fog: how far, and its colour
    float unkFC;
    unsigned int unk100;
    int unk104;
    Struct_800AAF34 unk108;
    int unk10C[(0xD04 - 0x10C) / 4];
    // The lights saved while a cut scene plays (one set per cut scene), and whether they're kept
    Struct_80009A94<unsigned int> unkD04;
    int unkD14;
};

Struct_80176014* fn_80176014();

#endif
