#ifndef GAME_UNK_800AD704_H
#define GAME_UNK_800AD704_H

// RenderWare frame, clump and material helpers (unk_800AD704.cpp). Placeholder names throughout.

struct RwV3d;
struct RwMatrixTag;
struct RwFrame;
struct RwCamera;
struct RpClump;
struct RwSphere;
struct RpAtomic;
struct RpMaterial;
struct RpHAnimHierarchy;

// Moves a frame to a place given in the world (a place in its parent's space if it has one)
void fn_800AD704(RwFrame* frame, const RwV3d* pos);
// Transforms a frame by a matrix given in the world; combine says how (0 replaces, 1 and 2 combine)
RwFrame* fn_800AD7AC(RwFrame* frame, const RwMatrixTag* m, int combine);
// Points a matrix from a place at another (up is the way up, the world's if it's 0)
extern "C" void fn_800AD910(RwMatrixTag* m, const RwV3d* pos, const RwV3d* target, const RwV3d* up);
// The same for a frame's matrix
extern "C" void fn_800ADB1C(RwFrame* frame, const RwV3d* pos, const RwV3d* target, const RwV3d* up);
// Finds the sphere a clump's atomics fit in
RpClump* fn_800ADF84(RpClump* clump, RwSphere* sphere);
// Swaps a clump's frame for another (what hung on the old one hangs on the new one), and gives the old
RwFrame* fn_800AE094(RpClump* clump, RwFrame* frame);
// The bone number a frame has (-1 if it has none)
int fn_800AE10C(void* bone);
// The frame with a name among a frame and the frames under it (0 if none)
RwFrame* fn_800AE288(RwFrame* frame, const char* name);
// Finds a frame by its name in a clump's frames
void* fn_800AE368(void* clump, const char* name);
// A frame's and a material's name ("" if they have none)
const char* fn_800AE45C(RwFrame* frame);
const char* fn_800AE4F8(RpMaterial* material);
// Ends a camera's update and puts the depth back, and starts it again with the depth nudged forward
RwCamera* fn_800AE594(RwCamera* camera);
void fn_800AE5D0(RwCamera* camera);
// The hierarchy a clump's frames have
RpHAnimHierarchy* fn_800AE670(RpClump* clump);
// Dims an atomic (rgba is the colour it fades to, none to stop)
RpAtomic* fn_800AE6AC(RpAtomic* atomic, void* rgba);
// Orders two materials (0 if they're the same; strict also tells apart ones that are the same copies)
int fn_800AE9F4(RpMaterial* a, RpMaterial* b, unsigned char strict);

#endif
