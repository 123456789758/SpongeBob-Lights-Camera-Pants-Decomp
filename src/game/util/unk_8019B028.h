#ifndef GAME_UNK_8019B028_H
#define GAME_UNK_8019B028_H

#include "engine/unk_types.h"

// Small helpers the game code shares: playing sounds and animations, steering points and
// directions, turning objects to face a way. Placeholder names throughout.

struct RwMatrixTag;
struct Struct_80007BC8;
struct Struct_80009DAC;
struct Struct_8001C9D4;
union Struct_80026CAC;
class Struct_80021F3C;
class Struct_800477D4;
class Struct_80031DC8;
class Struct_8001CAB8;
class Struct_8001DA18;

// Steps the animation to its end; true once it's there
bool fn_8019B028(Struct_8001C9D4* a, bool* started, float* phase);
// v placed between outLo and outHi as it goes from lo to hi
float fn_8019B0E4(float v, float lo, float hi, float outLo, float outHi);
// The sound with the given name on o (stopping old if it's another one)
Struct_800477D4* fn_8019B150(Struct_80021F3C* o, Struct_800477D4* old, const char* name);
// Moves the animation a by step (to at most limit), and gives where it is then
float fn_8019B244(Struct_8001C9D4* a, float step, float limit);
// Plays a on e at once, from phase on
void fn_8019B2DC(Struct_8001CAB8* c, Struct_8001C9D4* a, Struct_8001DA18* e, float phase);
// Where o's frame is
Struct_80007C74 fn_8019B3A8(Struct_80021F3C* o);
// Where the movement part aims at
Struct_80007C74 fn_8019B3F0(Struct_80031DC8* m);
// The squared distance from pos to h's object (all axes, and flat)
float fn_8019B4F0(const Struct_80026CAC* h, const Struct_80007C74* pos);
float fn_8019B578(const Struct_80026CAC* h, const Struct_80007C74* pos);
// The radius of o (from its collision object)
float fn_8019B5D4(Struct_80021F3C* o);
float fn_8019B5FC(Struct_80009DAC* c);
// A random change of b: whether it's still b (fn_8019B71C: whether it flipped)
bool fn_8019B71C(float x, float y);
bool fn_8019B74C(float x, float y);
bool fn_8019B770(bool b, float x, float y);
// Whether p is ahead of pos along dir, within range and no further than width to the side
bool fn_8019B82C(const Struct_80007C74* pos, const Struct_80007C74* dir, const Struct_80007C74* p,
                 float range, float width);
// The angle between a and b
float fn_8019BAF8(const Struct_80007C74* a, const Struct_80007C74* b);
// Turns v by m
void fn_8019BD48(const RwMatrixTag* m, Struct_80007C74* v);
// Moves pos towards target, by at most step
void fn_8019BE64(Struct_80007C74* pos, const Struct_80007C74* target, float step);
// Makes o look along at, with up as its up
void fn_8019C114(Struct_80021F3C* o, Struct_80007C74 at, Struct_80007C74 up);
void fn_8019C238(Struct_80007BC8* m, Struct_80007C74 at, Struct_80007C74 up);

#endif
